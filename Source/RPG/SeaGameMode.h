#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/Tide.h"
#include "Core/SaveDesk.h"
#include "Core/Pad.h"
#include "SeaProof.h"
#include "SeaScenery.h"
#include "SeaGameMode.generated.h"

class USeaAudio;
class UProceduralMeshComponent;
class ACameraActor;

// Transient upload storage. Both meshes are submitted serially on the game thread.
struct FSeaMovingSurface
{
    void Upload(UProceduralMeshComponent* Output, const tide::Mesh& Input);
private:
    TArray<FVector> Vertices, Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
};

UCLASS()
class RPG_API ASeaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASeaGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    tide::Game Simulation;

private:
    void BuildStage();
    void RefreshStage();
    FSeaScenery Scenery;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> SceneryPieces;
    void UpdateCamera();
    tide::SaveDesk Profiles;
    tide::Input ReadKeys(APlayerController& PC, float DeltaSeconds);
    FSeaProof Proof;
    tide::Pad Controller;
    tide::Mesh MovingGeometry, Foreground;
    FSeaMovingSurface MovingUpload;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Cathedral;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Fighters;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> NearPlayer;
    UPROPERTY() TObjectPtr<ACameraActor> View;
    UPROPERTY() TObjectPtr<USeaAudio> Audio;
    FVector2D LastMouse = FVector2D(-1, -1);
    bool bWasActive = true;
    bool bPrivateWindow = false;
    int32 LastInputState = -1;
};
