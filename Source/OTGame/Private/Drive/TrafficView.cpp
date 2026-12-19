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
        RequestedAt=FPlatformTime::Seconds();
        Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Request.IsValid()) ++Missing;
    }
    if (!Request.IsValid() || !Request->HasLoadCompleted())return false;
    LastReadyMs=1000.*(FPlatformTime::Seconds()-RequestedAt);
    UStaticMesh* Mesh[Roles]={};
    TArray<FTransform> Placement[Roles];
    for (int I=0;I<Item.count;++I) {
        const auto R=role(Id,I);
        if (!Mesh[R]) Mesh[R]=Cast<UStaticMesh>(TrafficAsset(Id,R).ResolveObject());
        if (!Mesh[R]) {
            UE_LOG(LogTemp,Error,TEXT("Missing traffic mesh %s"),*TrafficAsset(Id,R).ToString());
            Request.Reset(); ++Missing;return false;
        }
        Placement[R].Emplace(FRotator(0,R==Rear?0.f:180.f,0),FVector(100.f*carCentre(Id,I),0,0));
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

void FOTTraffic::Update(const ot::traffic::Encounter& Next,const ot::rail::Alignment& Line,const ot::rail::XY& Origin,double Head,bool Tunnel) {
    Current={};
    LastReadyMs=0.;Awaited=false;
    if (!Root)return;
    if (Next.family<0 || (Tunnel && Next.direction==2)) {Show(false);return;}
    const bool Ready=Build(Next.family);
    Awaited=Next.visible() && !Ready;
    if (!Ready || !Next.visible()) {
        Show(false);return;
    }
    Current=Next;
    using namespace ot::traffic;
    int Indices[Roles]={};
    for(int i=0;i<Types[Next.family].count;++i) {
        const auto R=role(Next.family,i);
        const auto Frame=carPose(Line,Head,Next,i);
        const auto P=Frame.p-Origin;
        const FTransform T(FRotator(float(Frame.pitch),float(Frame.yaw),0),
            FVector(float(P.x)*100.f,float(P.y)*100.f,float(Frame.z)*100.f+FOTFleet::RailZ));
        Parts[R]->UpdateInstanceTransform(Indices[R]++,T,false,false,true);
    }
    for (int j=0;j<Roles;++j)if (Indices[j])Parts[j]->MarkRenderStateDirty();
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
