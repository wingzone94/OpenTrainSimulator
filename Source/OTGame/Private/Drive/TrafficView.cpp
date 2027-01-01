#include "TrafficView.h"
#include "PassingStock.h"
#include "SunrisePassage.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "FleetView.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"

namespace {
FSoftObjectPath TrafficAsset(int Id,int Role) {
    const auto& Item=ot::traffic::Types[Id];
    FString Name=Role>=ot::traffic::Roles?
        FString::Printf(TEXT("SM_OT_OppRoof_%s"),UTF8_TO_TCHAR(ot::traffic::RoofNames[Role-ot::traffic::Roles])):
        FString::Printf(TEXT("SM_OT_Opp%s_%s"),UTF8_TO_TCHAR(Item.id),
                                UTF8_TO_TCHAR(ot::traffic::Portions[Role]));
    return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Name,*Name));
}
FSoftObjectPath NewerAsset(const ot::traffic::NewerStock& Item,int Piece) {
    const FString Name=Piece>=int(ot::traffic::PGreen4)?
        FString::Printf(TEXT("SM_OT_R113_%s%s"),UTF8_TO_TCHAR(Item.mesh),UTF8_TO_TCHAR(ot::traffic::PieceNames[Piece])):
        FString::Printf(TEXT("SM_OT_RSO_B3%s_%s"),UTF8_TO_TCHAR(Item.mesh),
        UTF8_TO_TCHAR((Piece==int(ot::traffic::PBoard)?Item.board:ot::traffic::PieceNames[Piece])));
    return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Name,*Name));
}
}

void FOTTraffic::Init(AActor* Scene) {
    PriorContent=FParse::Param(FCommandLine::Get(),TEXT("OTPriorContentProbe"));
    Root=NewObject<USceneComponent>(Scene);
    Root->SetupAttachment(Scene->GetRootComponent());
    Root->RegisterComponent();
    static_assert(ot::traffic::Pieces==UE_ARRAY_COUNT(Fresh),"Sculpted pieces");
    TArray<UInstancedStaticMeshComponent**> Every;
    for(auto& Part:Parts)Every.Add(&Part);
    for(auto& Part:Fresh)Every.Add(&Part);
    for (auto* Entry:Every) {
        auto*& Part=*Entry;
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
    if (newer(Id))return BuildNewer(Id);
    const auto& Item=Types[Id];
    if (Id!=Requested) {
        TArray<FSoftObjectPath> Paths;
        for (int I=0;I<Item.count;++I) {
            Paths.AddUnique(TrafficAsset(Id,shell(Id,I)));
            visitRoof(Id,I,false,[&](RoofPart P){Paths.AddUnique(TrafficAsset(Id,P.kind));});
        }
        Requested=Id;
        RequestedAt=FPlatformTime::Seconds();
        Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Request.IsValid()) ++Missing;
    }
    if (!Request.IsValid() || !Request->HasLoadCompleted())return false;
    LastReadyMs=1000.*(FPlatformTime::Seconds()-RequestedAt);
    UStaticMesh* Mesh[PartsCount]={};
    TArray<FTransform> Placement[PartsCount];
    for (int I=0;I<Item.count;++I) {
        const auto R=shell(Id,I);
        Placement[R].Emplace(FRotator(0,role(Id,I)==Rear?0.f:180.f,0),FVector(100.f*carCentre(Id,I),0,0));
        visitRoof(Id,I,false,[&](RoofPart P){Placement[P.kind].Add(FTransform::Identity);});
    }
    for (int R=0;R<PartsCount;++R) {
        if (!Placement[R].Num())continue;
        Mesh[R]=Cast<UStaticMesh>(TrafficAsset(Id,R).ResolveObject());
        if (!Mesh[R]) {
            UE_LOG(LogTemp,Error,TEXT("Missing traffic mesh %s"),*TrafficAsset(Id,R).ToString());
            Request.Reset(); ++Missing;return false;
        }
    }
    for(auto* Part:Fresh)Part->ClearInstances();
    for (int R=0;R<PartsCount;++R) {
        Parts[R]->ClearInstances();
        Parts[R]->SetStaticMesh(Mesh[R]);
        if (Placement[R].Num())Parts[R]->AddInstances(Placement[R],false);
    }
    Active=Id; ++Builds;
    Request.Reset();
    return true;
}

bool FOTTraffic::BuildNewer(int Id) {
    using namespace ot::traffic;
    const auto& Item=*newer(Id);
    bool Wanted[Pieces]={};
    Wanted[PLeaf]=true;Wanted[PLeafEnd]=Item.leadLeaf;Wanted[PBoard]=Item.board[0]!='\0';
    for(int I=0;I<Types[Id].count;++I)for(bool Down:{false,true}){
        Wanted[piece(Id,I,Down,PriorContent)]=true;
        if(role(Id,I)==Double)Wanted[PGreenDoor]=true;
    }
    if (Id!=Requested) {
        TArray<FSoftObjectPath> Paths;
        for(int K=0;K<Pieces;++K)if(Wanted[K])Paths.AddUnique(NewerAsset(Item,K));
        Requested=Id;
        RequestedAt=FPlatformTime::Seconds();
        Request=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if (!Request.IsValid()) ++Missing;
    }
    if (!Request.IsValid() || !Request->HasLoadCompleted())return false;
    LastReadyMs=1000.*(FPlatformTime::Seconds()-RequestedAt);
    UStaticMesh* Mesh[Pieces]={};
    for(int K=0;K<Pieces;++K)if(Wanted[K]){
        Mesh[K]=Cast<UStaticMesh>(NewerAsset(Item,K).ResolveObject());
        if(!Mesh[K]){
            UE_LOG(LogTemp,Error,TEXT("Missing traffic mesh %s"),*NewerAsset(Item,K).ToString());
            Request.Reset();++Missing;return false;
        }
    }
    for(auto* Part:Parts)Part->ClearInstances();
    for(int K=0;K<Pieces;++K){Fresh[K]->ClearInstances();Fresh[K]->SetStaticMesh(Mesh[K]);}
    Active=Id;++Builds;
    Request.Reset();
    return true;
}

bool FOTTraffic::SunriseAnchors(FVector& First,FVector& Second)const{
    if(!Visible || PriorContent || Current.family!=ot::traffic::Sunrise)return false;
    const auto* Pair=Fresh[ot::traffic::PIdle];
    FTransform A,B;
    if(!Pair || Pair->GetInstanceCount()!=2 ||
       !Pair->GetInstanceTransform(0,A,false) || !Pair->GetInstanceTransform(1,B,false))return false;
    const float X=100.f*(.5f*float(ot::traffic::carPitchM(ot::traffic::Sunrise,6))-ot::game::sunriseInset);
    First=A.TransformPositionNoScale(FVector(X,0,0));
    Second=B.TransformPositionNoScale(FVector(X,0,0));
    return true;
}

void FOTTraffic::PlaceNewer(const ot::rail::Alignment& Line,const ot::rail::XY& Origin,double Head) {
    using namespace ot::traffic;
    const int Id=Current.family;
    const auto& Item=*newer(Id);
    int Counts[Pieces]={};
    const auto Put=[](UInstancedStaticMeshComponent* Part,int& Index,const FTransform& T){
        if(Index<Part->GetInstanceCount())Part->UpdateInstanceTransform(Index,T,false,false,true);
        else Part->AddInstance(T);
        ++Index;
    };
    for(int I=0;I<Types[Id].count;++I){
        const auto Frame=carPose(Line,Head,Current,I);
        const auto P=Frame.p-Origin;
        const FRotator Turn(float(Frame.pitch),float(Frame.yaw),0);
        const FVector At(float(P.x)*100.f,float(P.y)*100.f,float(Frame.z)*100.f+FOTFleet::RailZ);
        if(role(Id,I)==Double){
            // Cars 4 and 5 stand service end to service end, on the family's
            // 20 m pitch. Car 1 leads, so both are turned round.
            const auto& Deck=ot::game::TokaidoGreen;
            const FTransform Pair=FTransform(FRotator(0,180.f,0))*FTransform(Turn,At,FVector(float(carPitchM(Id,I))/Deck.pitch,1.f,1.f));
            const auto Kind=piece(Id,I,Line.down,PriorContent);
            Put(Fresh[Kind],Counts[Kind],Pair);
            for(int D=0;D<Deck.portals;++D)for(int Side:{-1,1})
                Put(Fresh[PGreenDoor],Counts[PGreenDoor],FTransform(FRotator(0,Side>0?0.f:180.f,0),
                    FVector(100.f*Deck.doors[D],100.f*Side*(Deck.halfWidth-.013f),0))*Pair);
            continue;
        }
        // Every sculpted body is 20 m over the couplers.
        FTransform Body(Turn,At,FVector(float(carPitchM(Id,I)/20.),1.f,1.f));
        if(reverseSleeperCoach(Id,I,Line.down,PriorContent))
            Body=FTransform(FRotator(0,180.f,0))*Body;
        const auto Kind=piece(Id,I,Line.down,PriorContent);
        Put(Fresh[Kind],Counts[Kind],Body);
        const bool Lead=Kind==PEnd || Kind==PRear || Kind==PIdle;
        if(Lead && Item.board[0])Put(Fresh[PBoard],Counts[PBoard],Body);
        const auto& Datum=Lead?Item.end:Item.mid;
        for(int D=0;D<Datum.portals;++D)for(int Side:{-1,1})for(int Half:{-1,1}){
            if(Half>0 && ot::game::singleLeaf(Datum))continue;
            const int Door=Lead && Item.leadLeaf && D+1==Datum.portals?PLeafEnd:PLeaf;
            const FTransform Leaf(FRotator(0,Side>0?180.f:0.f,0),
                FVector(100.f*ot::game::leafCenter(Datum,D,Half,0),100.f*Side*Datum.halfWidth,0));
            Put(Fresh[Door],Counts[Door],Leaf*Body);
        }
    }
    for(int K=0;K<Pieces;++K)if(Counts[K])Fresh[K]->MarkRenderStateDirty();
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
    if(ot::traffic::newer(Next.family)){PlaceNewer(Line,Origin,Head);Show(true);return;}
    using namespace ot::traffic;
    int Indices[PartsCount]={};
    for(int i=0;i<Types[Next.family].count;++i) {
        const auto R=shell(Next.family,i,Line.down);
        const auto Frame=carPose(Line,Head,Next,i);
        const auto P=Frame.p-Origin;
        const FTransform T(FRotator(float(Frame.pitch),float(Frame.yaw),0),
            FVector(float(P.x)*100.f,float(P.y)*100.f,float(Frame.z)*100.f+FOTFleet::RailZ));
        Parts[R]->UpdateInstanceTransform(Indices[R]++,T,false,false,true);
        visitRoof(Next.family,i,Line.down,[&](RoofPart P) {
            const FTransform Local(FRotator(0.f,P.mirror?180.f:0.f,0.f),
                FVector(P.axis*100.f,0.f,P.elevation*100.f));
            Parts[P.kind]->UpdateInstanceTransform(Indices[P.kind]++,Local*T,false,false,true);
        });
    }
    for (int j=0;j<PartsCount;++j)if (Indices[j])Parts[j]->MarkRenderStateDirty();
    Show(true);
}

void FOTTraffic::Close() {
    Request.Reset();
    Root=nullptr;
    for (auto& Part:Parts)Part=nullptr;
    for (auto& Part:Fresh)Part=nullptr;
    Requested=Active=-1;
    Visible=false;
    Current={};
}
