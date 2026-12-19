#include "SeaAudio.h"

#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWavePCMBuffer.h"

void USeaAudio::Init()
{
    AActor* Owner = GetTypedOuter<AActor>();
    if (!IsValid(Owner) || !Owner->GetWorld() || !Voices.IsEmpty()) return;

    const FString Directory = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Audio/samples"));
    for (const auto& Entry : SeaSound::Bank)
    {
        const bool bCoast = Entry.Id == "coast";
        for (int32 Index = 0; Index < Entry.Count; ++Index)
        {
            const std::string Key = Entry.Name(Index);
            const FString Name(UTF8_TO_TCHAR(Key.c_str()));
            const FString File = FPaths::Combine(Directory, Name + TEXT(".wav"));
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes, *File) ||
                !SeaSound::Valid(Bytes.GetData(), Bytes.Num(), bCoast))
            {
                UE_LOG(LogTemp, Warning, TEXT("Cannot read PCM sound %s"), *File);
                continue;
            }

            // UE 5.9 shares immutable samples across concurrent playbacks.
            TArray<int16> PCM;
            const int32 ByteCount = Bytes.Num() - SeaSound::HeaderSize;
            PCM.SetNumUninitialized(ByteCount / 2);
            FMemory::Memcpy(PCM.GetData(), Bytes.GetData() + SeaSound::HeaderSize, ByteCount);
            USoundWavePCMBuffer* Wave = NewObject<USoundWavePCMBuffer>(this);
            Wave->SetPCMData(MoveTemp(PCM), bCoast ? 2 : 1, SeaSound::SampleRate);
            Wave->bLooping = bCoast;
            Samples.Add(Name, Wave);
        }
    }

    // Reserve channel 0 for the coast. The actor unregisters all channels on teardown.
    VoiceGains.SetNumZeroed(SeaSound::EffectVoices + 1);
    for (int32 Index = 0; Index <= SeaSound::EffectVoices; ++Index)
    {
        UAudioComponent* Voice = NewObject<UAudioComponent>(Owner);
        Voice->SetAutoActivate(false);
        Voice->bAutoDestroy = false;
        Voice->bStopWhenOwnerDestroyed = true;
        Voice->bAllowSpatialization = false;
        Voice->bIsUISound = true;
        Voice->RegisterComponent();
        Voices.Add(Voice);
    }
    Play(TEXT("coast"));
}

void USeaAudio::Play(const FString& Id)
{
    const auto Clip = Selector.Choose(TCHAR_TO_UTF8(*Id));
    if (Clip.Name.empty()) return;
    const FString Key(UTF8_TO_TCHAR(Clip.Name.c_str()));
    USoundWavePCMBuffer* Wave = Samples.FindRef(Key).Get();
    if (!IsValid(Wave)) return;

    const bool bCoast = Clip.Name == "coast";
    const int32 EndIndex = bCoast ? 1 : Voices.Num();
    for (int32 Index = bCoast ? 0 : 1; Index < EndIndex; ++Index)
    {
        UAudioComponent* Voice = Voices[Index].Get();
        if (!IsValid(Voice) || Voice->IsPlaying()) continue;
        VoiceGains[Index] = Clip.Gain;
        Voice->SetSound(Wave);
        Voice->SetVolumeMultiplier(MasterGain * Clip.Gain);
        Voice->Play();
        return;
    }
}

void USeaAudio::Volume(float Gain)
{
    MasterGain = FMath::Clamp(Gain, 0.0f, 1.0f);
    for (int32 Index = 0; Index < Voices.Num(); ++Index)
    {
        UAudioComponent* Voice = Voices[Index].Get();
        if (IsValid(Voice))
            Voice->SetVolumeMultiplier(MasterGain * VoiceGains[Index]);
    }
    if (MasterGain > 0 && !Voices.IsEmpty() && IsValid(Voices[0].Get()) && !Voices[0]->IsPlaying())
        Play(TEXT("coast"));
}
