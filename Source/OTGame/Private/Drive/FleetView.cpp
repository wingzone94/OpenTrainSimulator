#include "FleetView.h"
#include <algorithm>
#include "Headboard.h"
#include "BranchServices.h"
#include "Tokyu.h"
#include "PlatformDoors.h"
#include "UnoCoupling.h"
#include "DoorCycle.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "OdakyuMesh.inl"
#include "RegionalRuntime.inl"
#include "CoastalMesh.inl"

namespace {
bool IsDisplay(const FString& Id) {
    return Id.StartsWith(TEXT("OTLED_")) || Id.EndsWith(TEXT("_Signs")) || Id.EndsWith(TEXT("_Side"));
}
const TCHAR* Family(int I) {
    return I==0?TEXT("113"):I==1?TEXT("E217"):TEXT("E235");
}
}

UStaticMesh* FOTFleet::Load(const FString& Id) {
    if(Id.StartsWith(TEXT("OTLED_")))return CoastalPiece(Id,true);
    if(const auto* Set=CoastalSet(Id)){
        if(Id.EndsWith(TEXT("_Desk")))return Load(FString::Printf(TEXT("RSO_B3%s_Desk"),Set->Desk));
        return CoastalPiece(Id,false);
    }
    if(Id.StartsWith(TEXT("O3_")))return OdakyuBody(Id.Mid(3));
    if(const int Index=RegionalTrainIndex(Id);Index>=0)return RegionalPiece(Index,Id);
    const auto Ref=FString::Printf(TEXT("/Game/OT/Fleet/SM_OT_%s.SM_OT_%s"),*Id,*Id);
    return LoadObject<UStaticMesh>(nullptr,*Ref);
}
bool FOTFleet::RuntimeBody(const char* Mesh){
    return CoastalFamily(Mesh) || std::string_view(Mesh)=="HR521" || ot::game::regional::identify(Mesh)!=ot::game::regional::Model::None;
}
UStaticMesh* FOTFleet::PrepareTrainPiece(const FString& Id){
    return Batch(Id)->GetStaticMesh();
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
    DemandPointer=Part(TEXT("CabNeedle"));
    RightController=Part(TEXT("CabMain"));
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
    if (!Display && Id.StartsWith(TEXT("R")) && !Id.StartsWith(TEXT("R521_")) &&
        !Id.StartsWith(TEXT("RSO_")) && C->GetStaticMesh()) {
        if (!MetalMID) MetalMID=C->CreateDynamicMaterialInstance(0);
        else C->SetMaterial(0,MetalMID);
        if (C->GetNumMaterials()>1) {
            if (!GlassMID) GlassMID=C->CreateDynamicMaterialInstance(1);
            else C->SetMaterial(1,GlassMID);
        }
        LastWet=-1.f;
    }
    // Branch meshes use a separate atlas on slot zero. Bind just the
    // translucent layer, including doors, to one component-owned material.
    // Retain the exterior tint when a menu changes coaches or time of day.
    if (!Display && Id.StartsWith(TEXT("RSO_B3")) && C->GetStaticMesh() && C->GetNumMaterials()>1) {
        if (!BranchGlassMID) BranchGlassMID=C->CreateDynamicMaterialInstance(1);
        else C->SetMaterial(1,BranchGlassMID);
        if (!BranchGlassMID) ++Missing;
        LastWet=-1.f;
    }
    // Cab interiors dim their reflections in a tunnel like the glass does.
    if (Id.StartsWith(TEXT("RSO_B3")) && Id.EndsWith(TEXT("_Desk")) && C->GetStaticMesh()) {
        if (!BranchDeskMID) BranchDeskMID=C->CreateDynamicMaterialInstance(0);
        else C->SetMaterial(0,BranchDeskMID);
        LastWet=-1.f;
    }
    // Run-time train materials are already dynamic. Avoid creating a MID
    // whose parent is another MID; this also preserves each body's palette.
    else if((RegionalTrainIndex(Id)>=0 || CoastalSet(Id)) && C->GetStaticMesh()){
        for(int32 Mat=0;Mat<C->GetNumMaterials();++Mat){
            if(Mat==1)continue;
            FLinearColor Day;
            auto* Paint=::Cast<UMaterialInstanceDynamic>(C->GetMaterial(Mat));
            if(Paint && Paint->GetVectorParameterValue(FMaterialParameterInfo(TEXT("ProbeLight")),Day))
                BodySkins.Add({Paint,Paint,Day});
        }
        LastWet=-1.f;
    }
    // So do their bodies: the window pillars are seen from the driver's seat.
    else if (!Display && (Id.StartsWith(TEXT("RSO_")) || Id.StartsWith(TEXT("R521_"))) && C->GetStaticMesh()) {
        auto* Source=C->GetMaterial(0);
        auto* Skin=BodySkins.FindByPredicate([&](const FBodySkin& S){return S.Source==Source;});
        FLinearColor Day;
        if (Skin) C->SetMaterial(0,Skin->Mid);
        else if (Source && Source->GetVectorParameterValue(FMaterialParameterInfo(TEXT("ProbeLight")),Day)) {
            if (auto* Mid=C->CreateDynamicMaterialInstance(0)) BodySkins.Add({Source,Mid,Day});
        }
        LastWet=-1.f;
    }
    if (Display) {
        C->SetCullDistances(14000,18000);
        auto* DisplayMat=C->CreateDynamicMaterialInstance(0);
        if(DisplayMat && Id.EndsWith(TEXT("_Aux_Signs")))DisplayMat->SetScalarParameterValue(TEXT("UseAuxiliaryId"),1.f);
        if (!DisplayMat)++Missing;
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
    if (BranchGlassMID) {
        const FLinearColor GlassTint(.58f,.64f,.68f);
        BranchGlassMID->SetVectorParameterValue(TEXT("ProbeLight"),Probe*GlassTint);
    }
    if (BranchDeskMID) BranchDeskMID->SetVectorParameterValue(TEXT("ProbeLight"),Probe);
    for (auto& Skin:BodySkins) Skin.Mid->SetVectorParameterValue(TEXT("ProbeLight"),Skin.Day*(1.f-.96f*Tunnel));
    if (MetalMID) {
        MetalMID->SetVectorParameterValue(TEXT("ProbeLight"),Probe);
        MetalMID->SetScalarParameterValue(TEXT("Wetness"),Wet*.38f);
    }
}
const TCHAR* FOTFleet::BoardRole(int Model) const {
    using T=ot::data::TrainSeries;
    if(ForOkayama)return TEXT("Return");
    const auto Type=ot::game::expansion::Drivers[Model].series;
    if(Model==ot::game::expansion::Uno227){
        if(ForHiroshima)return TEXT("Hiroshima");
        if(ForShimonoseki)return TEXT("Shimonoseki");
    }
    const FString Note(UTF8_TO_TCHAR(RunNote));
    const bool Kinds=Type==T::Series311 || Type==T::Series313_5000 || Type==T::Series221 || Type==T::Series223_2000 || Type==T::Series225_0;
    if(Kinds && Lakeside)return Note==TEXT("special")?TEXT("KoseiSpecial"):TEXT("Kosei");
    if(Kinds && ForNamba)return Note==TEXT("rapid")?TEXT("NambaRapid"):TEXT("Namba");
    if(Kinds && Note==TEXT("special"))return TEXT("Special");
    if(Kinds && Note==TEXT("rapid"))return TEXT("Rapid");
    if(Type==T::SeriesE231_1000_Ten || Type==T::SeriesE233_3000_Ten)return TEXT("Atami");
    if((Type==T::SeriesE131_1000 || Type==T::Series103_Tsurumi || Type==T::Series205_1100) && Note==TEXT("sea"))return TEXT("Sea");
    return TEXT("Board");
}
void FOTFleet::AddCar(ot::game::CarLayout P,float Centre,float Pitch,int I,bool First,bool Last,bool TokyoFirst) {
    using ot::game::CarKind;
    namespace ex=ot::game::expansion;
    if(DetailPreview && First)PreviewNoseCm=(Centre+.5f*Pitch)*100.f;
    if(!PriorContentProbe && P.branch==ex::stock(ot::data::TrainSeries::Odakyu60000) &&
       !First && !Last && (RunRoute==ex::Route::OdakyuDown || RunRoute==ex::Route::OdakyuUp)){
        const auto Body=ex::m600Body(I,RunRoute==ex::Route::OdakyuDown);
        if(Body.joint){P.kind=CarKind::Front;P.reverse=Body.reverse;}
        P.collector=Body.collector;
    }
    if(P.branch==ex::stock(ot::data::TrainSeries::Series201_Yamatoji) &&
       (RunRoute==ex::Route::PilotZI || RunRoute==ex::Route::PilotZJ))
        P.collector=ex::yamatojiCollector(I,RunRoute==ex::Route::PilotZI);
    const bool Sleeper=P.branch==ex::stock(ot::data::TrainSeries::SeriesEF81_24);
    // Before the RC5 sleeper pass all intermediate meshes faced the head.
    if(PriorContentProbe && P.branch==ex::stock(ot::data::TrainSeries::Series285) &&
       I>0 && I<6)P.reverse=false;
    const bool Native521=P.branch==ex::stock(ot::data::TrainSeries::Series521_Hokuriku);
    if(Sleeper){
        // A service always starts with a locomotive and ends with a coach.
        P.reverse=Last;P.kind=First?CarKind::Front:CarKind::Coach;P.collector=First;
        Pitch=P.geometry().pitch;
    }
    const auto& G=P.geometry();
    const float Dir=P.reverse?-1.f:1.f;
    // Unit cars 4 and 5 of the Tokaido 113, 211, E231 and E233 are Green cars.
    const bool Guest=P.branch>=0 && P.green();
    const auto Prefix=FString::Printf(TEXT("R%s_"),Family(P.series));
    const TCHAR* Names[]={TEXT("Front"),TEXT("Coach"),TEXT("Green4"),TEXT("Green5")};
    const FRotator Yaw(0.f,P.reverse?180.f:0.f,0.f);
    const FTransform T(Yaw,FVector(Centre*100.f,0,0));
    auto Attach=[&](UInstancedStaticMeshComponent* Instance,const FTransform& Local,float Travel=0.f,int32 Side=0,bool WithinTaura=true,float Inset=.5f) {
        const int32 Index=Instance->AddInstance(Local);
        Attachments.Add(FAttachment{Instance,Index,I,Local,Centre,Travel,Side,.5f*G.bogieCentres,WithinTaura,Inset});
    };
    int32 TrainHeadAnchor=-1;
    auto ClassPanel=[&](float X,float Y,float Z,float PitchDeg,float YawDeg,float Width,float Height){
        auto& Panel=ClassPanels[First?0:1];
        Panel.Anchor=TrainHeadAnchor>=0?TrainHeadAnchor:Attachments.Num()-1;
        Panel.Offset=FTransform(FRotator(PitchDeg,YawDeg,0.f),FVector(X,Y,Z));
        Panel.Width=Width;Panel.Height=Height;
    };
    const auto FitCab=[&](){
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
    };
    if(P.branch>=0 && !Guest && !Native521){
        const auto& Type=ot::game::expansion::Drivers[P.branch];
        const FString Code=FString::Printf(TEXT("RSO_B3%s_"),UTF8_TO_TCHAR(Type.mesh));
        // The two cabs that face each other inside a coupled Shonan are dark.
        const bool Joint=!First && !Last && P.kind==CarKind::Front;
        const TCHAR* Role=First?TEXT("End"):Last?TEXT("Rear"):Joint?
            (PriorContentProbe && Type.series==ot::data::TrainSeries::SeriesE233_5000?TEXT("Rear"):TEXT("Idle")):P.collector?(P.reserve?TEXT("PanSpare"):TEXT("Pan")):TEXT("Mid");
        const bool Is3268=Type.series==ot::data::TrainSeries::Odakyu3000;
        const bool NightGreen=Sleeper && std::string_view(RunNote).find("トワイライト")!=std::string_view::npos;
        const bool Kameyama=Type.series==ot::data::TrainSeries::SeriesKiHa120 &&
            (RunRoute==ex::Route::PilotZG || RunRoute==ex::Route::PilotZH);
        const FString Shell=Is3268?FString(TEXT("O3_")):NightGreen?Code+TEXT("Twilight"):
            Kameyama?Code+TEXT("Kameyama"):Code;
        const auto RegionalKind=ot::game::regional::identify(Type.mesh);
        if(!PriorContentProbe && Type.series==ot::data::TrainSeries::Series321 && (First || Last) && P.collector)
            Role=First?TEXT("EndPan"):TEXT("RearPan");
        if(RegionalKind==ot::game::regional::Model::Alpine127 && P.collector)
            Role=First?TEXT("EndPan"):TEXT("RearPan");
        if(!First && !Last && ot::game::regional::express(RegionalKind)){
            // The 6+3-car sets face one another at two intermediate driving ends.
            const int Split=RunRoute==ex::Route::PilotQ5?3:6;
            if(I==Split-1 || I==Split)Role=((I==Split)!=P.reverse)?TEXT("Idle"):TEXT("IdleBack");
        }
        if(!PriorContentProbe && Type.series==ot::data::TrainSeries::Series285 && I>0 && I<6 && !Joint){
            const int Number=ex::sunriseNumber(I,TokyoFirst);
            if(Number==4)Role=TEXT("Deluxe");
            if(Number==5)Role=TEXT("Nobi");
        }
        const float BranchStretch=Type.series==ot::data::TrainSeries::Series285?G.pitch/20.f:1.f;
        Attach(Batch(Shell+Role),FTransform(Yaw,T.GetTranslation(),FVector(BranchStretch,1.f,1.f)));
#include "RegionalMark.inl"
        if(Is3268 && I>=0 && I<6){
            // 3268 leads toward Shinjuku and Katase-Enoshima, 3468 toward
            // Fujisawa. Keep the physical numbers when changing driving ends.
            static const TCHAR* const Numbers[]={TEXT("3268"),TEXT("3218"),TEXT("3318"),
                                                  TEXT("3368"),TEXT("3418"),TEXT("3468")};
            const bool To3268=RunRoute==ex::Route::EnoshimaUp ||
                              RunRoute==ex::Route::EnoshimaSea || FujiCabChanged;
            const TCHAR* Number=Numbers[To3268?I:5-I];
            const auto Label=[&](int Slot,float X,float Y,float Z,float Angle,bool Front){
                auto& Mark=FrontMarks[Slot];
                if(!Mark.Text){
                    Mark.Text=NewObject<UTextRenderComponent>(Scene);
                    Mark.Text->SetupAttachment(Root);
                    Mark.Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Mark.Text->SetHorizontalAlignment(EHTA_Center);
                    Mark.Text->SetVerticalAlignment(EVRTA_TextCenter);
                    Mark.Text->SetCastShadow(false);
                    Mark.Text->SetCullDistance(7500.f);
                    Mark.Text->RegisterComponent();
                }
                Mark.Text->SetTextRenderColor(Front?FColor(230,235,237):FColor(14,79,139));
                Mark.Text->SetText(FText::FromString(Number));
                Mark.Text->SetWorldSize(Front?11.7f:14.f);
                Mark.Text->SetXScale(Front?1.31f:1.2f);
                Mark.Anchor=Attachments.Num()-1;
                Mark.Offset=FTransform(FRotator(0,Angle,0),FVector(X,Y,Z));
                Mark.Text->SetRelativeTransform(Mark.Offset*T);
                Mark.Text->SetVisibility(true);
            };
            if(First || Last)Label(First?0:1,983.86f,92.f,172.9f,0.f,true);
            const float SideX=(First || Last)?-35.f:0.f;
            Label(2+I*2,SideX,-140.f,139.4f,-90.f,false);
            Label(3+I*2,SideX,140.f,139.4f,90.f,false);
        }
        if(First || (Last && !Sleeper)){
            TrainHeadAnchor=Attachments.Num()-1;
            // Independent K233 finish inside if(First || Last). Keep normal signs below.
            if(Type.series==ot::data::TrainSeries::SeriesE233_3000 ||
               Type.series==ot::data::TrainSeries::SeriesE233_3000_Ten){
                auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
                auto* Source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_PBR_Master.M_OT_PBR_Master"));
                if(Cube && Source){
                    auto Finish=[&](const TCHAR* Key,FLinearColor Tint,float Glow=0.f,bool Steel=false){
                        if(auto** Found=Groups.Find(Key))return *Found;
                        auto* Part=NewObject<UInstancedStaticMeshComponent>(Scene);
                        Part->SetupAttachment(Root);
                        Part->SetStaticMesh(Cube);
                        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        Part->SetCanEverAffectNavigation(false);
                        Part->SetCastShadow(Cast);
                        auto* Mid=UMaterialInstanceDynamic::Create(Source,Part);
                        // PBR master defaults to ballast on all three samplers.
                        // Match OTWorld's stainless and painted body materials.
                        const TCHAR* Surface=Steel?TEXT("StainlessBody"):TEXT("PaintedBody");
                        auto Bind=[&](const TCHAR* Parameter,const TCHAR* Suffix){
                            const FString Name=FString::Printf(TEXT("T_OT_%s_%s"),Surface,Suffix);
                            const FString Path=FString::Printf(TEXT("/Game/OT/Textures/%s.%s"),*Name,*Name);
                            if(auto* Map=LoadObject<UTexture2D>(nullptr,*Path))Mid->SetTextureParameterValue(Parameter,Map);
                            else ++Missing;
                        };
                        Bind(TEXT("BaseColorTex"),TEXT("BC"));
                        Bind(TEXT("NormalTex"),TEXT("N"));
                        Bind(TEXT("ORMTex"),TEXT("ORM"));
                        Mid->SetScalarParameterValue(TEXT("UVScaleU"),Steel?2.f:1.f);
                        Mid->SetScalarParameterValue(TEXT("UVScaleV"),1.f);
                        Mid->SetScalarParameterValue(TEXT("RoughnessScale"),Steel?.71f:Glow>0.f?.5f:.85f);
                        Mid->SetScalarParameterValue(TEXT("MetallicScale"),Steel?.44f:0.f);
                        Mid->SetScalarParameterValue(TEXT("Wetness"),0.f);
                        Mid->SetVectorParameterValue(TEXT("Tint"),Tint);
                        Mid->SetVectorParameterValue(TEXT("EmissiveColor"),Tint);
                        Mid->SetScalarParameterValue(TEXT("EmissiveStrength"),Glow);
                        Part->SetMaterial(0,Mid);
                        Part->RegisterComponent();
                        Groups.Add(Key,Part);
                        return Part;
                    };
                    auto* GreenK=Finish(TEXT("K233_Pine"),FLinearColor(.012f,.285f,.075f));
                    auto* OrangeK=Finish(TEXT("K233_Orange"),FLinearColor(.98f,.205f,.012f));
                    auto* RubberK=Finish(TEXT("K233_Rubber"),FLinearColor(.009f,.012f,.018f));
                    auto* SteelK=Finish(TEXT("K233_Edge"),FLinearColor(.45f,.49f,.53f),0.f,true);
                    auto PanelK=[&](UInstancedStaticMeshComponent* Part,float X,float Y,float Z,
                                    float D,float W,float H,float Angle=0.f){
                        Attach(Part,FTransform(FRotator(0.f,Angle,0.f),FVector(X,Y,Z),FVector(D,W,H)*.01f)*T);
                    };
                    PanelK(RubberK,745.f,0.f,250.f,4.f,250.f,155.f);
                    // K233_End front swells by 6.6 cm at the centre. Follow its
                    // arc in short chords, leaving the JR lettering above 186.6.
                    for(int K=-3;K<=3;++K){
                        const float Y=34.f*K;
                        const float X=986.54f-.000451f*Y*Y;
                        const float Angle=FMath::RadiansToDegrees(FMath::Atan(.000902f*Y));
                        const float W=34.14f+.000015f*Y*Y;
                        PanelK(GreenK,X,Y,157.15f,1.52f,W,25.1f,Angle);
                        PanelK(OrangeK,X,Y,178.08f,1.49f,W,16.84f,Angle);
                        // Brushed lower sill and narrow shadow above bumper.
                        PanelK(SteelK,X+1.25f,Y,137.1f,3.f,W,14.9f,Angle);
                        PanelK(RubberK,X+3.f,Y,128.75f,1.8f,W,1.8f,Angle);
                    }
                    // Leave the coupler at Z=80 and the sloping skirt cheeks
                    // exposed. Close the daylight under the draw gear only.
                    PanelK(RubberK,971.f,0.f,31.5f,9.f,92.f,24.f);
                    PanelK(SteelK,975.f,0.f,20.f,3.f,78.f,2.f);
                    for(float Sgn:{-1.f,1.f}){
                        PanelK(RubberK,970.f,Sgn*50.f,55.f,7.f,32.f,27.f);
                        // Retain original round white lenses and red rear lamps.
                        // Trim only the perimeter, clear of the destination board.
                        const float Angle=Sgn*5.f;
                        PanelK(RubberK,968.f,Sgn*96.f,317.8f,3.f,43.f,2.6f,Angle);
                        PanelK(RubberK,964.f,Sgn*96.f,343.f,3.f,43.f,2.6f,Angle);
                        PanelK(RubberK,964.5f,Sgn*117.f,330.f,5.f,2.4f,24.f,Angle);
                    }
                }else ++Missing;
            }
            if(Is3268){
                // Leave the glass clear for the driver. Use the service's board
                // so the same cab can lead to Shinjuku or the coast.
                const char* Sign3268=ex::citySign(RunRoute,RunNote,Type.series);
                if(!*Sign3268)Sign3268="Local";
                Attach(Batch(Code+UTF8_TO_TCHAR(Sign3268)),FTransform(FRotator::ZeroRotator,FVector(769.7f,22.91f,1.07f),FVector(.22f,.67f,.96f))*T);
            }
            // The existing K231/K233 boards read Tokyo or Atami. Mount a
            // route-specific LED plate directly on the cab at either end.
            else if(ex::pilot(RunRoute)){
                // Do not show a destination from the donor service.
                const auto* LocalTarget=CoastalTarget(RunRoute);
                if(LocalTarget && CoastalFamily(Type.mesh)){
                    Attach(Batch(FString::Printf(TEXT("OTLED_%s_%s"),UTF8_TO_TCHAR(Type.mesh),LocalTarget)),T);
                }else if(LocalTarget && (RunRoute==ex::Route::PilotZ4 || RunRoute==ex::Route::PilotZ5)){
                    const TCHAR* Badge=Type.series==ot::data::TrainSeries::SeriesE233_5000?TEXT("K5L"):TEXT("K1L");
                    Attach(Batch(FString::Printf(TEXT("OTLED_%s_%s"),Badge,LocalTarget)),T);
                }else if(Type.series==ot::data::TrainSeries::SeriesE233_5000){
                    const char* Destination=ex::keiyoPortionSign(RunRoute,P.additional);
                    Attach(Batch(Code+UTF8_TO_TCHAR(Destination)),T);
                }
            }
            else if(ex::shonanTrialRoute(RunRoute)){
                if(Type.series==ot::data::TrainSeries::SeriesE231_1000_Ten)
                    ClassPanel(978.8f,0.f,331.4f,6.f,0.f,80.f,22.f);
                else if(Type.series==ot::data::TrainSeries::SeriesE233_3000_Ten)
                    ClassPanel(970.8f,0.f,331.1f,11.5f,0.f,144.f,21.4f);
            }
            else if(const char* Sign=ot::game::expansion::citySign(RunRoute,RunNote,Type.series);*Sign && !ot::game::expansion::fixedBoard(P.branch))
                Attach(Batch(Code+UTF8_TO_TCHAR(Sign)),T);
            else if(Type.series==ot::data::TrainSeries::SeriesE233_1000)
                Attach(Batch(Code+(SouthUrawa?TEXT("Urawa"):TEXT("Omiya"))),T);
            else if(!ot::game::expansion::fixedBoard(P.branch))
                Attach(Batch(Code+BoardRole(P.branch)),T);
            // This body has a separate destination window and a blank class window.
            if(Type.series==ot::data::TrainSeries::Odakyu4000 &&
               RunRoute>=ot::game::expansion::Route::ShinjukuSea && RunRoute<=ot::game::expansion::Route::TamaShinjuku)
                ClassPanel(981.5f,42.f,331.4f,4.f,4.f,32.f,18.f);
            // Formation indicators differ even on the two E233 variants.
            const auto DeskId=Code+TEXT("Desk");
            const auto Face=FVector((Centre+Dir*(Pitch*.5f-float(ot::game::expansion::cabBack(P.branch))))*100.f,Dir*float(ot::game::expansion::cabSide(P.branch)*100.),float(ot::game::expansion::cabRise(P.branch)*100.));
            Attach(Batch(DeskId),FTransform(Yaw,Face));
            if(First){
                Series=P.series;
                using St=ot::data::TrainSeries;
                const bool SunriseCab=!PriorContentProbe && Type.series==St::Series285;
                // Keep both grips below the auxiliary dial faces from the raised eye.
                constexpr float SunriseGripScale=.66f;
                const FVector GripScale(SunriseCab?SunriseGripScale:1.f);
                Main->SetRelativeScale3D(GripScale);
                RightController->SetRelativeScale3D(GripScale);
                SpeedScaleKmh=ex::cabSpeedScale(Type.series,PriorContentProbe);
                DualAxis=SunriseCab || P.branch==ot::game::expansion::Uno223 || P.branch==ot::game::expansion::Uno227 ||
                    Type.series==St::Series221 || Type.series==St::Series223_2000 || Type.series==St::Series225_0;
                const bool Rotary=Series==0;
                Needle->SetRelativeLocation(Face+FVector(-105.6f,-79.6f,212.3f));
                Needle->SetRelativeScale3D(FVector(.957f));
                DemandPointer->SetRelativeLocation(Face+FVector(-105.6f,-56.1f,212.3f));
                DemandPointer->SetRelativeScale3D(FVector(.68f));
                Needle->SetVisibility(true);
                DemandPointer->SetVisibility(true);
                Main->SetRelativeLocation(Face+FVector(-124.8f,-114.9f,204.f));
                RightController->SetRelativeLocation(Face+FVector(-124.8f,-39.2f,204.f));
                PowerHandle->SetRelativeLocation(Face+FVector(-124.8f,-114.9f,208.7f));
                BrakeHandle->SetRelativeLocation(Face+FVector(-124.8f,-39.2f,208.7f));
                Main->SetVisibility(!Rotary);
                RightController->SetVisibility(DualAxis);
                PowerHandle->SetVisibility(Rotary);
                BrakeHandle->SetVisibility(Rotary);
            }
        }
        if(Sleeper && First)return;
        if(Sleeper || RegionalKind==ot::game::regional::Model::Diesel120){
            auto* Pair=Batch(Shell+TEXT("Fold"));
            for(int K=0;K<G.portals;++K)for(int Side:{-1,1}){
                const float Sense=Dir*(K?1.f:-1.f);
                const float Pivot=100.f*(Centre+Dir*G.doors[K])-Sense*50.f*G.leaf;
                for(int Part=0;Part<2;++Part){
                    const float Arm=Sense*25.f*G.leaf*(1+2*Part);
                    const FVector At(Pivot+Arm,Side*G.halfWidth*100.f,0);
                    Attach(Pair,FTransform(FRotator(0,Side>0?180.f:0.f,0),At),Arm,Side,true,G.leaf*25.f);
                    Attachments.Last().Hinge=Part?-1:1;
                }
            }
            return;
        }
        auto* Panel=Batch(Shell+TEXT("Leaf"));
        auto* Fore=(First || Last || Joint) && ot::game::expansion::endLeaf(Type.series)?Batch(Code+TEXT("LeafEnd")):Panel;
        const bool Lone=ot::game::singleLeaf(G);
        for(int K=0;K<G.portals;++K)for(int Side:{-1,1})for(int Half:{-1,1}){
            // One sliding leaf that runs into the wall towards the saloon.
            if(Lone && Half!=(K==0?1:-1))continue;
            const float X=Centre+Dir*ot::game::leafCenter(G,K,Half,0);
            const FVector At(X*100.f,Side*G.halfWidth*100.f,0);
            const FTransform DoorFrame(FRotator(0,Side>0?180.f:0.f,0),At,FVector(BranchStretch,1.f,1.f));
            Attach(K+1==G.portals?Fore:Panel,DoorFrame,Dir*Half*G.leaf*100.f,Side);
        }
        return;
    }
    if(P.hf01 || Native521){
        Attach(Batch(P.collector?TEXT("R521_T"):TEXT("R521_M")),T);
        const bool Alternate=ReviewRow>=0 && !ReviewBand.IsEmpty();
        const FString Livery=Native521?FString(TEXT("JR521")):Alternate?ReviewBand:FString(TEXT("HF"));
        Attach(Batch(Livery+TEXT("_Band")),T);
        Attach(Batch(First?TEXT("HF_Head"):TEXT("HF_Tail")),T);
        if(!Native521)Attach(Batch(Alternate?TEXT("HF_South"):Rapid521?TEXT("HF_Rapid"):TEXT("HF_Local")),T);
        const FVector Face((Centre+Dir*10.05f)*100,0,0);
        Attach(Batch(TEXT("Cab521")),FTransform(Yaw,Face));
        if(First){
            Series=2;
            Needle->SetRelativeLocation(Face+FVector(-104,-79.6f,209.4f));
            Needle->SetRelativeScale3D(FVector(.84f));
            Main->SetRelativeLocation(Face+FVector(-124.8f,-114.9f,204.f));
            Main->SetVisibility(true);
            Needle->SetVisibility(true);
        }
        const auto& Layout=P.geometry();
        for(int k=0;k<Layout.portals;++k)for(int Side:{-1,1})for(int Half:{-1,1}){
            const float X=Centre+Dir*ot::game::leafCenter(Layout,k,Half,0);
            const FTransform Leaf(FRotator(0,Side>0?180.f:0.f,0),FVector(X*100,Side*144.f,0));
            Attach(Batch(TEXT("R521_Door")),Leaf,Dir*Half*Layout.leaf*100,Side);
            Attach(Batch(Livery+TEXT("_Leaf")),Leaf,Dir*Half*Layout.leaf*100,Side);
        }
        return;
    }
    if(Commuter==0 && Exterior233) {
        // Same sculpted ends as the 1000 subclass, in the Saikyo colours.
        const FString Green(TEXT("RSO_B3S233_"));
        const int Kin=ot::game::expansion::stock(ot::data::TrainSeries::SeriesE233_1000);
        const auto& Datum=ot::game::BranchGeometry[Kin][First || Last?0:1];
        Attach(Batch(Green+(First?TEXT("End"):Last?TEXT("Rear"):P.collector?TEXT("Pan"):TEXT("Mid"))),T);
        if(First || Last)Attach(Batch(Green+(FarSO?(FCString::Strcmp(FarSO,TEXT("Fujisawa"))==0?FarSO:TEXT("Kawagoe")):WestSO?TEXT("Inland"):TEXT("City"))),T);
        if((First || Last) && ot::game::expansion::sotokyuJr(RunRoute))
            ClassPanel(971.7f,51.f,330.9f,12.f,3.f,41.5f,18.9f);
        auto* LeafSO=Batch(Green+TEXT("Leaf"));
        for(int K=0;K<Datum.portals;++K)for(int Side:{-1,1})for(int Half:{-1,1}){
            const float X=Centre+Dir*ot::game::leafCenter(Datum,K,Half,0);
            Attach(LeafSO,FTransform(FRotator(0,Side>0?180.f:0.f,0),FVector(X*100.f,Side*Datum.halfWidth*100.f,0)),
                Dir*Half*Datum.leaf*100.f,Side);
        }
        return;
    }
    const int TokyuIndex=Commuter-4;
    const bool IsTokyu=TokyuIndex>=0 && TokyuIndex<ot::game::sotetsu::ThroughTypes;
    if(Commuter==1 || Commuter==2 || IsTokyu){
        const FString Navy=IsTokyu?FString::Printf(TEXT("RSO_%s_"),UTF8_TO_TCHAR(ot::game::tokyu::Fleet[TokyuIndex].mesh)):
            FString(Commuter==1?TEXT("RSO_S12000_"):TEXT("RSO_S20000_"));
        const bool EndCar=First || Last;
        const TCHAR* Role=First?TEXT("End"):Last?TEXT("Rear"):P.collector?TEXT("Pan"):TEXT("Mid");
        Attach(Batch(Navy+Role),T);
        if(EndCar){
            const FString SignsSO=IsTokyu && TokyuIndex==3?FString(TEXT("RSO_T3000_")):Navy;
            Attach(Batch(SignsSO+(FarSO?FarSO:WestSO?TEXT("Inland"):TEXT("City"))),T);
            if(ot::game::expansion::sotokyu(RunRoute)){
                if(IsTokyu)ClassPanel(982.1f,44.f,323.1f,9.f,2.f,66.f,21.f);
                else if(Commuter==1)ClassPanel(974.f,41.f,332.5f,10.f,4.f,41.6f,23.f);
                else ClassPanel(944.f,40.f,332.6f,34.f,2.f,41.6f,26.8f);
            }else if(!IsTokyu)Attach(Batch(Navy+FString::FromInt(ClassSO)),T);
            const FVector Face((Centre+Dir*Pitch*.5f)*100.f,0,0);
            Attach(Batch(TEXT("CabE235")),FTransform(Yaw,Face));
            if(IsTokyu)Attach(Batch(TEXT("RSO_CabHood")),FTransform(Yaw,Face));
            if(First){
                Series=2;
                Needle->SetRelativeLocation(Face+FVector(-102.4f,-79.6f,209.4f));
                Needle->SetRelativeScale3D(FVector(.84f));
                Main->SetRelativeLocation(Face+FVector(-124.8f,-114.9f,204.f));
                Main->SetVisibility(true);
                Needle->SetVisibility(true);
            }
        }
        const FString DoorSO=IsTokyu && TokyuIndex==3?FString(TEXT("RSO_T3000_")):
            IsTokyu && TokyuIndex==4?FString(TEXT("RSO_T3020_")):Navy;
        auto* Leaf=Batch(DoorSO+TEXT("Leaf"));
        const float HalfWidth=IsTokyu?100.f*G.halfWidth:Commuter==1?147.5f:139.4f;
        for(int k=0;k<G.portals;++k)for(int Side:{-1,1})for(int Half:{-1,1}){
            const float X=Centre+Dir*ot::game::leafCenter(G,k,Half,0);
            const FTransform Placement(FRotator(0,Side>0?180.f:0.f,0),FVector(X*100,Side*HalfWidth,0));
            Attach(Leaf,Placement,Dir*Half*G.leaf*100,Side);
        }
        return;
    }
    const bool Steel=Guest && ot::game::expansion::Drivers[P.branch].series==ot::data::TrainSeries::Series211_3000;
    const bool Pocket=Guest && ot::game::tokaidoGreen(P.branch);
    const FString Pair=Pocket?FString::Printf(TEXT("R113_%sGreen"),UTF8_TO_TCHAR(ot::game::expansion::Drivers[P.branch].mesh)):FString();
    const FString GuestId=Pocket?Pair+(P.kind==CarKind::Green4?TEXT("4"):TEXT("5")):P.kind==CarKind::Green4?TEXT("R113_SDeck"):Steel?TEXT("R113_MFlat"):TEXT("R113_SFlat");
    // Ordinary cars of the Yokosuka stock use the sculpted bodies. The old
    // meshes remain for the Green cars, the live displays and the cabs.
    const bool Sculpted=!Guest && Commuter<0 && !P.green();
    const FString Sculpt=P.series==0?TEXT("RSO_B3Y113_"):P.series==1?TEXT("RSO_B3Y217_"):TEXT("RSO_B3Y235_");
    if(Sculpted)Attach(Batch(Sculpt+(P.kind==CarKind::Coach?(P.collector?TEXT("Pan"):TEXT("Mid")):
        First?TEXT("End"):Last?TEXT("Rear"):TEXT("Idle"))),T);
    else Attach(Batch(Guest?GuestId:Prefix+Names[int(P.kind)]),T);
    if (Commuter<0 && (P.kind==CarKind::Front || P.kind==CarKind::Coach))
        Attach(Batch(Prefix+(P.kind==CarKind::Front?(P.additional?TEXT("Aux_Signs"):TEXT("Signs")):TEXT("Side"))),T);
    if (P.kind==CarKind::Green4) Green4M=Centre;
    if (P.kind==CarKind::Green5) Green5M=Centre;
    if (P.kind==CarKind::Front) {
        if (!Sculpted && (First || Last)) Attach(Batch(Prefix+(First?TEXT("Head"):TEXT("Tail"))),T);
        FitCab();
    }
    if (P.collector && !Sculpted) Attach(Batch(Prefix+TEXT("Pan")),FTransform(Yaw,FVector((Centre-Dir*6.217f)*100.f,0,0)));
    if (P.reserve) Attach(Batch(TEXT("OppRoof_FoldSingle")),
        FTransform(FRotator(0,P.reverse?0.f:180.f,0),FVector((Centre+Dir*6.217f)*100.f,0,0)));
    const auto LeafId=Pocket?Pair+TEXT("Door"):Guest?GuestId+TEXT("Door"):Sculpted?Sculpt+TEXT("Leaf"):Prefix+(P.green()?(P.series==0 && P.kind==CarKind::Green5?TEXT("Door5"):TEXT("Door4")):TEXT("Door"));
    auto* Panel=Batch(LeafId);
    for (int k=0;k<G.portals;++k) {
        for (const int Side:{1,-1}) for (const int Sign:{-1,1}) {
            if (P.green() && Sign!=(k==0?-1:1)) continue;
            const float Local=ot::game::leafCenter(G,k,Sign,0);
            const FVector Q((Centre+Dir*Local)*100,Side*(G.halfWidth-(Sculpted?0.f:.013f))*100,0);
            FRotator R(0,(Side>0)!=Sculpted?0.f:180.f,0);
            // Beside the end windows there is no room for a pocket. These leaves
            // slide towards the decks, behind a side that leans inwards above.
            Attach(Panel,FTransform(R,Q),(Pocket?-1.f:1.f)*Dir*Sign*G.leaf*100,Side,
                ot::game::tauraHasPlatform(Centre+Dir*G.doors[k],G.leaf),Pocket?9.f:.5f);
        }
    }
}
#include "FleetClassPanels.inl"

void FOTFleet::ClearStock() {
    for(auto& mark:FrontMarks){
        mark.Anchor=-1;
        if(mark.Text)mark.Text->SetVisibility(false);
    }
    PanelCall=-1;PanelKind=-1;
    for(auto& Panel:ClassPanels){
        Panel.Anchor=-1;
        if(Panel.Plate)Panel.Plate->SetVisibility(false,true);
    }
    for(auto& Pair:Groups){
        if(LastDetailPreview && Pair.Value->GetInstanceCount())Pair.Value->SetForcedLodModel(0);
        Pair.Value->ClearInstances();
    }
    DualAxis=false;
    SpeedScaleKmh=140.f;
    Main->SetRelativeScale3D(FVector::OneVector);
    RightController->SetRelativeScale3D(FVector::OneVector);
    for (auto* Part:{Needle,Main,PowerHandle,BrakeHandle,DemandPointer,RightController}) Part->SetVisibility(false);
    Green4M=Green5M=DoorOpen=0.f;
    CutCar=-1;
    Attachments.Reset();
    CurvedLast=false;
}
void FOTFleet::MaskCab(bool Hidden) {
    // Only the following camera looks through the driven body.
    if(Root)Root->SetHiddenInGame(Hidden,true);
}
void FOTFleet::HideCoupling() {
    if(YardStock<0)return;
    MaskCab(false);
    ClearStock();
    YardStock=-1;
    LastGallery=-2;
}
void FOTFleet::PoseCoupling(AActor* Owner,int Model,const FVector& Face,const FRotator& Rotation,
                            float Power,float Brake,float Kmh,bool Shadows,bool DarkEnd,bool TokyoFirst) {
    using namespace ot::game;
    if(!Root)Init(Owner);
    if(YardStock!=Model || Cast!=Shadows || YardDark!=DarkEnd || YardTokyoFirst!=TokyoFirst){
        YardDark=DarkEnd;YardTokyoFirst=TokyoFirst;
        ClearStock();Cast=Shadows;YardStock=Model;
        for(auto& Pair:Groups)Pair.Value->SetCastShadow(Cast && !IsDisplay(Pair.Key));
        if(Model==UnoCoupling::Banker)for(int K=0;K<UnoCoupling::bankers;++K)
            Batch(K?TEXT("RSO_B3F63_Rear"):TEXT("RSO_B3F63_End"))->AddInstance(
                FTransform(FVector(-100.f*float(UnoCoupling::bankerPitch)*(K+.5f),0,0)));
        const auto& Spec=expansion::Drivers[Model==UnoCoupling::Banker?0:Model];
        // Use the same individual end, trailer, pantograph, cab and door
        // assemblies as the timetabled trains. Accumulate mixed cab lengths.
        float Distance=0.f;
        for(int I=0;Model!=UnoCoupling::Banker && I<Spec.cars;++I){
            ot::data::PhysicalCar Car{};
            Car.series=Spec.series;Car.unitNumber=Spec.cars-I;
            if(Spec.series==ot::data::TrainSeries::Series285 && TokyoFirst){
                // Approaching Izumo leads with 7. Keep the original unit
                // numbers so carLayout flips the cabs and door axes together.
                Car.unitNumber=I+1;
                Car.reversed=true;
            }
            const auto Layout=carLayout(Car);
            const float Pitch=Layout.geometry().pitch;
            AddCar(Layout,-Distance-.5f*Pitch,Pitch,I,I==0 && !DarkEnd,I+1==Spec.cars,TokyoFirst);
            Distance+=Pitch;
        }
    }
    Root->SetRelativeLocationAndRotation(Face+FVector(0,0,RailZ),Rotation);
    Needle->SetRelativeRotation(FRotator(0,0,FMath::RadiansToDegrees(ot::game::expansion::speedNeedleRadians(Kmh,SpeedScaleKmh))));
    PowerHandle->SetRelativeRotation(FRotator(0,Power*74.f-15.f,0));
    BrakeHandle->SetRelativeRotation(FRotator(0,18.f-Brake*83.f,0));
    Main->SetRelativeRotation(FRotator(35.f*Power,0,0));
    RightController->SetRelativeRotation(FRotator(45.f*Brake,180.f,0.f));
    DemandPointer->SetRelativeRotation(FRotator(0,0,FMath::RadiansToDegrees(2.33f*(Brake-Power))));
}
void FOTFleet::Assemble(const ot::sim::Simulation& Sim,int Gallery) {
    using namespace ot::game;
    ClearStock();
    if(Gallery>=0 && ReviewRow>=0 && !ReviewBody.IsEmpty()){
        Batch(ReviewBody)->AddInstance(FTransform::Identity);
        if(!ReviewBoard.IsEmpty())Batch(ReviewBoard)->AddInstance(FTransform::Identity);
        return;
    }
    Rapid521=Gallery>=0?PreviewSlot==hapi::Rapid:Sim.service().id=="svc_hp_1023m";
    const int SlotSO=Gallery>=0?PreviewSlot:
        (sotetsu::active(Sim.service().id)?int(Sim.service().seed)-24000+sotetsu::First:sotetsu::First);
    WestSO=sotetsu::direction(SlotSO)==1;
    ClassSO=sotetsu::kindOf(SlotSO);
    const auto* Sample=Gallery>=0?expansion::atSlot(PreviewSlot):nullptr;
    SouthUrawa=Gallery>=0?PreviewSlot==expansion::NegishiSlot+1:
        Sim.service().id=="svc_b3_ng_minamiurawa";
    const auto* Bound=Gallery>=0?Sample:expansion::working(Sim.service().id);
    ForOkayama=Bound && Bound->route==expansion::Route::UnoUp;
    Lakeside=Bound && Bound->route==expansion::Route::KoseiLine;ForNamba=Bound && Bound->route==expansion::Route::YamatojiLine;
    ForHiroshima=Bound && Bound->route==expansion::Route::SanyoOkayama;ForShimonoseki=Bound && Bound->route==expansion::Route::SanyoHiroshima;
    RunRoute=Bound?Bound->route:expansion::Route::None;
    RunNote=!Bound?"":Bound->route==expansion::Route::TsurumiSea?"sea":Bound->pattern;
    const bool AwaySO=Bound && expansion::sotokyu(Bound->route);
    FarSO=!AwaySO?nullptr:expansion::sotokyuJr(Bound->route)?TEXT("Kawagoe"):TEXT("Ogawa");
    if(Bound && expansion::toyoko(Bound->route)){FarSO=Bound->route==expansion::Route::ToyokoDown?TEXT("Motomachi"):TEXT("Shibuya");ClassSO=0;}
    if(Bound && expansion::meguro(Bound->route)){
        const bool Fast=*Bound->pattern!=0,South=Bound->route==expansion::Route::MeguroDown;
        FarSO=South?(Fast?TEXT("ExpressHiyoshi"):TEXT("Hiyoshi")):Fast?TEXT("ExpressMeguro"):TEXT("Meguro");ClassSO=0;
    }
    if(Bound && expansion::freight(Bound->route)){FarSO=TEXT("Fujisawa");ClassSO=3;}
    PreviewCentres.Reset();PreviewLengthM=0.f;
    if(Gallery>=0 && PreviewCars && !PreviewCars->empty()){
        // The formation of the timetable, on straight track, the leading car
        // where the single car of the title stands.
        const auto Train=renderConsist(*PreviewCars);
        const float First=Train.front().centre;
        Series=Commuter>=0?2:Series;
        for(size_t i=0;i<Train.size();++i){
            AddCar(Train[i].layout,Train[i].centre-First,Train[i].nose-Train[i].tail,int(i),i==0,i+1==Train.size());
            PreviewCentres.Add(First-Train[i].centre);
        }
        PreviewLengthM=Train.front().nose-Train.back().tail;
        return;
    }
    if(Sample && Sample->model>=0){
        const auto& Vehicle=expansion::Drivers[Sample->model];
        ot::data::PhysicalCar PreviewCar{};
        PreviewCar.series=Vehicle.series;
        PreviewCar.unitNumber=Vehicle.cars;
        PreviewCar.unitCars=Vehicle.cars;
        const bool Flip=expansion::reverse321View(RunRoute,Vehicle.series,Vehicle.cars,Vehicle.cars) ||
            expansion::reverseCoastalView(RunRoute,Vehicle.series,Vehicle.cars,Vehicle.cars);
        if(Flip){PreviewCar.unitNumber=1;PreviewCar.reversed=true;}
        const auto PreviewLayout=carLayout(PreviewCar);
        AddCar(PreviewLayout,0.f,PreviewLayout.geometry().pitch,0,true,false);
        return;
    }
    if(Gallery>=0 && (AwaySO || sotetsu::through(SlotSO)) && Commuter>=4 && Commuter<4+sotetsu::ThroughTypes){
        const auto& TypeSO=tokyu::Fleet[Commuter-4];
        ot::data::PhysicalCar PreviewCar{};
        PreviewCar.series=TypeSO.series;PreviewCar.unitNumber=TypeSO.cars;
        Series=2;
        AddCar(carLayout(PreviewCar),0.f,20.f,0,true,false);
        return;
    }
    if(Gallery>=0 && Commuter==3){
        AddCar({2,CarKind::Front,false,false,false,false,true},0.f,20.1f,0,true,false);
        AddCar({2,CarKind::Front,true,true,false,false,true},-20.1f,20.1f,1,false,true);
        return;
    }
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
    if(LeadShown==2){
        // The driver has moved to the leading engine. World places Root there.
        Attachments.Add(FAttachment{Batch(TEXT("RSO_B3F63_Desk")),
            Batch(TEXT("RSO_B3F63_Desk"))->AddInstance(FTransform::Identity),0,FTransform::Identity});
        Series=0;
        Needle->SetRelativeLocation(FVector(-105.6f,-79.6f,212.3f));
        Needle->SetRelativeScale3D(FVector(.957f));
        DemandPointer->SetRelativeLocation(FVector(-105.6f,-56.1f,212.3f));
        DemandPointer->SetRelativeScale3D(FVector(.68f));
        PowerHandle->SetRelativeLocation(FVector(-124.8f,-114.9f,208.7f));
        BrakeHandle->SetRelativeLocation(FVector(-124.8f,-39.2f,208.7f));
        for(auto* Part:{Needle,DemandPointer,PowerHandle,BrakeHandle})Part->SetVisibility(true);
        return;
    }
    const auto& Physical=Sim.resolvedFormation().cars;
    auto Cars=renderConsist(Physical);
    const bool ReverseCoastal=!PriorContentProbe && !Physical.empty() &&
        expansion::reverseCoastalView(RunRoute,Physical.front().series,Physical.front().unitNumber,int(Physical.size()));
    const bool Reverse321=!PriorContentProbe && !Physical.empty() &&
        expansion::reverse321View(RunRoute,Physical.front().series,Physical.front().unitNumber,int(Physical.size()));
    if(FujiCabChanged || ReverseCoastal || Reverse321){
        // Maintain physical car order in the world as head and tail trade roles.
        std::reverse(Cars.begin(),Cars.end());
        float NextNose=0.f;
        for(auto& Coach:Cars){
            Coach.layout.reverse=!Coach.layout.reverse;
            const float Length=Coach.nose-Coach.tail;
            Coach.nose=NextNose;
            Coach.centre=NextNose-.5f*Length;
            Coach.tail=NextNose-Length;
            NextNose=Coach.tail;
        }
    }
    if(LeadShown==1)for(int K=0;K<2;++K){
        auto* Engine=Batch(K?TEXT("RSO_B3F63_Rear"):TEXT("RSO_B3F63_End"));
        LeadUnits.Add({Engine,Engine->AddInstance(FTransform::Identity),
            float(ot::game::expansion::BankerPitch*(K+.5))});
    }
    // During forward driving the camera can yaw at most 46 degrees. Even at
    // the default horizontal FOV, trailing coaches are outside the frustum.
    // Do not submit an entire ISM containing the far cab and its instruments.
    for (size_t i=0;i<Cars.size() && (!LeadingOnly || i==0);++i) {
        const auto& Car=Cars[i];
        AddCar(Car.layout,Car.centre,Car.nose-Car.tail,int(i),i==0,i+1==Cars.size());
    }
    if(Bankers && !LeadingOnly && Cars.size()>0)for(int K=0;K<2;++K){
        const float Centre=float(Cars.back().tail)-9.22f-18.44f*K;
        const FTransform Local(FVector(Centre*100.f,0,0));
        auto* Engine=Batch(K?TEXT("RSO_B3F63_Rear"):TEXT("RSO_B3F63_End"));
        const int32 Index=Engine->AddInstance(Local);
        Attachments.Add(FAttachment{Engine,Index,int32(Cars.size())+K,Local,Centre,0.f,0,5.6f,true});
    }
}
void FOTFleet::PoseLead(const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose,double HeadM) {
    // Each engine follows its own piece of track, also while it runs away.
    const auto CabRotation=FRotator(float(Line.carPitch(HeadM-10.)),0,0).Quaternion().Inverse();
    for(const auto& Unit:LeadUnits){
        const double At=HeadM+Unit.Centre+Lead.ahead;
        const auto Frame=Line.car(At,0,5.6);
        const auto Relative=CabPose.relative(Frame.p);
        const auto Rotation=CabRotation*FRotator(float(Line.carPitch(At,5.6)),
            float(Frame.axis.unrotate(CabPose.axis).degrees()),0).Quaternion();
        const auto Centre=CabRotation.RotateVector(FVector(100.*Relative.x,100.*Relative.y,
            100.*(Line.carHeight(At,5.6)-Line.cabHeight(HeadM))));
        // Modelled for the rear of a down train: turn both about.
        Unit.Batch->UpdateInstanceTransform(Unit.Index,FTransform(Rotation*FRotator(0,180.f,0).Quaternion(),Centre),false,true,true);
    }
}
void FOTFleet::Conform(const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose,double HeadM,
                       int Side,float Fraction,int Cut,bool Rebuild) {
    const bool Curved=!LeadingOnly && Line.active() && (Line.Branch.at(HeadM) || Line.sotetsuRoute() || Commuter==3 || Line.coastal(HeadM-350.) || Line.Metro.active());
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
        if (A.Side==Side && A.Car!=Cut && (Cut<0 || A.WithinTaura)){
            if(A.Hinge){
                const float Angle=Smooth*85.f;
                const float Radians=FMath::DegreesToRadians(Angle);
                Local.AddToTranslation(FVector(A.Travel*(FMath::Cos(Radians)-1.f),-A.Inset*FMath::Sin(Radians)*A.Side,0));
                const float Bend=-Angle*A.Side*A.Hinge*(A.Travel>0.f?1.f:-1.f);
                Local.SetRotation(FRotator(0,Bend,0).Quaternion()*Local.GetRotation());
            }else Local.AddToTranslation(FVector(A.Travel*Smooth,-A.Inset*(A.Inset>1.f?FMath::Min(1.f,Smooth*7.f):Smooth)*A.Side,0));
        }
        A.Batch->UpdateInstanceTransform(A.Index,Local*Body,false,false,true);
        Affected.Add(A.Batch);
    }
    for (auto* B:Affected) B->MarkRenderStateDirty();
    if(Repose)for(auto& mark:FrontMarks){
        if(!mark.Text || !Attachments.IsValidIndex(mark.Anchor))continue;
        const auto& anchor=Attachments[mark.Anchor];
        FTransform cabFrame;
        if(anchor.Batch->GetInstanceTransform(anchor.Index,cabFrame,false))
            mark.Text->SetRelativeTransform(mark.Offset*cabFrame);
    }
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
bool FOTFleet::DoorsMayOpen(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line) {
    using ot::sim::RunPhase;
    const auto& S=Sim.currentSnapshot();
    const bool AtStop=S.phase==RunPhase::Stopped || S.phase==RunPhase::Joining || S.phase==RunPhase::Completed;
    const double Head=Line.location(S.pathM);
    const auto Site=Line.Gates.here(Head);
    if(ot::game::DoorCycle::closing(Sim))return false;
    return AtStop && (!Site.kind || Site.kind==ot::rail::GateSite::OpenIsland || Site.kind==ot::rail::GateSite::FencedTwin ||
        (ot::game::doors::callAt(Site,Sim.service()) && ot::game::doors::aligned(Site,Line.down,Head)));
}

float FOTFleet::DoorPosition(ot::sim::RunPhase Phase,bool Open,float Previous,float Dt) {
    using ot::sim::RunPhase;
    if(Phase==RunPhase::Completed)return 1.f;
    if(Phase==RunPhase::Paused)return Previous;
    // Two seconds each way, as long as the door sounds (stock_fx.py). A train
    // that is already moving shuts what is left at once.
    const float Shut=Phase==RunPhase::Running?1.3f:1.f/2.f;
    return FMath::Clamp(Previous+(Open?Dt/2.1f:-Dt*Shut),0.f,1.f);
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
    const int NextStock=Gallery>=0?PreviewStock:(Sim.service().id.rfind("svc_so_",0)==0 || Sim.service().id.rfind("svc_hp_",0)==0 ||
        (ot::game::expansion::working(Sim.service().id) && ot::game::expansion::guest(ot::game::expansion::working(Sim.service().id)->model)))?
        int(Sim.resolvedFormation().cars.front().series)-3:-1;
    const auto* BranchInfo=Gallery<0?ot::game::expansion::pathInfo(Sim.resolvedPath().id):nullptr;
    const bool NeedBank=BranchInfo && ot::game::expansion::banked(BranchInfo->route,S.pathM);
    const int NextLead=Gallery>=0 || !Lead.here?0:Lead.coupled && View==0?2:1;
    const bool Use233=NextStock==0 && (Gallery>=0 || View==1);
    const bool OtherEnd=Gallery<0 && Line.fuji.active && Line.fuji.outbound;
    if (LastDetailPreview!=DetailPreview || OtherEnd!=FujiCabChanged || (Gallery>=0 && (LastPreviewSlot!=PreviewSlot || LastPreviewTrain!=PreviewTrain || LastReviewRow!=ReviewRow)) || Use233!=Exterior233 || Commuter!=NextStock || Bankers!=NeedBank || LeadShown!=NextLead || LastSession!=Session || LastGeneration!=S.generation || LastGallery!=Gallery || S.tick<LastTick || Only!=LeadingOnly) {
        const float PriorOpen=LastSession==Session && LastGeneration==S.generation && LastGallery==Gallery?DoorOpen:0.f;
        Exterior233=Use233;
        if(Use233)Series=2;
        LastPreviewSlot=PreviewSlot;
        LastPreviewTrain=PreviewTrain;
        LastReviewRow=ReviewRow;
        Commuter=NextStock;
        Bankers=NeedBank;
        FujiCabChanged=OtherEnd;
        LeadShown=NextLead;
        LeadingOnly=Only;
        PreviewNoseCm=1000.f;PreviewRoofCm=0.f;
        Assemble(Sim,Gallery);
        LastDetailPreview=DetailPreview;
        if(DetailPreview)for(auto& Pair:Groups)
            if(Pair.Value->GetInstanceCount()){
                Pair.Value->SetForcedLodModel(1);
                if(const auto* Mesh=Pair.Value->GetStaticMesh())
                    PreviewRoofCm=FMath::Max(PreviewRoofCm,Mesh->GetBoundingBox().Max.Z);
            }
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
        const bool Open=DoorsMayOpen(Sim,Line);
        const int Cut=S.activeDoorCut?int(S.activeDoorCut->carIndex):-1;
        const int Side=Line.rightAtStop(S.pathM)?1:-1;
        // At a completed terminus no further simulation ticks arrive.
        const float Fraction=DoorPosition(S.phase,Open,DoorOpen,Dt);
        // Do not release blocked leaves until the allowed doors are shut.
        Conform(Line,CabPose,S.pathM,Side,Fraction,
                Cut<0 && !Open && Fraction>0.f?CutCar:Cut,Rebuild);
        if(LeadShown==1)PoseLead(Line,CabPose,S.pathM);
    }
    if(ClassPanels[0].Anchor>=0 || ClassPanels[1].Anchor>=0)UpdateClassPanels(Sim,Gallery>=0);
    const float Running=Gallery<0?FMath::Clamp(float(S.speedMps)*.055f,0.f,1.f):0.f;
    const float M=float(FMath::Fmod(S.pathM,1000.0));
    Roll=Running*(.077f*FMath::Sin(M*.4775221f)+.043f*FMath::Sin(M*.7100f));
    Bounce=Running*(.181f*FMath::Sin(M*.644f)+.077f*FMath::Cos(M*1.307f));
    Root->SetRelativeLocationAndRotation(Front+FVector(0,0,RailZ+Bounce),FRotator(float(Line.carPitch(S.pathM-10.)),float(CabPose.axis.degrees()),Roll));
    Needle->SetRelativeRotation(FRotator(0,0,FMath::RadiansToDegrees(
        ot::game::expansion::speedNeedleRadians(float(S.speedMps)*3.6f,SpeedScaleKmh))));
    PowerHandle->SetRelativeRotation(FRotator(0,Power*74.f-15.f,0));
    BrakeHandle->SetRelativeRotation(FRotator(0,18.f-Brake*83.f,0));
    Main->SetRelativeRotation(FRotator(35.f*Power-(DualAxis?0.f:Brake*45.f),0,0));
    if(DualAxis)RightController->SetRelativeRotation(FRotator(45.f*Brake,180.f,0.f));
    if(DemandPointer->IsVisible()){
        // While running, show the effort that has built up, not the handle.
        const float Demand=Gallery<0 && S.phase==RunPhase::Running?
            float(S.appliedBrake-S.appliedPower):FMath::Clamp(Brake-Power,-1.f,1.f);
        DemandPointer->SetRelativeRotation(FRotator(0,0,FMath::RadiansToDegrees(2.33f*Demand)));
    }
}
void FOTFleet::Close() {
    for(auto& mark:FrontMarks)mark=FFrontMark{};
    for(auto& Panel:ClassPanels)Panel=FClassPanel{};
    PanelCall=-1;PanelKind=-1;
    MetalMID=GlassMID=BranchGlassMID=BranchDeskMID=nullptr;BodySkins.Reset();LastWet=-1.f;
    LeadUnits.Empty();LeadShown=0;Lead={};
    Groups.Empty(); Attachments.Empty(); Scene=nullptr;Root=nullptr;
    Needle=Main=PowerHandle=BrakeHandle=DemandPointer=RightController=nullptr;
}
