#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SeaHud.generated.h"

class SWidget;
class UGameViewportClient;
class UTexture2D;

/** Slate presentation of the local single-player simulation. */
UCLASS()
class RPG_API ASeaHud : public AHUD
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UPROPERTY(Transient)
    TArray<TObjectPtr<UTexture2D>> Illustrations;

    TWeakObjectPtr<UGameViewportClient> AttachedViewport;
    TSharedPtr<SWidget> SeaOverlay;
};
