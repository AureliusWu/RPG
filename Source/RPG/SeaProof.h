#pragma once

#include "CoreMinimal.h"
#include "Core/Proof.h"

// Opt-in, offline check of actual packaged gameplay. Requires an explicit
// isolated user directory. It cannot import or save a player's progress.
struct FSeaProof
{
    bool Start();
    bool Advance(tide::Game& Game);
    void Photograph(const tide::Game& Game);
    bool Active() const { return bActive; }
private:
    void Log(const FString& Message) const;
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
#if WITH_EDITOR
    TArray<int32> SelectedInputs;
    int32 NextInput = 0;
#endif
};
