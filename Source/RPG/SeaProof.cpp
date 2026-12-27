#include "SeaProof.h"

#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void FSeaProof::Log(const FString& Message) const
{
    FFileHelper::SaveStringToFile(Message + LINE_TERMINATOR, *(Folder / TEXT("proof.log")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

bool FSeaProof::Start()
{
    const TCHAR* Cmd = FCommandLine::Get();
    if (!FParse::Param(Cmd, TEXT("VoyageProof"))) return false;
    bActive = true;
    FString UserDirectory;
    const bool bHasDirectory = FParse::Value(Cmd, TEXT("UserDir="), UserDirectory) && !UserDirectory.IsEmpty();
    const bool bOffscreen = FParse::Param(Cmd, TEXT("RenderOffscreen"));
    bool bWindowTest = false;
#if PLATFORM_WINDOWS && !WITH_EDITOR
    bWindowTest = bHasDirectory && FParse::Param(Cmd, TEXT("ProofWindow")) &&
        FParse::Param(Cmd, TEXT("windowed")) && !bOffscreen &&
        FPaths::IsSamePath(FPaths::ConvertRelativePathToFull(UserDirectory / TEXT("Saved/VoyageProof")),
                           FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("VoyageProof")));
#endif
    if (!bHasDirectory || !FParse::Param(Cmd, TEXT("unattended")) || (!bOffscreen && !bWindowTest))
    {
        bFinished = true;
        return true;
    }

    Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("VoyageProof"));
    bQuick = FParse::Param(Cmd, TEXT("ProofQuick"));
    bSnapshots = FParse::Param(Cmd, TEXT("ProofScreens"));
#if WITH_EDITOR
    // Editor -game may retain the project Saved folder. Keep offline
    // traces and requested frame captures inside the explicit user dir.
    Folder = FPaths::ConvertRelativePathToFull(UserDirectory / TEXT("Saved/VoyageProof"));
#endif
    IFileManager::Get().MakeDirectory(*Folder, true);
    const FString InputPath = Folder / TEXT("controls.replay");
    TArray<uint8> Data;
    const int64 Size = IFileManager::Get().FileSize(*InputPath);
    if (Size < 1 || Size > 40*1024*1024 ||
        !FFileHelper::LoadFileToArray(Data, *InputPath) || !Replay.read(Data.GetData(), Data.Num()))
    {
        Log(TEXT("FAILED missing or invalid controls.replay"));
        bFinished = true;
        return true;
    }
    if (bQuick && FParse::Param(Cmd, TEXT("ProofCuts")))
    {
        const FString List = Folder / TEXT("frames.txt");
        TArray<FString> Lines;
        bool Valid = IFileManager::Get().FileSize(*List) < 65536 &&
            FFileHelper::LoadFileToStringArray(Lines, *List) && Lines.Num() > 0 && Lines.Num() <= 2400;
        for (const FString& Line : Lines)
        {
            int32 InputIndex = 0;
            if (!LexTryParseString(InputIndex, *Line) || InputIndex < 0 ||
                InputIndex > int32(Replay.frames.size()) ||
                (!SelectedInputs.IsEmpty() && InputIndex <= SelectedInputs.Last()))
            {
                Valid = false;
                break;
            }
            SelectedInputs.Add(InputIndex);
        }
        if (!Valid)
        {
            Log(TEXT("FAILED frames.txt must contain ascending input numbers"));
            bFinished = true;
            return true;
        }
    }
    bMeasureAudio = FParse::Param(Cmd,TEXT("ProofSound")) &&
        (FParse::Param(Cmd,TEXT("NonRealtimeAudio")) || FParse::Param(Cmd,TEXT("DeterministicAudio")));
    FParse::Value(Cmd,TEXT("ProofFPS="),Rate);
    Rate = FMath::Clamp(Rate,30,240);
    if(bQuick&&FParse::Value(Cmd,TEXT("ProofFocus="),SpotStart))
    {
        int32 Span=0;
        if(SpotStart<0 || SpotStart>=int32(Replay.frames.size()) || !SelectedInputs.IsEmpty() ||
            !FParse::Value(Cmd,TEXT("ProofSpan="),Span) || Span<1 || Span>int32(Replay.frames.size())-SpotStart)
        {
            Log(TEXT("FAILED invalid real-time sample range"));bFinished=true;return true;
        }
        SpotEnd=SpotStart+Span;
    }
    Log(FString::Printf(TEXT("START %s inputs=%d"), bQuick ? TEXT("accelerated") : TEXT("real-time"), int32(Replay.frames.size())));
    Log(FString::Printf(TEXT("SETUP rate=%d start=%d end=%d"),Rate,SpotStart,SpotEnd));
    if (bWindowTest) Log(TEXT("WINDOW mode=windowed"));
    if (GEngine && !bQuick) GEngine->SetMaxFPS(float(Rate));
    return true;
}

bool FSeaProof::Advance(tide::Game& Game)
{
    if (bFinished) return false;
    const double Now = FPlatformTime::Seconds();
    if (Started <= 0)
    {
        Started = LastFrame = Now;
        return true;
    }
    if (!SelectedInputs.IsEmpty() && FScreenshotRequest::IsScreenshotRequested()) return true;
    double Step = Now - LastFrame;
    if(Meter)RenderAudioStep(Step);
    RouteLogCost=0;
    ++RenderCount;
    if (Step > .08) ++Slow;
    WorstFrame = FMath::Max(WorstFrame, Step);
    LastFrame = Now;
    const double Wall = Now - Started;
    // Quick checks coalesce rendering, never simulation steps. In timed mode
    // use the monotonic system clock, including loading and presentation.
    const bool bSpot = SpotStart >= 0 && int32(Replay.index) >= SpotStart && int32(Replay.index) < SpotEnd;
    if(bSpot && SpotClock < 0.)
    {
        SpotClock=Now;SpotAt=Replay.elapsed;
        Log(FString::Printf(TEXT("FOCUS wall=%.3f input=%d"),Wall,int32(Replay.index)));
        if(GEngine)GEngine->SetMaxFPS(float(Rate));
    }
    else if(!bQuick || bSpot) Measure(Game,Step);
    const bool bBatch = bQuick&&!bSpot;
    const double Target = bSpot ? Now-SpotClock+SpotAt : Wall;
    int32 Inputs = 0;
    Game.sounds.clear();
    std::vector<std::string> Played;
    while (!Replay.done() && (bBatch || Replay.elapsed + Replay.frames[Replay.index].dt <= Target) && Inputs < 90)
    {
        ++Inputs;
        if (!Replay.step(Game))
        {
            Log(FString::Printf(TEXT("FAILED index=%d elapsed=%.3f expected=%u actual=%u sea=%d site=%d hp=%.1f"),
                int32(Replay.index), Replay.elapsed, Replay.frames[Replay.index-1].expected,
                tide::proof::Frame::state(Game), Game.stage(), Game.run.site, Game.hero.health));
            bFinished = true;
            return false;
        }
        if(!bBatch) Played.insert(Played.end(),Game.sounds.begin(),Game.sounds.end());
        if (SelectedInputs.IsValidIndex(NextInput) && int32(Replay.index) == SelectedInputs[NextInput]) break;
        if (int32(Replay.index)==SpotStart||int32(Replay.index)==SpotEnd) break;
        if (Game.stage() != PreviousSea || Game.save.trip.lamps() != PreviousLights)
        {
            PreviousSea = Game.stage();
            PreviousLights = Game.save.trip.lamps();
            const double LogBegin=FPlatformTime::Seconds();
            Log(FString::Printf(TEXT("ROUTE sea=%d lights=%d kills=%d deaths=%d wall=%.3f input=%.3f"),
                PreviousSea, PreviousLights, Game.save.kills, Game.save.deaths, Wall, Replay.elapsed));
            RouteLogCost=FPlatformTime::Seconds()-LogBegin;
            break;
        }
    }
    if(!bBatch)Game.sounds.swap(Played);
    if(bSpot&&int32(Replay.index)==SpotEnd)
    {
        Log(FString::Printf(TEXT("END_FOCUS input=%d seconds=%.3f wall=%.3f"),SpotEnd,Replay.elapsed-SpotAt,Now-SpotClock));
        if(GEngine)GEngine->SetMaxFPS(0.f);
    }
    if (Wall - LastLog >= 60.)
    {
        LastLog = Wall;
        Log(FString::Printf(TEXT("STATUS wall=%.1f input=%.2f stage=%d site=%d frame=%d"), Wall, Replay.elapsed, Game.stage(),Game.below()?Game.echo.active:Game.run.site, RenderCount));
    }
    if (Replay.done())
    {
        const bool Crown = Game.mode == tide::Mode::Victory && Game.save.won;
        const bool Farewell = Game.below() && Game.save.bells.place == tide::Zenith &&
            Game.mode == tide::Mode::Dusk && Game.save.bells.finish > 0 && Game.canDepart();
        bSuccess = Game.seaComplete() && (Crown || Farewell);
        WriteMetrics();
        Log(FString::Printf(TEXT("BELLS place=%d stories=%d ending=%d weapon=%d"),
            Game.save.bells.place,Game.save.bells.stories(),Game.save.bells.finish,Game.save.weapon));
        int32 Completed=0,Legs=0;
        for(int32 I=0;I<tide::CourseCount;I++){
            Completed+=Game.save.charts.finished(I)?1:0;
            Legs+=Game.save.charts.log[I];
        }
        Log(FString::Printf(TEXT("NAVIGATION voyages=%d legs=%d flags=%d wrecks=%d"),Completed,Legs,
            Game.save.charts.treasures(),Game.save.charts.wrecks));
        Log(FString::Printf(TEXT("%s seconds=%.3f wall=%.3f active=%.3f frames=%d slow=%d longest_ms=%.2f kills=%d deaths=%d quests=%d stars=%d"),
            bSuccess ? TEXT("PASS") : TEXT("FAILED ending"), Replay.elapsed, Wall, Game.save.seconds, RenderCount,
            Slow, 1000*WorstFrame, Game.save.kills, Game.save.deaths, Game.save.trip.returned()+(Game.save.quest>=3), Game.save.trip.stars()));
        bFinished = true;
    }
    return true;
}

void FSeaProof::Photograph(const tide::Game& Game)
{
    if (!SelectedInputs.IsEmpty())
    {
        if (SelectedInputs.IsValidIndex(NextInput) && SelectedInputs[NextInput] == int32(Replay.index)
            && !FScreenshotRequest::IsScreenshotRequested())
        {
            const FString Name = FString::Printf(TEXT("take-%06d.png"), SelectedInputs[NextInput++]);
            FScreenshotRequest::RequestScreenshot(Folder / Name, true, false);
        }
        return;
    }
    if (!bSnapshots || FScreenshotRequest::IsScreenshotRequested()) return;
    auto Capture = [&](const FString& Name)
    {
        FScreenshotRequest::RequestScreenshot(Folder / (Name + TEXT(".png")), true, false);
    };
    if (!bTitleTaken && Game.mode == tide::Mode::Title)
    {
        bTitleTaken = true;
        Capture(TEXT("title"));
    }
    if (Game.mode == tide::Mode::Dusk)
    {
        Capture(TEXT("farewell"));
        return;
    }
    if (Game.mode == tide::Mode::Victory)
    {
        Capture(TEXT("ending"));
        return;
    }
    if (!Game.playing()) return;
    const uint32 Bit = tide::mark(Game.stage());
    if (Game.arena)
    {
        if (NearSince == 0) NearSince = Replay.elapsed;
        if (!(Battles & Bit) && Replay.elapsed - NearSince > 6.)
        {
            Battles |= Bit;
            Capture(FString::Printf(TEXT("duel-%d"), Game.stage()));
        }
    }
    else
    {
        NearSince = 0;
        if (!(Landings & Bit) && Game.areaTime > .3f)
        {
            Landings |= Bit;
            Capture(FString::Printf(TEXT("landing-%d"), Game.stage()));
        }
    }
}
