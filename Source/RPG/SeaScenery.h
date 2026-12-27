#pragma once

#include "CoreMinimal.h"
#include "Core/Tide.h"
#include "Async/Future.h"

class UProceduralMeshComponent;

namespace SeaStage
{
    inline FVector Point(tide::V3 P) { return FVector(-P.z,P.x,P.y)*100.; }
    FColor Paint(uint32 Code);
}

class FSeaScenery
{
    // A bank owns one complete landscape, possibly hidden. Each piece is a
    // separate render proxy so warming one cannot re-upload earlier pieces.
    struct FBank
    {
        int32 Scene=-1, Count=0, Offset=0;
        bool bReady=false;
        TArray<int32> Parts;
        tide::Mesh Geometry;
        TFuture<tide::Mesh> Pending;
    };
    using FParts=TArray<TObjectPtr<UProceduralMeshComponent>>;
    FBank Banks[3];
    int32 Active=INDEX_NONE;
    int32 Locate(int32 Id) const;
    int32 Reserve(int32 Id,int32 Protected,bool bBlocking);
    void Expose(int32 Index,bool bShow,FParts& Pool);
    bool Pump(int32 Index,UProceduralMeshComponent* Root,FParts& Pool,bool bBlocking);
public:
    // Populated at the most recent landscape swap for the offline frame report.
    int32 MissingPieces=0;
    int32 LastPieces=0;
    bool Present(const tide::Game& Game,UProceduralMeshComponent* Root,FParts& Pool);
    void Finish();
};
