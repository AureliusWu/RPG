#include "SeaScenery.h"

#include "Art/Sightlines.h"
#include "Async/Async.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"

namespace SeaStage
{
    // The material applies the final emissive gain. Preserve distinct reds
    // and ambers and the exact linear byte conversion used by moving meshes.
    FColor Paint(uint32 Code)
    {
        FLinearColor Dye=FLinearColor::FromSRGBColor(FColor(
            static_cast<uint8>(Code>>16),static_cast<uint8>(Code>>8),static_cast<uint8>(Code)));
        Dye.A=(Code>>24)?.58f:0.f;
        if((Code>>24)&&Dye.R>.12f&&Dye.G<.15f&&Dye.B<.09f)
        {
            Dye.G*=.27f;
            Dye.B*=.32f;
            Dye.A=.32f;
        }
        return Dye.ToFColor(false);
    }

    static tide::Mesh MakeLandscape(int32 Scene)
    {
        tide::Mesh Geometry;
        tide::buildStatic(Scene,Geometry);
        return Geometry;
    }

    static void UploadPiece(UProceduralMeshComponent* Output,const tide::Face* Faces,int32 Count)
    {
        FProcMeshSection Section;
        Section.bSectionVisible=false;
        Section.ProcVertexBuffer.SetNum(Count*3);
        Section.ProcIndexBuffer.SetNumUninitialized(Count*3);
        for(int32 K=0;K<Count;++K)
        {
            const tide::Face& F=Faces[K];
            const FVector Corners[]={Point(F.a),Point(F.b),Point(F.c)};
            const FVector N=FVector::CrossProduct(Corners[2]-Corners[0],Corners[1]-Corners[0]).GetSafeNormal();
            const FColor Color=Paint(F.color);
            for(int32 J=0;J<3;++J)
            {
                const int32 I=3*K+J;
                FProcMeshVertex& V=Section.ProcVertexBuffer[I];
                V.Position=Corners[J];
                V.Normal=N;
                V.Color=Color;
                Section.SectionLocalBox+=V.Position;
                Section.ProcIndexBuffer[I]=I;
            }
        }
        Output->SetProcMeshSection(0,Section);
    }
}

int32 FSeaScenery::Locate(int32 Id) const
{
    if(Id>=0)for(int32 I=0;I<3;++I)if(Banks[I].Scene==Id)return I;
    return INDEX_NONE;
}

int32 FSeaScenery::Reserve(int32 Id,int32 Protected,bool bBlocking)
{
    int32 Slot=Locate(Id);
    if(Id<0||Slot!=INDEX_NONE)return Slot;
    for(int32 I=0;I<3;++I)
    {
        FBank& B=Banks[I];
        if(I==Active||(Protected>=0&&B.Scene==Protected))continue;
        if(!bBlocking&&B.Pending.IsValid()&&!B.Pending.IsReady())continue;
        Slot=I;
        if(B.Scene<0||!B.bReady)break;
    }
    if(Slot==INDEX_NONE)return Slot;
    FBank& B=Banks[Slot];
    if(B.Pending.IsValid())B.Pending.Wait();
    B.Pending=TFuture<tide::Mesh>();
    B.Geometry={};
    B.Scene=Id;
    B.Offset=B.Count=0;
    B.bReady=false;
    // Workers never read the moving simulation, UObjects or graphics state.
    if(bBlocking)B.Geometry=SeaStage::MakeLandscape(Id);
    else B.Pending=Async(EAsyncExecution::ThreadPool,[Id]{return SeaStage::MakeLandscape(Id);});
    return Slot;
}

void FSeaScenery::Expose(int32 Index,bool bShow,FParts& Pool)
{
    if(Index==INDEX_NONE)return;
    const FBank& B=Banks[Index];
    for(int32 I=0;I<B.Count;++I)Pool[B.Parts[I]]->SetMeshSectionVisible(0,bShow);
}

bool FSeaScenery::Pump(int32 Index,UProceduralMeshComponent* Root,FParts& Pool,bool bBlocking)
{
    if(Index==INDEX_NONE)return false;
    FBank& B=Banks[Index];
    if(B.bReady)return false;
    if(B.Pending.IsValid())
    {
        if(!bBlocking&&!B.Pending.IsReady())return false;
        B.Geometry=B.Pending.Get();
        B.Pending=TFuture<tide::Mesh>();
    }
    const int32 Total=static_cast<int32>(B.Geometry.faces.size());
    constexpr int32 Batch=4096;
    while(B.Offset<Total)
    {
        if(B.Count>=B.Parts.Num())
        {
            auto* Piece=NewObject<UProceduralMeshComponent>(Root->GetOwner());
            Piece->SetupAttachment(Root);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetMaterial(0,Root->GetMaterial(0));
            Piece->RegisterComponent();
            B.Parts.Add(Pool.Add(Piece));
        }
        const int32 Size=FMath::Min(Batch,Total-B.Offset);
        SeaStage::UploadPiece(Pool[B.Parts[B.Count++]],B.Geometry.faces.data()+B.Offset,Size);
        B.Offset+=Size;
        if(!bBlocking)break;
    }
    if(B.Offset==Total)
    {
        B.bReady=true;
        B.Geometry={};
    }
    return true;
}

bool FSeaScenery::Present(const tide::Game& Game,UProceduralMeshComponent* Root,FParts& Pool)
{
    const int32 Wanted=Game.scenery();
    if(Active==INDEX_NONE||Banks[Active].Scene!=Wanted)
    {
        const int32 Next=Reserve(Wanted,-2,true);
        check(Next!=INDEX_NONE);
        const int32 Warm=Next==INDEX_NONE?0:Banks[Next].Count;
        Pump(Next,Root,Pool,true);
        LastPieces=Banks[Next].Count;
        MissingPieces=LastPieces-Warm;
        // Hide the old set only after all replacement sections are valid.
        // Never render a gap, even for a teleport to an unexpected island.
        Expose(Active,false,Pool);
        Expose(Next,true,Pool);
        Active=Next;
        return true;
    }
    const auto Lead=tide::sightlines(Game);
    // Limit speculative work to one piece per tick across both destinations.
    if(Lead.first<0)return false;
    const int32 First=Reserve(Lead.first,Lead.second,false);
    if(Pump(First,Root,Pool,false))return false;
    if(Lead.second>=0)Pump(Reserve(Lead.second,Lead.first,false),Root,Pool,false);
    return false;
}

void FSeaScenery::Finish()
{
    for(auto& B:Banks)
    {
        if(B.Pending.IsValid())B.Pending.Wait();
        B.Pending=TFuture<tide::Mesh>();
        B.Geometry={};
    }
}
