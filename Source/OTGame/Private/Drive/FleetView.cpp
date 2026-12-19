#include "FleetView.h"
#include "Headboard.h"
#include "PlatformDoors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"

namespace {
bool IsDisplay(const FString& Id) {
    return Id.EndsWith(TEXT("_Signs")) || Id.EndsWith(TEXT("_Side"));
}
const TCHAR* Family(int I) {
    return I==0?TEXT("113"):I==1?TEXT("E217"):TEXT("E235");
}
}

UStaticMesh* FOTFleet::Load(const FString& Id) {
    const auto Ref=FString::Printf(TEXT("/Game/OT/Fleet/SM_OT_%s.SM_OT_%s"),*Id,*Id);
    return LoadObject<UStaticMesh>(nullptr,*Ref);
}
void FOTFleet::Init(AActor* InScene) {
    Scene=InScene;
    Root=NewObject<USceneComponent>(Scene);
    Root->SetupAttachment(Scene->GetRootComponent());
    Root->RegisterComponent();
    auto Part=[&](const TCHAR* Id){
        auto* C=NewObject<UStaticMeshComponent>(Scene);
        C->SetupAttachment(Root);
        C->SetStaticMesh(Load(Id));
        if (!C->GetStaticMesh()) ++Missing;
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->RegisterComponent();
        return C;
    };
    Needle=Part(TEXT("CabNeedle"));
    PowerHandle=Part(TEXT("CabPower"));
    BrakeHandle=Part(TEXT("CabBrake"));
    Main=Part(TEXT("CabMain"));
}
UInstancedStaticMeshComponent* FOTFleet::Batch(const FString& Id) {
    if (auto** Found=Groups.Find(Id)) return *Found;
    auto* C=NewObject<UInstancedStaticMeshComponent>(Scene);
    C->SetupAttachment(Root);
    const FString AssetId=Id.Replace(TEXT("_Aux_Signs"),TEXT("_Signs"));
    C->SetStaticMesh(Load(AssetId));
    if (!C->GetStaticMesh()) {++Missing; UE_LOG(LogTemp,Error,TEXT("Missing stock asset %s"),*Id);}
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetCanEverAffectNavigation(false);
    const bool Display=IsDisplay(Id);
    C->SetCastShadow(Cast && !Display);
    if (!Display && Id.StartsWith(TEXT("R")) && C->GetStaticMesh()) {
        if (!MetalMID) MetalMID=C->CreateDynamicMaterialInstance(0);
        else C->SetMaterial(0,MetalMID);
        if (C->GetNumMaterials()>1) {
            if (!GlassMID) GlassMID=C->CreateDynamicMaterialInstance(1);
            else C->SetMaterial(1,GlassMID);
        }
        LastWet=-1.f;
    }
    if (Display) {
        C->SetCullDistances(14000,18000);
        auto* DisplayMat=C->CreateDynamicMaterialInstance(0);
        if(DisplayMat && Id.EndsWith(TEXT("_Aux_Signs")))DisplayMat->SetScalarParameterValue(TEXT("UseAuxiliaryId"),1.f);
        if (!DisplayMat)++Missing;
        else if (StationNumbers && Id.StartsWith(TEXT("RE235_"))) {
            DisplayMat->SetTextureParameterValue(TEXT("StationNumbers"),StationNumbers);
            DisplayMat->SetScalarParameterValue(TEXT("UseStationNumbers"),1.f);
        }
    }
    C->RegisterComponent();
    Groups.Add(Id,C);
    return C;
}
void FOTFleet::SetEnvironment(const FLinearColor& Light,float Wet,float Tunnel) {
    // Single update across the whole consist when lighting actually changes.
    const FLinearColor Probe=Light*(1.f-.96f*Tunnel);
    if (LastWet==Wet && LastProbe.Equals(Probe,.001f))return;
    LastWet=Wet;LastProbe=Probe;
    if (GlassMID) GlassMID->SetVectorParameterValue(TEXT("ProbeLight"),Probe);
    if (MetalMID) {
        MetalMID->SetVectorParameterValue(TEXT("ProbeLight"),Probe);
        MetalMID->SetScalarParameterValue(TEXT("Wetness"),Wet*.38f);
    }
}
void FOTFleet::AddCar(ot::game::CarLayout P,float Centre,float Pitch,int I,bool First,bool Last) {
    using ot::game::CarKind;
    const auto& G=P.geometry();
    const float Dir=P.reverse?-1.f:1.f;
    const auto Prefix=FString::Printf(TEXT("R%s_"),Family(P.series));
    const TCHAR* Names[]={TEXT("Front"),TEXT("Coach"),TEXT("Green4"),TEXT("Green5")};
    const FRotator Yaw(0.f,P.reverse?180.f:0.f,0.f);
    const FTransform T(Yaw,FVector(Centre*100.f,0,0));
    auto Attach=[&](UInstancedStaticMeshComponent* Instance,const FTransform& Local,float Travel=0.f,int32 Side=0,bool WithinTaura=true) {
        const int32 Index=Instance->AddInstance(Local);
        Attachments.Add(FAttachment{Instance,Index,I,Local,Centre,Travel,Side,.5f*G.bogieCentres,WithinTaura});
    };
    Attach(Batch(Prefix+Names[int(P.kind)]),T);
    if (P.kind==CarKind::Front || P.kind==CarKind::Coach)
        Attach(Batch(Prefix+(P.kind==CarKind::Front?(P.additional?TEXT("Aux_Signs"):TEXT("Signs")):TEXT("Side"))),T);
    if (P.kind==CarKind::Green4) Green4M=Centre;
    if (P.kind==CarKind::Green5) Green5M=Centre;
    if (P.kind==CarKind::Front) {
        if (First || Last) Attach(Batch(Prefix+(First?TEXT("Head"):TEXT("Tail"))),T);
        const auto Face=FVector((Centre+Dir*Pitch*.5f)*100.f,0,0);
        Attach(Batch(FString(TEXT("Cab"))+Family(P.series)),FTransform(Yaw,Face));
        if (First) {
            Series=P.series;
            const bool Lcd=Series==2, Old=Series==0;
            Needle->SetRelativeLocation(Face+(Lcd?FVector(-102.4f,-79.6f,209.4f):FVector(-101.3f,-79.5f,208.6f)));
            Needle->SetRelativeScale3D(FVector(Lcd?.84f:1.f));
            Main->SetRelativeLocation(Face+FVector(-124.8f,-114.9f,204.f));
            PowerHandle->SetRelativeLocation(Face+FVector(-124.8f,-114.9f,208.7f));
            BrakeHandle->SetRelativeLocation(Face+FVector(-124.8f,-39.2f,208.7f));
            Main->SetVisibility(!Old);
            PowerHandle->SetVisibility(Old);
            BrakeHandle->SetVisibility(Old);
            Needle->SetVisibility(true);
        }
    }
    if (P.collector) Attach(Batch(Prefix+TEXT("Pan")),FTransform(Yaw,FVector((Centre-Dir*6.217f)*100.f,0,0)));
    if (P.reserve) Attach(Batch(TEXT("OppRoof_FoldSingle")),
        FTransform(FRotator(0,P.reverse?0.f:180.f,0),FVector((Centre+Dir*6.217f)*100.f,0,0)));
    const auto LeafId=Prefix+(P.green()?(P.series==0 && P.kind==CarKind::Green5?TEXT("Door5"):TEXT("Door4")):TEXT("Door"));
    auto* Panel=Batch(LeafId);
    for (int k=0;k<G.portals;++k) {
        for (const int Side:{1,-1}) for (const int Sign:{-1,1}) {
            if (P.green() && Sign!=(k==0?-1:1)) continue;
            const float Local=ot::game::leafCenter(G,k,Sign,0);
            const FVector Q((Centre+Dir*Local)*100,Side*(G.halfWidth-.013f)*100,0);
            FRotator R(0,Side>0?0.f:180.f,0);
            Attach(Panel,FTransform(R,Q),Dir*Sign*G.leaf*100,Side,
                ot::game::tauraHasPlatform(Centre+Dir*G.doors[k],G.leaf));
        }
    }
}
void FOTFleet::Assemble(const ot::sim::Simulation& Sim,int Gallery) {
    using namespace ot::game;
    for (auto& Pair:Groups) Pair.Value->ClearInstances();
    for (auto* Part:{Needle,Main,PowerHandle,BrakeHandle}) Part->SetVisibility(false);
    Green4M=Green5M=DoorOpen=0.f;
    CutCar=-1;
    Attachments.Reset();
    if (Gallery>=0) {
        Series=Gallery%3;
        const int Group=Gallery/3;
        if (Group==4) {
            const float Pitch=kGeometry[Series][2].pitch;
            AddCar({Series,CarKind::Green5,false,false},Pitch*.5f,Pitch,0,false,false);
            AddCar({Series,CarKind::Green4,false,false},-Pitch*.5f,Pitch,1,false,false);
        } else {
            const CarKind Type=Group==1 || Group==7 || Group==8?CarKind::Green4:
                Group==2 || Group==9?CarKind::Green5:Group==3?CarKind::Coach:CarKind::Front;
            const auto Pitch=kGeometry[Series][int(Type)].pitch;
            AddCar({Series,Type,Group==5,Group==3},0,Pitch,0,Type==CarKind::Front && Group!=5,Group==5);
        }
        return;
    }
    const auto Cars=renderConsist(Sim.resolvedFormation().cars);
    // During forward driving the camera can yaw at most 46 degrees. Even at
    // the default horizontal FOV, trailing coaches are outside the frustum.
    // Do not submit an entire ISM containing the far cab and its instruments.
    for (size_t i=0;i<Cars.size() && (!LeadingOnly || i==0);++i) {
        const auto& Car=Cars[i];
        AddCar(Car.layout,Car.centre,Car.nose-Car.tail,int(i),i==0,i+1==Cars.size());
    }
}
void FOTFleet::Conform(const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose,double HeadM,
                       int Side,float Fraction,int Cut,bool Rebuild) {
    const bool Curved=!LeadingOnly && Line.active() && (Line.coastal(HeadM-350.) || Line.Metro.active());
    const bool Repose=Curved || CurvedLast;
    CurvedLast=Curved;
    const bool DoorChanged=Rebuild || !FMath::IsNearlyEqual(DoorOpen,Fraction) || Cut!=CutCar || Side!=PlatformSide;
    if (!Repose && !DoorChanged) return;
    DoorOpen=Fraction; CutCar=Cut; PlatformSide=Side;
    const float Smooth=Fraction*Fraction*(3.f-2.f*Fraction);
    TSet<UInstancedStaticMeshComponent*> Affected;
    int32 Previous=-1;
    FTransform Body=FTransform::Identity;
    for (const auto& A:Attachments) {
        if (!Repose && !A.Side)continue;
        if (Curved && A.Car!=Previous) {
            const auto Frame=Line.car(HeadM+A.Centre,0,A.HalfBase);
            const auto Relative=CabPose.relative(Frame.p);
            const auto CabRotation=FRotator(float(Line.carPitch(HeadM-10.)),0,0).Quaternion().Inverse();
            const auto Rotation=CabRotation*FRotator(float(Line.carPitch(HeadM+A.Centre,A.HalfBase)),
                float(Frame.axis.unrotate(CabPose.axis).degrees()),0).Quaternion();
            const double Dz=Line.carHeight(HeadM+A.Centre,A.HalfBase)-Line.cabHeight(HeadM);
            const auto Centre=CabRotation.RotateVector(FVector(100.*Relative.x,100.*Relative.y,100.*Dz));
            Body=FTransform(Rotation,Centre-Rotation.RotateVector(FVector(100.f*A.Centre,0,0)));
            Previous=A.Car;
        }
        FTransform Local=A.Local;
        if (A.Side==Side && A.Car!=Cut && (Cut<0 || A.WithinTaura))
            Local.AddToTranslation(FVector(A.Travel*Smooth,-.5f*Smooth*A.Side,0));
        A.Batch->UpdateInstanceTransform(A.Index,Local*Body,false,false,true);
        Affected.Add(A.Batch);
    }
    for (auto* B:Affected) B->MarkRenderStateDirty();
}
void FOTFleet::SetHeadboard(int Page,bool Force) {
    if (!Force && Page==HeadboardPage)return;
    HeadboardPage=Page;
    const TCHAR* Name=(Page==11 || Page==12)?TEXT("SobuBoards"):TEXT("CarSigns");
    auto* Atlas=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/OT/Textures/T_OT_%s.T_OT_%s"),Name,Name));
    if(!Atlas)++Missing;
    for (auto& Pair:Groups) {
        if (!IsDisplay(Pair.Key) || !Pair.Value->GetInstanceCount())continue;
        if (auto* Sign=::Cast<UMaterialInstanceDynamic>(Pair.Value->GetMaterial(0))) {
            if(Atlas)Sign->SetTextureParameterValue(TEXT("Headboard"),Atlas);
            Sign->SetScalarParameterValue(TEXT("Page"),float(Atlas?Page:-1));
        }
    }
}
void FOTFleet::Update(const ot::sim::Simulation& Sim,uint64 Session,int View,int Gallery,
                      const FVector& Front,float Power,float Brake,bool Shadows,
                      const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose) {
    using ot::sim::RunPhase;
    const auto& S=Sim.currentSnapshot();
    if (Cast!=Shadows) {
        Cast=Shadows;
        for (auto& Pair:Groups) Pair.Value->SetCastShadow(Cast && !IsDisplay(Pair.Key));
    }
    const bool Only=Gallery<0 && View==0 && !Shadows;
    bool Rebuild=false;
    if (LastSession!=Session || LastGeneration!=S.generation || LastGallery!=Gallery || S.tick<LastTick || Only!=LeadingOnly) {
        const float PriorOpen=LastSession==Session && LastGeneration==S.generation && LastGallery==Gallery?DoorOpen:0.f;
        LeadingOnly=Only;
        Assemble(Sim,Gallery);
        const auto& Calls=Sim.service().calls;
        SetHeadboard(ot::game::headboardPage(Calls.empty()?std::string_view{}:
                                                std::string_view(Calls.back().nodeId),Gallery>=0),true);
        Rebuild=true;
        DoorOpen=PriorOpen;
        LastSession=Session; LastGeneration=S.generation; LastGallery=Gallery;
        LastTick=S.tick;
    }
    const float Dt=FMath::Min(float(S.tick-LastTick)/60.f,.25f);
    LastTick=S.tick;
    if (Gallery<0) {
        const bool AtStop=S.phase==RunPhase::Stopped || S.phase==RunPhase::Joining || S.phase==RunPhase::Completed;
        const double Head=Line.location(S.pathM);
        const auto Site=Line.Gates.here(Head);
        const bool Open=AtStop && (!Site.jo ||
            (ot::game::doors::callAt(Site,Sim.service()) && ot::game::doors::aligned(Site,Line.down,Head)));
        const int Cut=S.activeDoorCut?int(S.activeDoorCut->carIndex):-1;
        const int Side=Line.rightAtStop(S.pathM)?1:-1;
        // At a completed terminus no further simulation ticks arrive.
        const float Fraction=S.phase==RunPhase::Completed?1.f:S.phase==RunPhase::Paused?DoorOpen:FMath::Clamp(DoorOpen+(Open?Dt*.9f:-Dt*1.3f),0.f,1.f);
        // Do not release blocked leaves until the allowed doors are shut.
        Conform(Line,CabPose,S.pathM,Side,Fraction,
                Cut<0 && !Open && Fraction>0.f?CutCar:Cut,Rebuild);
    }
    const float Running=Gallery<0?FMath::Clamp(float(S.speedMps)*.055f,0.f,1.f):0.f;
    const float M=float(FMath::Fmod(S.pathM,1000.0));
    Roll=Running*(.077f*FMath::Sin(M*.4775221f)+.043f*FMath::Sin(M*.7100f));
    Bounce=Running*(.181f*FMath::Sin(M*.644f)+.077f*FMath::Cos(M*1.307f));
    Root->SetRelativeLocationAndRotation(Front+FVector(0,0,RailZ+Bounce),FRotator(float(Line.carPitch(S.pathM-10.)),float(CabPose.axis.degrees()),Roll));
    Needle->SetRelativeRotation(FRotator(0,0,FMath::RadiansToDegrees(
        -2.33f+4.66f*FMath::Clamp(float(S.speedMps)*3.6f/140.f,0.f,1.f))));
    PowerHandle->SetRelativeRotation(FRotator(0,Power*74.f-15.f,0));
    BrakeHandle->SetRelativeRotation(FRotator(0,18.f-Brake*83.f,0));
    Main->SetRelativeRotation(FRotator(35.f*Power-Brake*45.f,0,0));
}
void FOTFleet::Close() {
    MetalMID=GlassMID=nullptr;LastWet=-1.f;
    Groups.Empty(); Attachments.Empty(); Scene=nullptr;Root=nullptr;StationNumbers=nullptr;
    Needle=Main=PowerHandle=BrakeHandle=nullptr;
}
