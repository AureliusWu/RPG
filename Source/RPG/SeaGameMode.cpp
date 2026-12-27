#include "SeaGameMode.h"

#include "SeaAudio.h"
#include "SeaHud.h"
#include "UI/HudViewport.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

void FSeaMovingSurface::Upload(UProceduralMeshComponent* Output, const tide::Mesh& Input)
{
    const int32 Faces = static_cast<int32>(Input.faces.size());
    if (Faces == 0) return;

    // Stop rebuilding a scene proxy, index buffer and collision state on every
    // animation tick. Keep the last capacity across small particle bursts.
    const FProcMeshSection* Section = Output->GetProcMeshSection(0);
    const int32 Previous = Section ? Section->ProcVertexBuffer.Num() / 3 : 0;
    const bool bReuse = Faces <= Previous && Previous <= Faces + FMath::Max(128, Faces / 2);
    const int32 Capacity = bReuse ? Previous :
        FMath::DivideAndRoundUp(Faces + FMath::Clamp(Faces / 16, 16, 512), 32) * 32;
    const int32 Count = Capacity * 3;
    Vertices.Reset(Count);
    Normals.Reset(Count);
    Colors.Reset(Count);
    for (const tide::Face& Face : Input.faces)
    {
        const FVector A = SeaStage::Point(Face.a), B = SeaStage::Point(Face.b), C = SeaStage::Point(Face.c);
        const FVector Normal = FVector::CrossProduct(C-A, B-A).GetSafeNormal();
        const FColor Color = SeaStage::Paint(Face.color);
        for (const FVector& Position : {A, B, C})
        {
            Vertices.Add(Position);
            Normals.Add(Normal);
            Colors.Add(Color);
        }
    }
    // Collapse unused triangles onto an actual vertex so they draw no pixels
    // and never expand the local bounds or leave a previous frame visible.
    const FVector Pad = Vertices[0];
    while (Vertices.Num() < Count)
    {
        Vertices.Add(Pad);
        Normals.Add(FVector::UpVector);
        Colors.Add(FColor::Black);
    }

    const TArray<FVector2D> EmptyUVs;
    const TArray<FProcMeshTangent> EmptyTangents;
    if (bReuse)
    {
        Output->UpdateMeshSection(0, Vertices, Normals, EmptyUVs, EmptyUVs,
            EmptyUVs, EmptyUVs, Colors, EmptyTangents);
    }
    else
    {
        const int32 Filled = Indices.Num();
        Indices.SetNumUninitialized(Count, EAllowShrinking::No);
        for (int32 I = Filled; I < Count; ++I) Indices[I] = I;
        Output->CreateMeshSection(0, Vertices, Indices, Normals, EmptyUVs,
            EmptyUVs, EmptyUVs, EmptyUVs, Colors, EmptyTangents, false);
    }
}

ASeaGameMode::ASeaGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    DefaultPawnClass = nullptr;
    HUDClass = ASeaHud::StaticClass();
}

void ASeaGameMode::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC) return;
    if (!Proof.Start())
    {
        const FString Home = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames")));
        Profiles.open(Simulation, *Home);
        const TCHAR* Cmd = FCommandLine::Get();
        FString TestRoot;
        bPrivateWindow = FParse::Param(Cmd, TEXT("VoyageWindowTest")) &&
            FParse::Param(Cmd, TEXT("unattended")) &&
            FParse::Value(Cmd, TEXT("UserDir="), TestRoot) && !TestRoot.IsEmpty() &&
            FPaths::IsSamePath(Home, FPaths::ConvertRelativePathToFull(TestRoot / TEXT("Saved/SaveGames")));
    }
    BuildStage();
    Audio = NewObject<USeaAudio>(this);
    Audio->Volume(Simulation.volume);
    Audio->Init();
    Proof.AudioReady(GetWorld(),Audio->SampleCount());
    PC->bAutoManageActiveCameraTarget = false;
    PC->SetViewTarget(View);
    PC->bShowMouseCursor = true;
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PC->SetInputMode(InputMode);
}

void ASeaGameMode::BuildStage()
{
    UWorld* World = GetWorld();
    AActor* Stage = World->SpawnActor<AActor>();
    Cathedral = NewObject<UProceduralMeshComponent>(Stage, TEXT("Sanctuary"));
    Stage->SetRootComponent(Cathedral);
    Cathedral->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cathedral->RegisterComponent();
    Fighters = NewObject<UProceduralMeshComponent>(Stage, TEXT("Duel"));
    Fighters->SetupAttachment(Cathedral);
    Fighters->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fighters->RegisterComponent();
    NearPlayer = NewObject<UProceduralMeshComponent>(Stage, TEXT("PlayerVisibility"));
    NearPlayer->SetupAttachment(Cathedral);
    NearPlayer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    NearPlayer->SetCastShadow(false);
    NearPlayer->SetVisibility(false);
    NearPlayer->RegisterComponent();
    UMaterialInterface* Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Foundry/M_Tide.M_Tide"));
    if (!Surface)
    {
        UE_LOG(LogTemp, Warning, TEXT("Run Tools/BuildUE.ps1 to generate the authored vertex material."));
        Surface = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineDebugMaterials/VertexColor.VertexColor"));
    }
    if (Surface)
    {
        Cathedral->SetMaterial(0, Surface);
        Fighters->SetMaterial(0, Surface);
        NearPlayer->SetMaterial(0, Surface);
    }
    RefreshStage();

    ADirectionalLight* Moon = World->SpawnActor<ADirectionalLight>();
    UDirectionalLightComponent* Key = CastChecked<UDirectionalLightComponent>(Moon->GetLightComponent());
    Key->SetMobility(EComponentMobility::Movable);
    Moon->SetActorRotation(FVector(-.44,.59,-1.).Rotation());
    Key->SetLightColor(FLinearColor(1.f, .90f, .77f));
    Key->SetIntensity(3.12f);
    Key->SetDynamicShadowDistanceMovableLight(5200.f);

    AExponentialHeightFog* Mist = World->SpawnActor<AExponentialHeightFog>();
    UExponentialHeightFogComponent* Fog = Mist->GetComponent();
    Fog->SetFogDensity(.024f);
    Fog->SetFogInscatteringColor(FLinearColor(.10f, .23f, .25f));
    Fog->SetStartDistance(2100.f);

    View = World->SpawnActor<ACameraActor>();
    UCameraComponent* Camera = View->GetCameraComponent();
    Camera->SetConstraintAspectRatio(false);
    Camera->bOverrideAspectRatioAxisConstraint = true;
    Camera->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Camera->PostProcessSettings.bOverride_BloomIntensity = true;
    Camera->PostProcessSettings.BloomIntensity = .41f;
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = -.65f;
    Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
    Camera->PostProcessSettings.VignetteIntensity = .39f;
    UpdateCamera();
}

void ASeaGameMode::RefreshStage()
{
    if (Scenery.Present(Simulation, Cathedral, SceneryPieces))
    {
        // Hidden pieces may share screen coordinates with their predecessor.
        // Discard visibility/temporal history even for a short camera jump.
        if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
            if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
}

void ASeaGameMode::UpdateCamera()
{
    int32 Width = 0, Height = 0;
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
        PC->GetViewportSize(Width, Height);
    const tide::HudViewport Area = Width > 0 && Height > 0 ?
        tide::HudViewport(float(Width),float(Height)) : tide::HudViewport();
    View->GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(Area.horizontalFov()));
    const FVector Focus = SeaStage::Point(tide::cameraTarget(Simulation.visible()));
    const FVector Offset = SeaStage::Point(tide::cameraOffset(Simulation.visible()));
    View->SetActorLocationAndRotation(Focus+Offset, (-Offset).Rotation());
}

tide::Input ASeaGameMode::ReadKeys(APlayerController& PC, float DeltaSeconds)
{
    tide::Input In;
    auto Press = [&PC](FKey Key){ return PC.WasInputKeyJustPressed(Key); };
    auto Hold = [&PC](FKey Key){ return PC.IsInputKeyDown(Key) ? 1.f : 0.f; };
    static const FKey Keyboard[] = { EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,
        EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,
        EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z,
        EKeys::SpaceBar,EKeys::Tab,EKeys::LeftShift };
    auto Movement = [&](int32 Index) {
        const int Code = Simulation.keys[Index];
        return Code == 28 && Hold(EKeys::RightShift) > 0 ? 1.f : Hold(Keyboard[Code]);
    };
    if (Simulation.actionInput()) In.move = {Movement(3)-Movement(2), 0, Movement(1)-Movement(0)};
    In.click = Press(EKeys::LeftMouseButton);
    In.attack = In.click;
    In.heavy = In.rightClick = Press(EKeys::RightMouseButton);
    In.lock = Press(EKeys::MiddleMouseButton);
    In.back = Press(EKeys::Escape);
    In.help = Press(EKeys::F1);
    In.accept = Press(EKeys::Enter);
    In.up = Press(EKeys::Up);
    In.down = Press(EKeys::Down);
    In.left = Press(EKeys::Left);
    In.right = Press(EKeys::Right);
    for(int32 I=0; I<UE_ARRAY_COUNT(Keyboard); ++I)
        if (Press(Keyboard[I])) Simulation.bindPress(In, I);
    if (Press(EKeys::RightShift)) Simulation.bindPress(In, 28);
    int32 Width = 0, Height = 0;
    PC.GetViewportSize(Width, Height);
    if (Width > 0 && Height > 0 && PC.GetMousePosition(In.x, In.y))
    {
        const tide::HudViewport Area{float(Width),float(Height)};
        In.x = Area.pageX(In.x);
        In.y = Area.pageY(In.y);
        const FVector2D Here(In.x, In.y);
        In.mouseMoved = !Here.Equals(LastMouse, .1);
        LastMouse = Here;
    }
    using PadKeys = tide::PadState;
    PadKeys Pad;
    Pad.connected = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsGamepadAttached();
    Pad.x = PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    Pad.y = PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    Pad.lt = PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
    Pad.rt = PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
    auto Bind = [&](FKey Key, unsigned Bit){if (PC.IsInputKeyDown(Key)) Pad.buttons |= Bit;};
    Bind(EKeys::Gamepad_RightShoulder, PadKeys::RB);
    Bind(EKeys::Gamepad_LeftShoulder, PadKeys::LB);
    Bind(EKeys::Gamepad_FaceButton_Left, PadKeys::X);
    Bind(EKeys::Gamepad_FaceButton_Top, PadKeys::Y);
    Bind(EKeys::Gamepad_FaceButton_Bottom, PadKeys::A);
    Bind(EKeys::Gamepad_FaceButton_Right, PadKeys::B);
    Bind(EKeys::Gamepad_RightThumbstick, PadKeys::RS);
    Bind(EKeys::Gamepad_LeftThumbstick, PadKeys::LS);
    Bind(EKeys::Gamepad_Special_Right, PadKeys::Start);
    Bind(EKeys::Gamepad_Special_Left, PadKeys::View);
    Bind(EKeys::Gamepad_DPad_Up, PadKeys::Up);
    Bind(EKeys::Gamepad_DPad_Down, PadKeys::Down);
    Bind(EKeys::Gamepad_DPad_Left, PadKeys::Left);
    Bind(EKeys::Gamepad_DPad_Right, PadKeys::Right);
    Controller.poll(In, Pad, Simulation.actionInput(), DeltaSeconds, Simulation.pads);
    return In;
}

void ASeaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = GetWorld()->GetFirstPlayerController();
    if (!PC || !View || !Audio) return;
    // An isolated desktop cannot be the user's foreground desktop. In the
    // opt-in Windows integration test use its own Slate activation events.
    const bool bFocused = bPrivateWindow && FSlateApplication::IsInitialized() ?
        FSlateApplication::Get().IsActive() : FApp::HasFocus();
    if (!Proof.Active() && !bFocused)
    {
        if (bWasActive && Simulation.review.active()) Simulation.review.focusLost();
        if (bWasActive && Simulation.playing()) Simulation.enter(tide::Mode::Pause);
        if (bWasActive) Audio->Volume(0.f);
        bWasActive = false;
        return;
    }
    bWasActive = true;
    const int32 BeforeScene = Proof.Active() ? Simulation.scenery() : INDEX_NONE;
    const double TickStart = Proof.Active() ? FPlatformTime::Seconds() : 0.;
    if (Proof.Active())
    {
        if (!Proof.Advance(Simulation))
        {
            UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
            return;
        }
    }
    else Simulation.update(DeltaSeconds, ReadKeys(*PC, DeltaSeconds));
    const bool bMeasureSwap = Proof.Active() && BeforeScene != Simulation.scenery();
    const double AfterLogic = bMeasureSwap ? FPlatformTime::Seconds() : 0.;
    RefreshStage();
    const double AfterScene = bMeasureSwap ? FPlatformTime::Seconds() : 0.;
    if (!Proof.Active()) Profiles.sync(Simulation, DeltaSeconds);
    if (bPrivateWindow)
    {
        const int32 State = ((Simulation.logSheet+1)*10+Simulation.logRow)*100000 + int32(Simulation.review.state) * 10000 + (int32(Simulation.mode) * 32 + Simulation.cursor) * 3 + Simulation.slot;
        if (LastInputState != State)
        {
            LastInputState = State;
            const FString Event = FString::Printf(TEXT("mode=%d row=%d slot=%d stage=%d review=%d sheet=%d entry=%d%s"), int32(Simulation.mode),
                Simulation.cursor, Simulation.slot + 1, Simulation.stage(), int32(Simulation.review.state), Simulation.logSheet, Simulation.logRow, LINE_TERMINATOR);
            FFileHelper::SaveStringToFile(Event, *(FPaths::ProjectSavedDir() / TEXT("window-test.log")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
        }
    }
    if (Simulation.quit)
    {
        UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false);
        return;
    }
    Audio->Volume(Simulation.volume, Simulation.soundtrack(), DeltaSeconds, Simulation.musicVolume, Simulation.effectsVolume);
    for (const std::string& Cue : Simulation.sounds)
        Audio->Play(UTF8_TO_TCHAR(Cue.c_str()));
    const double AfterAudio = bMeasureSwap ? FPlatformTime::Seconds() : 0.;
    UpdateCamera();
    if (Proof.Active() || Simulation.viewingWish() || Simulation.review.active() || Simulation.review.available(Simulation) || Simulation.film.active || Simulation.playing() || Simulation.aboard() || Simulation.mode == tide::Mode::Fallen || Simulation.modeTime <= DeltaSeconds)
    {
        tide::buildFrame(Simulation.visible(), MovingGeometry, &Foreground);
        NearPlayer->SetVisibility(!Foreground.faces.empty());
        if (!Foreground.faces.empty()) MovingUpload.Upload(NearPlayer, Foreground);
        Fighters->SetVisibility(!MovingGeometry.faces.empty());
        if (!MovingGeometry.faces.empty()) MovingUpload.Upload(Fighters, MovingGeometry);
    }
    if (bMeasureSwap)
        Proof.RecordSwap(Simulation.scenery(),Scenery.LastPieces,Scenery.MissingPieces,
            TickStart,AfterLogic,AfterScene,AfterAudio,FPlatformTime::Seconds());
    if (Proof.Active()) Proof.Photograph(Simulation);
}

void ASeaGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (!Proof.Active()) Profiles.sync(Simulation, 0.f, true);
    Scenery.Finish();
    Proof.AudioStop(GetWorld());
    Super::EndPlay(EndPlayReason);
}
