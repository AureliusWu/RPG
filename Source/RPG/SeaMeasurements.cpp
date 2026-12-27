#include "SeaProof.h"
#include "AudioDevice.h"
#include "AudioDeviceHandle.h"
#include "AudioMixerDevice.h"
#include "AudioMixerPlatformNonRealtime.h"
#include "Engine/World.h"
#include "ISubmixBufferListener.h"
#include "Misc/ScopeLock.h"

// Proof runs use the game's own offline master submix. No audio device,
// microphone, user volume or other application's mix is inspected.
class FSeaMixMeter final : public ISubmixBufferListener
{
public:
    // The offline mixer normally reuses the delta from initialization. In
    // a paced run this can be 1/30 s even at 60 Hz. Drive just this isolated
    // output from the same clock that schedules the recorded inputs.
    bool Attach(const FAudioDeviceHandle& Handle)
    {
        if(!Handle.IsValid()||!Handle->IsNonRealtime())return false;
        auto* Mixer=static_cast<Audio::FMixerDevice*>(Handle.GetAudioDevice());
        auto* Platform=Mixer->GetAudioMixerPlatform();
        if(!Platform||Platform->GetPlatformApi()!=TEXT("NonRealtime"))return false;
        Device=Handle;
        Renderer=static_cast<Audio::FMixerPlatformNonRealtime*>(Platform);
        bWasManual=Renderer->IsRenderOnRequestOnly();
        Renderer->SetRenderOnRequestOnly(true);
        return true;
    }
    void Render(double Delta)
    {
        if(Renderer&&Device.IsValid()&&Delta>0)Renderer->RenderAudio(FMath::Min(Delta,1.));
    }
    void Detach()
    {
        if(Renderer&&Device.IsValid())Renderer->SetRenderOnRequestOnly(bWasManual);
        Renderer=nullptr;
    }
    virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Samples,int32 N,int32 Channels,
                                    const int32 Rate,double) override
    {
        if(!Samples || N<=0 || Channels<1 || Rate<1)return;
        double Energy=0;
        float Max=0;
        int32 Hot=0;
        for(int32 I=0; I<N; ++I)
        {
            const float V=FMath::Abs(Samples[I]);
            Energy+=double(V)*V;
            Max=FMath::Max(Max,V);
            Hot+=(V>=1.f);
        }
        FScopeLock Guard(&Lock);
        Peak=FMath::Max(Peak,Max);
        Sum+=Energy;
        Count+=N;
        Clipped+=Hot;
        ++Blocks;
        if(Max>.0001f)++Sounding;
        Seconds+=double(N)/Channels/Rate;
    }
    FString Summary() const
    {
        FScopeLock Guard(&Lock);
        return FString::Printf(TEXT("AUDIO blocks=%d audible=%d seconds=%.3f rms=%.6f peak=%.6f fullScale=%lld"),
            Blocks,Sounding,Seconds,FMath::Sqrt(Sum/FMath::Max(1.,double(Count))),Peak,Clipped);
    }
private:
    FAudioDeviceHandle Device;
    Audio::FMixerPlatformNonRealtime* Renderer=nullptr;
    bool bWasManual=false;
    mutable FCriticalSection Lock;
    int32 Blocks=0,Sounding=0;
    int64 Count=0,Clipped=0;
    double Seconds=0,Sum=0;
    float Peak=0;
};

void FSeaProof::AudioReady(UWorld* World,int32 SampleCount)
{
    if(!bActive||bFinished||!World)return;
    Log(FString::Printf(TEXT("BANK samples=%d metered=%d"),SampleCount,int32(bMeasureAudio)));
    if(!bMeasureAudio)return;
    if(auto Device=World->GetAudioDevice())
    {
        Meter=MakeShared<FSeaMixMeter,ESPMode::ThreadSafe>();
        if(!Meter->Attach(Device)){
            Log(TEXT("FAILED could not acquire the offline audio clock"));
            Meter.Reset();
            return;
        }
        Log(TEXT("MIXER clock=monotonic"));
        Device->RegisterSubmixBufferListener(Meter.ToSharedRef(),Device->GetMainSubmixObject());
    }
}
void FSeaProof::RenderAudioStep(double Seconds)
{
    if(Meter)Meter->Render(Seconds);
}
void FSeaProof::AudioStop(UWorld* World)
{
    if(!Meter)return;
    Meter->Detach();
    if(!World){Meter.Reset();return;}
    if(auto Device=World->GetAudioDevice())
        Device->UnregisterSubmixBufferListener(Meter.ToSharedRef(),Device->GetMainSubmixObject());
    Meter.Reset();
}

namespace {
constexpr uint8 Raid=1u, TideChange=2u, Duel=4u, Travel=8u, Transfer=16u, Combat=32u;
}
void FSeaProof::Measure(const tide::Game& Game,double Step)
{
    // This interval belongs to the scene submitted on the previous tick.
    const int32 Stage=Game.stage();
    int32 Enemies=0;
    for(const auto& F:Game.mobs)if(F.alert&&F.health>0)++Enemies;
    if(Game.afloat())Enemies=Game.boat.standing();
    uint8 Flags=0;
    if(Enemies>=3)Flags|=Raid;
    if(Game.afloat()?Game.boat.change>0:Game.below()&&(Game.echo.shift>0||Game.echo.pulse>1))Flags|=TideChange;
    if(Game.afloat()?Game.boat.now().lord():Game.arena)Flags|=Duel;
    if(Game.frontier()||Game.afloat())Flags|=Travel;
    if(Stage!=LastStage)Flags|=Transfer;
    if(Game.arena||Game.run.site>=0||Game.echo.active>=0||Game.delve.room>=0||Enemies)Flags|=Combat;
    Segments.Add({float(Step*1000.),uint8(Stage),Flags,int32(Replay.index)});
    LastStage=Stage;
}

void FSeaProof::RecordSwap(int32 To,int32 Prepared,int32 Missing,double Start,double Logic,double Landscape,double Sound,double Draw)
{
    if(Transfers.Num()>=4096)return;
    Transfers.Add(FString::Printf(TEXT("SWAP input=%d to=%d parts=%d cold=%d logic_ms=%.3f log_ms=%.3f landscape_ms=%.3f sound_ms=%.3f draw_ms=%.3f"),
        int32(Replay.index),To,Prepared,Missing,(Logic-Start)*1000.,RouteLogCost*1000.,
        (Landscape-Logic)*1000.,(Sound-Landscape)*1000.,(Draw-Sound)*1000.));
}

void FSeaProof::WriteMetrics()
{
    if(!Transfers.IsEmpty())Log(FString::Join(Transfers,LINE_TERMINATOR));
    if(Meter)Log(Meter->Summary());
    if(Segments.IsEmpty())return;
    auto Stats=[&](const TCHAR* Name, int32 Mask,int32 Id=-1)
    {
        TArray<float> Durations;
        double Total=0;
        int32 Late20=0,Late33=0,Late50=0,Late100=0;
        int32 WorstInput=0;
        float Worst=0;
        for(const Segment& Sample:Segments)
        {
            if(Mask>0&&!(Sample.Flags&Mask))continue;
            if(Mask<0&&(Sample.Flags&(-Mask)))continue;
            if(Id>=0&&Sample.Stage!=Id)continue;
            Durations.Add(Sample.Ms);
            Total+=Sample.Ms;
            Late20+=Sample.Ms>20;
            Late33+=Sample.Ms>1000.f/30.f;
            Late50+=Sample.Ms>50;
            Late100+=Sample.Ms>100;
            if(Sample.Ms>Worst){Worst=Sample.Ms;WorstInput=Sample.Input;}
        }
        int32 N=Durations.Num();if(N==0||Total<=0)return;
        Durations.Sort();
        auto Percentile=[&](float Q){return Durations[FMath::Clamp(FMath::CeilToInt(Q*N)-1,0,N-1)];};
        Log(FString::Printf(TEXT("FRAMES group=%s stage=%d n=%d fps=%.3f p50=%.3f p95=%.3f p99=%.3f gt20=%d gt33=%d gt50=%d gt100=%d worst=%.3f input=%d"),
            Name,Id,N,N*1000./Total,Percentile(.50f),Percentile(.95f),Percentile(.99f),Late20,Late33,Late50,Late100,Worst,WorstInput));
    };
    // Emit stalls after the timed run, without adding disk I/O to the measured frames.
    FString Hitches;
    int32 Count = 0;
    for (const Segment& Sample : Segments)
    {
        if (Sample.Ms <= 50.f) continue;
        if (Count < 256)
        {
            if (Count) Hitches += LINE_TERMINATOR;
            Hitches += FString::Printf(TEXT("HITCH input=%d stage=%d ms=%.3f transfer=%d"),
                Sample.Input, int32(Sample.Stage), Sample.Ms, int32((Sample.Flags & Transfer) != 0));
        }
        ++Count;
    }
    if (Count) Log(Hitches);
    Stats(TEXT("overall"),0);
    Stats(TEXT("stable"),-int32(Transfer));
    Stats(TEXT("crowd"),Raid);
    Stats(TEXT("tide"),TideChange);
    Stats(TEXT("boss"),Duel);
    Stats(TEXT("combat"),Combat);
    Stats(TEXT("loading"),Transfer);
    for(int32 I=0;I<=tide::RailStage;++I)Stats(TEXT("district"),0,I);
}
