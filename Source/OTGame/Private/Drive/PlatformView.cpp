#include "PlatformView.h"
#include "PlatformDoors.h"
#include "FleetView.h"
#include "BranchServices.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

void FOTPlatformView::Init(AActor* Scene,UMaterialInstanceDynamic* Surface) {
    const TCHAR* Names[]={TEXT("LandPSDCase"),TEXT("LandPSDLeaf"),TEXT("LandPSDTower"),
                          TEXT("LandPSDLift"),TEXT("LandPSDRope")};
    for(int32 I=0;I<SectionCount;++I) {
        auto& Section=Sections[I];
        Section.Root=NewObject<USceneComponent>(Scene);
        Section.Root->SetupAttachment(Scene->GetRootComponent());
        Section.Root->RegisterComponent();
        for(int32 J=0;J<Parts;++J) {
            if((I==0 || I>=3)!=(J<Tower))continue;
            auto* C=NewObject<UInstancedStaticMeshComponent>(Scene);
            Section.Bank[J].Mesh=C;
            C->SetupAttachment(Section.Root);
            C->SetStaticMesh(FOTFleet::Load(Names[J]));
            if(!C->GetStaticMesh())++Missing;
            else if(Surface)C->SetMaterial(0,Surface);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetCanEverAffectNavigation(false);
            C->SetCastShadow(false);
            C->SetCullDistances(35000,47000);
            C->RegisterComponent();
        }
        Section.Root->SetVisibility(false,true);
    }
}

static bool TokyuGateRoute(const ot::rail::Alignment& Line) {
    namespace ex=ot::game::expansion;
    using R=ot::rail::BranchRoute;
    const auto Kind=Line.Branch.kind();
    return ex::sotokyu(Kind) || ex::meguro(Kind) || Kind==R::ToyokoDown || Kind==R::ToyokoUp;
}
// Sliding doors of the Negishi and Keihin-Tohoku lines. The older workings
// and the days on the other pair of tracks come from before they were put up.
static bool LocalDoors(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line) {
    using R=ot::rail::BranchRoute;
    const auto Kind=Line.Branch.kind();
    if(Kind==R::Negishi || TokyuGateRoute(Line))return true;
    if(Kind!=R::KeihinTohoku && Kind!=R::KeihinNorth)return false;
    const auto* Run=ot::game::expansion::working(Sim.service().id);
    const std::string_view Pattern=Run?Run->pattern:"";
    return Pattern.empty() || Pattern=="rapid";
}

void FOTPlatformView::FBank::Add(const FTransform& Closed,const FTransform* Open) {
    const int32 Index=Poses.Add(Closed);
    if(Open)Motion.Add(FMovement{Index,Closed,*Open});
}
void FOTPlatformView::FBank::Apply(float InFraction) {
    if(!Mesh || Motion.Num()==0)return;
    for(const auto& M:Motion)Poses[M.Index].Blend(M.Closed,M.Opened,InFraction);
    Mesh->BatchUpdateInstancesTransforms(0,Poses,false,true,true);
}

void FOTPlatformView::FSection::Rebuild(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line,
                                         ot::rail::GateSite Site,uint64 Id,int32 StationId) {
    for(auto& Part:Bank)if(Part.Mesh) {
        Part.Mesh->ClearInstances();
        Part.Poses.Reset();
        Part.Motion.Reset();
    }
    Bound=true;Cell=INT32_MIN;Last=-1.f;
    Session=Id;
    Generation=Sim.currentSnapshot().generation;
    Station=StationId;
    const bool StationGates=StationId>=0;
    const bool Negishi=LocalDoors(Sim,Line);
    const auto Plan=StationGates?(Negishi?Line.Branch.station(StationId):Line.stationPlan(StationId)):ot::rail::sagami::Plan{};
    Faces=StationGates?Plan.ownFaces:Site.faces();
    if(StationGates){
        Serves=false;
        const char* Key=Negishi?Line.Branch.info->stops[StationId].id:ot::game::sotetsu::Stops[StationId].id;
        for(const auto& Call:Sim.service().calls)
            if(Call.nodeId==Key){Serves=true;break;}
    }else Serves=ot::game::doors::callAt(Site,Sim.service());
    const int32 PlatformCars=!StationGates?15:TokyuGateRoute(Line)?Line.Branch.cars():10;
    const auto Layout=ot::game::doors::plan(Sim.resolvedFormation().cars,Line.down,Site.sliding(),PlatformCars);
    Slots=int32(Site.sliding()?Layout.bays.size():Layout.ropes.size());
    Active=Serves?Layout.served:0;
    Fixed=0;
    const auto Base=Line.point(Site.mark);
    auto Pose=[&](double X,double Y,double Z,double Length=1.,double Height=1.,double Angle=0.) {
        const double M=Site.mark+X;
        const auto Frame=Line.at(M);
        const auto P=Frame.lateral(Y)-Base;
        return FTransform(FRotator(0,float(Frame.axis.degrees()+Angle),0),
            FVector(P.x*100.,P.y*100.,(Line.height(M)+Z)*100.),FVector(Length,1.f,Height));
    };
    for(int32 Face=0;Face<Faces;++Face) {
        const double Y=StationGates?Plan.edges[Face]:Site.edge(Face);
        const bool Working=Serves && (StationGates?Plan.serves(Face):Face==int(Line.down));
        if(Site.sliding()) {
            // Two telescoping panels per leaf. The stationary posts fill the
            // actual space between the 2.80 m openings, including cab bays.
            const bool Ofuna=StationGates && Negishi && FCStringAnsi::Strstr(Line.Branch.info->stops[StationId].id,"_ofuna");
            const double Z=1.377;
            double End=StationGates?-20.*PlatformCars-9.:-299.9;
            auto CaseTo=[&](double Next) {
                double Length=Next-End;
                if(Length<=0.)return;
                const int32 Pieces=FMath::Max(1,FMath::CeilToInt(float(Length/2.55)));
                for(int32 J=0;J<Pieces;++J){
                    const double X=End+Length*(J+.5)/Pieces;
                    Bank[Cabinet].Add(Pose(X,Y,Z,Length/Pieces,Ofuna?.89:1.));
                    if(Ofuna)Bank[Cabinet].Add(Pose(X+.39*Length/Pieces,Y,Z+.85,.14,.19));
                }
            };
            for(size_t J=0;J<Layout.bays.size();++J) {
                const auto& Bay=Layout.bays[J];
                // Shared 8/10 car position: allow the cab-side door more room.
                const bool Wide=Ofuna && Bay.car==7 && Bay.door==3;
                const double Half=Wide?1.72:1.4;
                CaseTo(Bay.x-Half);
                End=Bay.x+Half;
                if(Working && Bay.car>=0 && !Bay.serves())++Fixed;
                for(int Sign:{-1,1}) {
                    const double Limit=Sign<0?(J?Bay.x-Layout.bays[J-1].x:10.):
                        (J+1<Layout.bays.size()?Layout.bays[J+1].x-Bay.x:10.);
                    const double Pocket=std::clamp((Limit-2.*Half)*.5,.12,Half*.5);
                    for(int Panel=0;Panel<2;++Panel) {
                        const double Track=Y+(Panel?-.034:.034)+(Sign<0?-.009:.009);
                        const auto A=Pose(Bay.x+Sign*Half*(.25+.50*Panel),Track,Z,Half/1.4,Ofuna?.85:1.);
                        const auto B=Pose(Bay.x+Sign*(Half+Pocket*.5),Track,Z,Pocket/.7,Ofuna?.85:1.);
                        Bank[Leaf].Add(A,Working && Bay.serves()?&B:nullptr);
                    }
                }
            }
            CaseTo(StationGates?8.:18.8);
        } else {
            const double Z=1.366;
            auto Post=[&](double At,bool Moves) {
                Bank[Tower].Add(Pose(At,Y,Z));
                const auto A=Pose(At,Y,Z),B=Pose(At,Y,Z+1.27);
                Bank[Lift].Add(A,Moves?&B:nullptr);
            };
            bool Previous=false;
            for(const auto& Rope:Layout.ropes) {
                const bool Moves=Working && Rope.car>=0;
                Post(Rope.a,Moves || Previous);
                const double X=.5*(Rope.a+Rope.b),Scale=(Rope.b-Rope.a)/20.;
                const auto A=Pose(X,Y,Z,Scale),B=Pose(X,Y,Z+2.107,Scale,.288);
                Bank[Ropes].Add(A,Moves?&B:nullptr);
                Previous=Moves;
            }
            if(!Layout.ropes.empty())Post(Layout.ropes.back().b,Previous);
        }
    }
    for(auto& Part:Bank)if(Part.Mesh && Part.Poses.Num())Part.Mesh->AddInstances(Part.Poses,false);
}
void FOTPlatformView::Update(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line,
                             uint64 Id,double Head,int32 Cell,ot::rail::XY Origin,float DoorOpen) {
    const auto& S=Sim.currentSnapshot();
    Kind=Slots=Active=Fixed=0;Fraction=0.f;Misaligned=false;
    Current=-1;
    ot::rail::GateSite Sites[SectionCount]={Line.Gates.shin,Line.Gates.second,Line.Gates.airport,{},{}};
    int32 StationKeys[SectionCount]={-1,-1,-1,-1,-1};
    const bool Negishi=LocalDoors(Sim,Line);
    if(Line.sotetsuRoute() || Negishi){
        const int32 N=Negishi?Line.Branch.info->count:ot::rail::sagami::Count;
        const bool ThroughGates=TokyuGateRoute(Line);
        for(int32 I=0;I<N;++I){
            if(ThroughGates && !ot::rail::sagami::modernGates(Line.Branch.info->stops[I].id))continue;
            const double Mark=Negishi?Line.Branch.mark(I):ot::rail::sagami::stop(I,Line.fromEbina());
            if(Head<=Mark-695. || Head>=Mark+412.)continue;
            const int32 Rolling=3+I%2;
            Sites[Rolling]={ot::rail::GateSite::SlidingIsland,Mark};
            StationKeys[Rolling]=I;
        }
    }
    for(int I=0;I<SectionCount;++I) {
        auto& Section=Sections[I];
        const auto Site=Sites[I];
        const bool Visible=Site.kind && Head>Site.mark-815. && Head<Site.mark+535.;
        if(Section.Visible!=Visible) {
            Section.Visible=Visible;
            Section.Root->SetVisibility(Visible,true);
        }
        if(!Visible)continue;
        if(!Section.Bound || Section.Session!=Id || Section.Generation!=S.generation || Section.Station!=StationKeys[I])
            Section.Rebuild(Sim,Line,Site,Id,StationKeys[I]);
        if(Section.Cell!=Cell) {
            const auto P=Line.point(Site.mark)-Origin;
            Section.Root->SetRelativeLocation(FVector(P.x*100.,P.y*100.,0));
            Section.Cell=Cell;
        }
        const double Delta=std::abs(Head-Site.stop(Line.down));
        const bool At=Delta<=2.001 && Section.Serves;
        const float Open=At?float(ot::game::doors::smooth(DoorOpen)):0.f;
        if(!FMath::IsNearlyEqual(Open,Section.Last)) {
            for(auto& Bank:Section.Bank)Bank.Apply(Open);
            Section.Last=Open;
        }
        if((Site.platform(Head) && (I<3 || Head>=Site.mark-211.)) || At) {
            Current=I;
            Kind=Site.kind;Slots=Section.Slots;Active=Section.Active;Fixed=Section.Fixed;Fraction=Open;
            Misaligned=At && !ot::game::doors::aligned(Site,Line.down,Head) && S.phase==ot::sim::RunPhase::Stopped;
        }
    }
}

// Test-only readback from the rendered ISMs. Detect a missed GPU submission
// request or a stale transform without measuring this in a normal run.
bool FOTPlatformView::Inspect(int32& Moved)const {
    Moved=0;
    if(!Kind || Missing || Current<0 || Current>=SectionCount)return false;
    const auto& Section=Sections[Current];
    const auto& Part=Section.Bank[Kind==ot::rail::GateSite::SlidingIsland?Leaf:Ropes];
    if(!Section.Visible || !Part.Mesh || Part.Mesh->GetInstanceCount()!=Part.Poses.Num())return false;
    const int Panels=Kind==ot::rail::GateSite::SlidingIsland?4:1;
    if(Part.Poses.Num()!=Slots*Panels*Section.Faces || Part.Motion.Num()!=Active*Panels)return false;
    for(int32 I=0;I<Part.Poses.Num();++I) {
        FTransform Actual;
        if(!Part.Mesh->GetInstanceTransform(I,Actual,false) || !Actual.Equals(Part.Poses[I],.01f))return false;
    }
    for(const auto& Entry:Part.Motion) {
        FTransform Actual;
        if(!Part.Mesh->GetInstanceTransform(Entry.Index,Actual,false))return false;
        if(!Actual.Equals(Entry.Closed,.01f))++Moved;
        if(Fraction>.9999f && !Actual.Equals(Entry.Opened,.01f))return false;
    }
    if(Moved%Panels)return false;
    Moved/=Panels;
    return Moved==(Fraction>.001f?Active:0);
}
