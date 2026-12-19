#include "TrafficView.h"
#include "FleetView.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"

namespace {
FSoftObjectPath TrafficAsset(int Id,int Role) {
    const auto& Item=ot::traffic::Types[Id];
    FString Name=FString::Printf(TEXT("SM_OT_Opp%s_%s"),UTF8_TO_TCHAR(Item.id),
                                UTF8_TO_TCHAR(ot::traffic::Portions[Role]));
    return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Name,*Name));
}
}

void FOTTraffic::Init(AActor* Scene) {
    Root=NewObject<USceneComponent>(Scene);
    Root->SetupAttachment(Scene->GetRootComponent());
    Root->RegisterComponent();
    for (auto& Part:Parts) {
        Part=NewObject<UInstancedStaticMeshComponent>(Scene);
        Part->SetupAttachment(Root);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->RegisterComponent();
    }
    Root->SetVisibility(false,true);
    Visible=false;
}
void FOTTraffic::Show(bool Value) {
    if (Visible!=Value) {
        Visible=Value;
        Root->SetVisibility(Value,true);
    }
}
bool FOTTraffic::Build(int Id) {
    using namespace ot::traffic;
    if (Id==Active)return true;
    const auto& Item=Types[Id];
    if (Id!=Requested) {
        TArray<FSoftObjectPath> Paths;
        for (int I=0;I<Item.count;++I) Paths.AddUnique(TrafficAsset(Id,role(Id,I)));
        Requested=Id;
        Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Request.IsValid()) ++Missing;
    }
    if (!Request.IsValid() || !Request->HasLoadCompleted())return false;
    UStaticMesh* Mesh[Roles]={};
    TArray<FTransform> Placement[Roles];
    for (int I=0;I<Item.count;++I) {
        const auto R=role(Id,I);
        if (!Mesh[R]) Mesh[R]=Cast<UStaticMesh>(TrafficAsset(Id,R).ResolveObject());
        if (!Mesh[R]) {
            UE_LOG(LogTemp,Error,TEXT("Missing traffic mesh %s"),*TrafficAsset(Id,R).ToString());
            Request.Reset(); ++Missing;return false;
        }
        Placement[R].Emplace(FRotator(0,R==Rear?0.f:180.f,0),FVector((.5f+I)*100.f*carLength(Id),0,0));
    }
    for (int R=0;R<Roles;++R) {
        Parts[R]->ClearInstances();
        Parts[R]->SetStaticMesh(Mesh[R]);
        if (Placement[R].Num())Parts[R]->AddInstances(Placement[R],false);
    }
    Active=Id; ++Builds;
    Request.Reset();
    return true;
}

void FOTTraffic::Update(const ot::traffic::Encounter& Next,const FVector& FrontCm,bool Tunnel,float Heading) {
    Current={};
    if (!Root)return;
    if (Next.family<0 || (Tunnel && Next.direction==2) || !Build(Next.family) || !Next.visible()) {
        Show(false);return;
    }
    Current=Next;
    const FRotator Facing(0,Heading,0);
    // Same-direction trains are stored tail-first. Reverse the assembled
    // consist about the lead face, without mirroring any mesh or its normals.
    const bool Along=Next.yaw==180.f;
    const float Nose=Next.distance+(Along?Next.length:0.f);
    Root->SetRelativeLocationAndRotation(FrontCm+Facing.RotateVector(FVector(
        100.f*Nose,100.f*Next.track(),FOTFleet::RailZ+100.f*Next.height)),FRotator(0,Heading+Next.yaw,0));
    if (Next.family==ot::traffic::N700S || Next.family==ot::traffic::N700A) {
        // Each rigid body follows the same ramp and crossing as the deck.
        using namespace ot::traffic;
        int Indices[Roles]={};
        for(int i=0;i<Types[Next.family].count;++i) {
            const auto R=role(Next.family,i);
            const float L=(i+.5f)*carLength(Next.family),Sign=Along?-1.f:1.f;
            const double M=Next.chain+Nose+Sign*L;
            const float Rise=float(City::deckZ(M+12.5)-City::deckZ(M-12.5));
            const float Turn=float(City::deckY(M+12.5)-City::deckY(M-12.5));
            const float Pitch=FMath::RadiansToDegrees(FMath::Atan2(Rise,25.f));
            const float Rot=FMath::RadiansToDegrees(FMath::Atan2(Turn,25.f));
            const FTransform T(FRotator(R==Rear?-Pitch:Pitch,Rot+(R==Rear?0.f:180.f),0),
                FVector(L,Sign*float(City::deckY(M)+14.),float(City::deckZ(M)-1.5))*100.f);
            Parts[R]->UpdateInstanceTransform(Indices[R]++,T,false,false,true);
        }
        for (int j=0;j<Roles;++j)if (Indices[j])Parts[j]->MarkRenderStateDirty();
    }
    Show(true);
}

void FOTTraffic::Close() {
    Request.Reset();
    Root=nullptr;
    for (auto& Part:Parts)Part=nullptr;
    Requested=Active=-1;
    Visible=false;
    Current={};
}
