#pragma once

#include "CoreMinimal.h"
#include "Core/Proof.h"

class UWorld;
class FSeaMixMeter;

// Opt-in, offline check of actual packaged gameplay. Requires an explicit
// isolated user directory. It cannot import or save a player's progress.
struct FSeaProof
{
    bool Start();
    bool Advance(tide::Game& Game);
    void Photograph(const tide::Game& Game);
    void AudioReady(UWorld* World, int32 SampleCount);
    void AudioStop(UWorld* World);
    void RecordSwap(int32 To,int32 Prepared,int32 Missing,double Start,double Logic,double Landscape,double Sound,double Draw);
    bool Active() const { return bActive; }
private:
    void Log(const FString& Message) const;
    void Measure(const tide::Game& Game,double Step);
    void RenderAudioStep(double Seconds);
    void WriteMetrics();
    TSharedPtr<FSeaMixMeter, ESPMode::ThreadSafe> Meter;
    struct Segment {
        float Ms;
        uint8 Stage;
        uint8 Flags;
        int32 Input;
    };
    TArray<Segment> Segments;
    // Collected in RAM. Appending a file during a swap would contaminate the measurement.
    TArray<FString> Transfers;
    double RouteLogCost=0;
    int32 Rate = 60, SpotStart = -1, SpotEnd = -1;
    double SpotClock = -1, SpotAt = 0;
    int32 LastStage = -1;
    bool bMeasureAudio = false;
    FString Folder;
    tide::proof::Playback Replay;
    double Started = 0, LastLog = 0, NearSince = 0;
    double WorstFrame = 0, LastFrame = 0;
    int32 RenderCount = 0, Slow = 0;
    int32 PreviousSea = -1;
    int32 PreviousLights = -1;
    uint32 Landings = 0, Battles = 0;
    bool bActive = false, bQuick = false, bFinished = false, bSuccess = false;
    bool bSnapshots = false, bTitleTaken = false;
    TArray<int32> SelectedInputs;
    int32 NextInput = 0;
};
