#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SeaAudioCommon.h"
#include "SeaAudio.generated.h"

class UAudioComponent;
class USoundWavePCMBuffer;

// Construct with the gameplay actor as Outer. Call Init after BeginPlay.
UCLASS(Transient)
class RPG_API USeaAudio : public UObject
{
    GENERATED_BODY()

public:
    void Init();
    void Play(const FString& Id);
    void Volume(float Gain, bool bDuel = false, float Delta = 0.f);

private:
    UPROPERTY(Transient)
    TMap<FString, TObjectPtr<USoundWavePCMBuffer>> Samples;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UAudioComponent>> Voices;

    TArray<float> VoiceGains;
    SeaSound::Picker Selector;
    SeaSound::Envelope Score;
    float MasterGain = 1.0f;
};
