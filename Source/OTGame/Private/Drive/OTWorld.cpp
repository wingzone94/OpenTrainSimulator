#include "OTWorld.h"
#include "SunrisePassage.h"
#include "DeparturePreview.h"
#include "DoorCycle.h"
#include "Crowd.h"
#include "Disruption.h"
#include "MacRenderPolicy.h"
#include "Hapi.h"
#include "SotetsuMeets.h"
#include "EbinaLocal.h"
#include "RouteSignals.h"
#include "PassingServices.h"
#include "KanagawaTraffic.h"
#include "RiverSpan.h"
#include "SobuRivers.h"
#include "Peaks.h"
#include "LakeSide.h"
#include "Sobu.h"
#include "ConsistDatums.h"
#include "StationNames.h"
#include "PlatformSigns.h"
#include "BranchLand.h"
#include "WaysideJoin.h"
#include "VisualReviewPolicy.h"
#include "SummerSky.h"
#include "FictionalBackdropPolicy.h"
#include "CrossingLevel.h"
#include "RegionalLots.h"
#include "BranchMeets.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <array>
#include <cmath>

namespace {
// The Entry startup map has a brush at (0,0,0). The whole ring, the camera
// and the train share this translation, independent of rolling x origin.
const FVector TrackDatum(0.f,100000.f,0.f);

bool IsTileTube(const FString& Asset) {
    return Asset.Contains(TEXT("tunnel")) && !Asset.EndsWith(TEXT("_station")) &&
        (!Asset.Contains(TEXT("urban_tunnel")) || Asset.Contains(TEXT("_tunnel_tunnel"))) &&
        (!Asset.Contains(TEXT("airport_")) || Asset.Contains(TEXT("_tunnel_tunnel")));
}
void SetCVarInt(const TCHAR* Name, int32 Value) {
    if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name)) {
        Var->Set(Value, ECVF_SetByGameSetting);
    }
}

void SetCVarFloat(const TCHAR* Name, float Value) {
    if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name)) {
        Var->Set(Value, ECVF_SetByGameSetting);
    }
}

UStaticMesh* LoadMeshOrCube(const TCHAR* Path, UStaticMesh* Fallback) {
    UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, Path);
    return M ? M : Fallback;
}

} // namespace

void FOTWorld::UpdatePeak(const FVector& FrontCm,double HeadM,bool Hidden) {
    // 1400 m away the haze still tints the slopes as it does the far hills,
    // and every scenery cell stands in front of them.
    constexpr double Drawn=1400.;
    // The ridge blocks the summit in the Sakawa valley. Keep the geographic
    // bearing and apparent height from PeakTable outside the cuttings.
    const bool GtValley=Line.Branch.kind()==ot::rail::BranchRoute::Gotemba &&
        (Line.regionalCovered(HeadM) || (HeadM>12450. && HeadM<29000.));
    const auto Peak=Hidden || GtValley || !ot::weather::get(ActiveWeather).open?ot::rail::PeakView{}:ot::rail::peakView(Line.Branch,HeadM);
    for(auto* Part:PeakParts)if(Part){
        if(!Peak){Part->SetVisibility(false);continue;}
        const double K=Drawn/Peak.metres,A=FMath::DegreesToRadians(Peak.turn);
        // One mesh unit is 100 m of Fuji. Asama is broader for its height.
        const float Wide=float(100.*K)*(Peak.peak==1?1.1f:1.f),High=float(100.*K)*(Peak.peak==1?.68f:1.f);
        Part->SetRelativeLocationAndRotation(FrontCm+FVector(FMath::Cos(A)*Drawn*100.,FMath::Sin(A)*Drawn*100.,-(Peak.ground+3.)*K*100.),
            FRotator(0.f,Peak.peak==1?77.f:0.f,0.f));
        Part->SetRelativeScale3D(FVector(Wide,Wide,High));
        Part->SetVisibility(true);
    }
}
UMaterialInstanceDynamic* FOTWorld::CreatePbrMat(UObject* Outer, const TCHAR* Family, FLinearColor Tint,
                                                 float UVU, float UVV, float RoughScale, float MetalScale,
                                                 FLinearColor Emissive, float EmissiveStr) {
    if (!PbrMaster) return nullptr;
    auto* MID = UMaterialInstanceDynamic::Create(PbrMaster, Outer);
    if (!MID) return nullptr;

    const FString BCPath = FString::Printf(TEXT("/Game/OT/Textures/T_OT_%s_BC.T_OT_%s_BC"), Family, Family);
    const FString NPath = FString::Printf(TEXT("/Game/OT/Textures/T_OT_%s_N.T_OT_%s_N"), Family, Family);
    const FString ORMPath = FString::Printf(TEXT("/Game/OT/Textures/T_OT_%s_ORM.T_OT_%s_ORM"), Family, Family);

    if (auto* BC = LoadObject<UTexture2D>(nullptr, *BCPath)) MID->SetTextureParameterValue(TEXT("BaseColorTex"), BC);
    if (auto* N = LoadObject<UTexture2D>(nullptr, *NPath)) MID->SetTextureParameterValue(TEXT("NormalTex"), N);
    if (auto* ORM = LoadObject<UTexture2D>(nullptr, *ORMPath)) MID->SetTextureParameterValue(TEXT("ORMTex"), ORM);

    MID->SetVectorParameterValue(TEXT("Tint"), Tint);
    MID->SetScalarParameterValue(TEXT("UVScaleU"), UVU);
    MID->SetScalarParameterValue(TEXT("UVScaleV"), UVV);
    MID->SetScalarParameterValue(TEXT("RoughnessScale"), RoughScale);
    MID->SetScalarParameterValue(TEXT("MetallicScale"), MetalScale);
    MID->SetScalarParameterValue(TEXT("Wetness"), 0.0f);
    MID->SetVectorParameterValue(TEXT("EmissiveColor"), Emissive);
    MID->SetScalarParameterValue(TEXT("EmissiveStrength"), EmissiveStr);
    return MID;
}

void FOTWorld::AddReferencedObjects(FReferenceCollector& Collector) {
    Collector.AddReferencedObject(PbrMaster);
    for (auto*& Material : Materials) Collector.AddReferencedObject(Material);
    for (auto*& Mesh : Meshes) Collector.AddReferencedObject(Mesh);
    Collector.AddReferencedObject(SkyMaterial);
    for (auto*& Image : SkyTextures) Collector.AddReferencedObject(Image);
    Collector.AddReferencedObject(Landscape);
    Collector.AddReferencedObject(PermanentWay);
    Collector.AddReferencedObject(River);
    for (auto& Slot : TilePool) {
        Collector.AddReferencedObject(Slot.StationPanel);
        Collector.AddReferencedObject(Slot.LocalPanel);
    }
}

int32 FOTWorld::BeginMenuGCProbe(TArray<TWeakObjectPtr<UObject>>& Controls) const {
    Controls.Reset();
    if (!Scene || !PbrMaster) return 0;
    // Only the test runner calls this. Index zero has the same outer and
    // parent but no owner. Its invalidation proves that GC really ran.
    Controls.Emplace(UMaterialInstanceDynamic::Create(PbrMaster, Scene));
    for (auto* Material : Materials) Controls.Emplace(Material);
    for (auto* Material : {SkyMaterial, Landscape, PermanentWay, River}) Controls.Emplace(Material);
    for (auto* Image : SkyTextures) Controls.Emplace(Image);
    for (const auto& Slot : TilePool) {
        Controls.Emplace(Slot.StationPanel);
        Controls.Emplace(Slot.LocalPanel);
    }
    for (const auto& Ref : Controls) if (!Ref.IsValid()) return 0;
    return Controls.Num()-1;
}

void FOTWorld::Init(UWorld* World,bool SoundOnly) {
    Scene = World->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Scene);
    Scene->SetRootComponent(Root);
    Root->RegisterComponent();
    Scene->SetActorLocation(TrackDatum);
    if(SoundOnly) {
        // No camera, lights, sky capture, train meshes, HISM or landscape.
        Audio.Init(Scene);
        return;
    }

#if PLATFORM_MAC && !WITH_EDITOR
    if(UsesBakedShadows() && !GUsingNullRHI) {
        // Keep boot/streaming bursts bounded before loading the material
        // bank. Do not change the player's screen scale, LOD or FPS target.
        SetCVarInt(TEXT("r.OneFrameThreadLag"),0);
        SetCVarInt(TEXT("rhi.Metal.CommandBufferCommitThreshold"),ot::mac::CommitOps);
        SetCVarInt(TEXT("rhi.Metal.MaxOutstandingAsyncTexUploads"),ot::mac::UploadBytes);
    }
#endif
    SunLight = NewObject<UDirectionalLightComponent>(Scene);
    SunLight->SetWorldRotation(FRotator(-44.f, 28.f, 0.f));
    SunLight->SetMobility(EComponentMobility::Movable);
    SunLight->LightSourceAngle=.82f;
    SunLight->ShadowSharpen=.18f;
    SunLight->SetShadowBias(.34f);
    SunLight->SetCastShadows(false);
    SunLight->SetIntensity(3.8f);
    SunLight->RegisterComponent();

    FillLight = NewObject<UDirectionalLightComponent>(Scene);
    FillLight->SetWorldRotation(FRotator(-39.f, -52.f, 0.f));
    FillLight->SetCastShadows(false);
    FillLight->SetIntensity(1.4f);
    FillLight->RegisterComponent();

    SkyLight = NewObject<USkyLightComponent>(Scene);
    SkyLight->SetupAttachment(Root);
    SkyLight->SourceType = SLS_CapturedScene;
    SkyLight->bLowerHemisphereIsBlack = false;
    SkyLight->LowerHemisphereColor = FLinearColor(0.14f, 0.16f, 0.18f);
    SkyLight->SetIntensity(1.15f);
    SkyLight->SetLightColor(FLinearColor(0.76f, 0.86f, 1.0f));
    SkyLight->RegisterComponent();

    FogComp = NewObject<UExponentialHeightFogComponent>(Scene);
    FogComp->SetFogDensity(0.010f);
    FogComp->SetFogInscatteringColor(FLinearColor(0.46f, 0.67f, 0.88f));
    FogComp->SetMobility(EComponentMobility::Movable);
    FogComp->RegisterComponent();

    // Load original PBR Master Material & 12 bespoke procedural StaticMeshes
    PbrMaster = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/OT/Materials/M_OT_PBR_Master.M_OT_PBR_Master"));
    if (!PbrMaster) {
        PbrMaster = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    }

    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    Meshes[MeshCube] = Cube;
    Meshes[MeshBallast] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_BallastBed.SM_OT_BallastBed"), Cube);
    Meshes[MeshRail] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_RailProfile.SM_OT_RailProfile"), Cube);
    Meshes[MeshSleeper] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_Sleeper.SM_OT_Sleeper"), Cube);
    Meshes[MeshTunnelArch] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_TunnelArch.SM_OT_TunnelArch"), Cube);
    Meshes[MeshCanopy] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_StationCanopy.SM_OT_StationCanopy"), Cube);
    Meshes[MeshHouse] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_HousePitched.SM_OT_HousePitched"), Cube);
    Meshes[MeshHill] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_HillRidge.SM_OT_HillRidge"), Cube);
    Meshes[MeshTree] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_TreeCrown.SM_OT_TreeCrown"), Cube);
    Meshes[MeshBogie] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_Bogie.SM_OT_Bogie"), Cube);
    Meshes[MeshNoseE217] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_CarNose_E217.SM_OT_CarNose_E217"), Cube);
    Meshes[MeshCabConsole] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_CabConsole.SM_OT_CabConsole"), Cube);
    Meshes[MeshCalib1m] = LoadMeshOrCube(TEXT("/Game/OT/Meshes/SM_OT_Calibration1m.SM_OT_Calibration1m"), Cube);

    // Create PBR Material Instances sharing 1 single compiled PBR parent shader
    Materials[MatGround]       = CreatePbrMat(Scene, TEXT("TerrainGrass"),   FLinearColor(.53f, .34f, .29f), 89.f, 114.f, 1.0f, 0.0f);
    // Branch lines lay their ground in 25 m strips. The coarse repeat of the
    // 500 m plains blurred into one flat dark green there.
    Materials[MatLand]         = CreatePbrMat(Scene, TEXT("TerrainGrass"),   FLinearColor(.89f, .58f, .48f), 5.f, 16.f, 1.0f, 0.0f);
    // Yards, lanes and car parks between town buildings.
    Materials[MatPave]         = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor(0.40f, 0.395f, 0.385f), 5.f, 9.f, 1.0f, 0.0f);
    // Loose stone from parapet to parapet on ballasted viaducts.
    Materials[MatGravel]       = CreatePbrMat(Scene, TEXT("Ballast"),        FLinearColor(0.62f, 0.54f, 0.46f), 12.f, 5.f, 1.0f, 0.0f);
    Materials[MatBrick]        = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor(1.25f, .50f, .33f), 3.f, 2.f, 1.0f, 0.0f);
    Materials[MatTimber]       = CreatePbrMat(Scene, TEXT("WoodSleeper"),    FLinearColor(0.50f, 0.40f, 0.32f), 6.f, 1.0f, 1.0f, 0.0f);
    Materials[MatRender]       = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor(1.18f, 1.13f, 1.02f), 4.f, 1.0f, 1.0f, 0.0f);
    Materials[MatRedRoof]      = CreatePbrMat(Scene, TEXT("RoofCorrugated"), FLinearColor(0.72f, 0.20f, 0.14f), 6.f, 2.0f, 1.0f, 0.0f);
    Materials[MatSheet]        = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor(0.10f, 0.32f, 0.78f), 6.f, 1.0f, 1.0f, 0.0f);
    Materials[MatPaleGreen]    = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(0.30f, 0.56f, 0.42f), 2.f, 1.0f, 1.0f, 0.0f);
    Materials[MatPaleBlue]     = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(0.34f, 0.60f, 0.76f), 2.f, 1.0f, 1.0f, 0.0f);
    Materials[MatInox]=CreatePbrMat(Scene,TEXT("StainlessBody"),FLinearColor(.82f,.84f,.85f),2.f,1.f,.71f,.44f);
    Materials[MatTrim]=CreatePbrMat(Scene,TEXT("StainlessBody"),FLinearColor(.28f,.34f,.38f),2.f,1.f,.76f,.45f);
    Materials[MatTobu]=CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor(.82f,.032f,.023f),1.f,1.f,.78f,.06f);
    Materials[MatRubber]=CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor(.022f,.027f,.039f),1.f,1.f,.95f,0.f);
    Materials[MatLED]=CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor::White,1.f,1.f,.5f,0.f,FLinearColor(1.f,.96f,.8f),3.f);
    Materials[MatPane]         = CreatePbrMat(Scene, TEXT("StainlessBody"),  FLinearColor(0.10f, 0.15f, 0.20f), 4.f, 1.0f, 0.4f, 0.35f);
    Materials[MatBallast]      = CreatePbrMat(Scene, TEXT("Ballast"),        FLinearColor(0.95f, 0.93f, 0.90f), 1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatRail]         = CreatePbrMat(Scene, TEXT("SteelRail"),      FLinearColor::White,                1.0f, 1.0f, 1.0f, 1.0f);
    Materials[MatSleeper]      = CreatePbrMat(Scene, TEXT("WoodSleeper"),    FLinearColor::White,                1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatConcrete]     = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor::White,                1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatTactile]      = CreatePbrMat(Scene, TEXT("TactileYellow"),  FLinearColor::White,                160.f, 2.f, 1.0f, 0.0f);
    Materials[MatRoof]         = CreatePbrMat(Scene, TEXT("RoofCorrugated"), FLinearColor(0.92f, 0.94f, 0.98f), 1.0f, 1.0f, 1.0f, 1.0f);
    Materials[MatBuilding]     = CreatePbrMat(Scene, TEXT("BuildingFacade"), FLinearColor::White,                2.0f, 3.0f, 1.0f, 1.0f);
    Materials[MatTunnel]       = CreatePbrMat(Scene, TEXT("TunnelLining"),   FLinearColor::White,                1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatHouseWall]    = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor(0.96f, 0.93f, 0.87f), 1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatHill]         = CreatePbrMat(Scene, TEXT("TerrainGrass"),   FLinearColor(0.68f, 0.82f, 0.62f), 1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatFoliage]      = CreatePbrMat(Scene, TEXT("TerrainGrass"),   FLinearColor(0.45f, 0.78f, 0.42f), 1.0f, 1.0f, 1.0f, 0.0f);
    Materials[MatSteelDark]    = CreatePbrMat(Scene, TEXT("StainlessBody"),  FLinearColor(0.24f, 0.27f, 0.30f), 1.0f, 1.0f, 1.3f, 0.75f);
    Materials[MatCream113]     = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor::FromSRGBColor({230, 212, 172}), 2.f, 1.f, 1.0f, 1.0f);
    Materials[MatNavy113]      = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor::FromSRGBColor({26, 50, 96}),    2.f, 1.f, 1.0f, 1.0f);
    Materials[MatStainless]    = CreatePbrMat(Scene, TEXT("StainlessBody"),  FLinearColor::FromSRGBColor({212, 218, 226}), 2.f, 1.f, 0.90f, 0.62f);
    Materials[MatBlueBand]     = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor::FromSRGBColor({22, 114, 184}),  2.f, 1.f, 0.92f, 1.0f);
    Materials[MatWhiteBand]    = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor::FromSRGBColor({244, 244, 240}), 2.f, 1.f, 0.95f, 1.0f);
    // Drops pass the light of the sky on. A lit box would be black against it.
    Materials[MatFalling] = CreatePbrMat(Scene, TEXT("PaintedBody"), FLinearColor(.02f,.022f,.025f), 1.f, 1.f, 1.f, 0.f, FLinearColor(.4f,.45f,.5f), 1.f);
    Materials[MatGlass]        = CreatePbrMat(Scene, TEXT("StainlessBody"),  FLinearColor(0.08f, 0.14f, 0.20f), 1.0f, 1.0f, 0.35f, 0.35f);
    Materials[MatSeat]         = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor::FromSRGBColor({44, 96, 128}),   2.f, 2.f, 1.15f, 0.0f);
    Materials[MatCabPanel]     = CreatePbrMat(Scene, TEXT("CabPanel"),       FLinearColor::White, 1.0f, 1.0f, 1.0f, 0.3f, FLinearColor(0.95f, 0.98f, 1.0f), 0.18f);
    Materials[MatEmissiveWarm] = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(1.0f, 0.92f, 0.72f), 1.f, 1.f, 0.5f, 0.0f, FLinearColor(1.0f, 0.88f, 0.62f), 2.8f);
    Materials[MatEmissiveGreen]= CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(0.18f, 0.88f, 0.38f), 1.f, 1.f, 0.4f, 0.0f, FLinearColor(0.16f, 0.95f, 0.40f), 2.4f);
    Materials[MatEmissiveRed]  = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(0.88f, 0.20f, 0.16f), 1.f, 1.f, 0.4f, 0.0f, FLinearColor(0.95f, 0.20f, 0.15f), 2.2f);
    Materials[MatSignalAmber] = CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor(1.f,.56f,.02f),1.f,1.f,.4f,0.f,FLinearColor(1.f,.53f,.01f),2.8f);
    Materials[MatSkyDome]      = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor::Black,              1.f, 1.f, 1.0f, 0.0f, FLinearColor(0.46f, 0.67f, 0.88f), 1.0f);

    if (auto* Sky=FOTFleet::Load(TEXT("Sky"))) {
        SkyDomeComp=NewObject<UStaticMeshComponent>(Scene);
        SkyDomeComp->SetupAttachment(Root);
        SkyDomeComp->SetStaticMesh(Sky);
        SkyDomeComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SkyDomeComp->SetCastShadow(false);
        SkyDomeComp->SetRelativeScale3D(FVector(31.f));
        SkyMaterial=SkyDomeComp->CreateDynamicMaterialInstance(0);
        SkyTextures[ClearSky]=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_SkyClear.T_OT_SkyClear"));
        SkyTextures[OvercastSky]=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_SkyOvercast.T_OT_SkyOvercast"));
        SkyTextures[SunsetSky]=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_SkySunset.T_OT_SkySunset"));
        if(!FParse::Param(FCommandLine::Get(),TEXT("OTClassicSky")) && !GUsingNullRHI){
            constexpr int32 SkyW=1536,SkyH=768;
            if(auto* Summer=UTexture2D::CreateTransient(SkyW,SkyH,PF_B8G8R8A8)){
                Summer->NeverStream=true;Summer->SRGB=true;Summer->Filter=TF_Bilinear;
                Summer->AddressX=TA_Wrap;Summer->AddressY=TA_Clamp;
                auto& SkyBulk=Summer->PlatformData->Mips[0].BulkData;
                auto* SkyPixels=reinterpret_cast<FColor*>(SkyBulk.Lock(LOCK_READ_WRITE));
                for(int32 Row=0;Row<SkyH;++Row)for(int32 Col=0;Col<SkyW;++Col){
                    const auto SkyRGB=ot::summer::pixel((Col+.5f)/SkyW,(Row+.5f)/SkyH);
                    SkyPixels[Row*SkyW+Col]=FColor(SkyRGB.r,SkyRGB.g,SkyRGB.b,255);
                }
                SkyBulk.Unlock();Summer->UpdateResource();SkyTextures[ClearSky]=Summer;
            }
        }
        SkyDomeComp->RegisterComponent();
    }
    for(int i=0;i<2;++i)if(auto* Shape=FOTFleet::Load(i?TEXT("LandPeakCap"):TEXT("LandPeakFoot"))){
        auto* Part=PeakParts[i]=NewObject<UStaticMeshComponent>(Scene);
        Part->SetupAttachment(Root);
        Part->SetStaticMesh(Shape);
        Part->SetMaterial(0,i?CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor(.90f,.94f,1.f),1.f,1.f,1.f,0.f,FLinearColor(.62f,.74f,.92f),.10f):
            CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor(.115f,.165f,.235f),1.f,1.f,1.f,0.f,FLinearColor(.22f,.34f,.52f),.13f));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetVisibility(false);
        Part->RegisterComponent();
    }else ++Fleet.Missing;

    auto MakeISM = [&](EMeshSlot MIdx, EMatSlot MatIdx) {
        auto* Comp = NewObject<UInstancedStaticMeshComponent>(Scene);
        Comp->SetupAttachment(Root);
        Comp->SetStaticMesh(Meshes[MIdx]);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->SetCastShadow(false);
        if (Materials[MatIdx]) Comp->SetMaterial(0, Materials[MatIdx]);
        Comp->RegisterComponent();
        return Comp;
    };

    // Load the shared library once. The only per-cell data are transforms.
    const TCHAR* LandscapeNames[]={
        TEXT("Track"),TEXT("Gantry"),TEXT("Line"),TEXT("Signal"),TEXT("Target"),
        TEXT("Fence"),TEXT("Margin"),TEXT("Pole"),TEXT("HomeA"),TEXT("HomeB"),TEXT("HomeC"),
        TEXT("Apart"),TEXT("Office"),TEXT("Shed"),TEXT("Oak"),TEXT("Elm"),TEXT("Shrub"),TEXT("Hill"),
        TEXT("Platform"),TEXT("Shelter"),TEXT("Bench"),TEXT("Board"),TEXT("Bridge"),TEXT("Bore"),TEXT("Portal"),
        TEXT("WayTrack"),TEXT("WayWire"),TEXT("WayMast"),TEXT("WayBrick"),TEXT("WayStone"),TEXT("WayShaft"),
        TEXT("WayStop"),TEXT("WayBank"),TEXT("WayGrass"),TEXT("WayRoad"),TEXT("WayFlyover"),
        TEXT("WayDeck"),TEXT("WayGate"),TEXT("WayMotor"),
        TEXT("WayCrest"),TEXT("WayWing"),TEXT("WayVerge"),TEXT("WayLawn"),TEXT("WayBed"),
        TEXT("TokyoDeck"),TEXT("TokyoPier"),
        TEXT("SubTube"),TEXT("SubSlab"),TEXT("SubHall"),TEXT("SubTokyo"),TEXT("SubIsland"),TEXT("SubStair"),
        TEXT("SubCut"),TEXT("SubGate"),TEXT("SubEnd"),TEXT("SubBracket"),TEXT("SubStanding"),TEXT("SubCeiling"),TEXT("StationName"),TEXT("StationName"),
        TEXT("TamaTruss"),TEXT("TamaBed"),TEXT("TamaGirder"),TEXT("TamaPier"),TEXT("TamaWater"),
        TEXT("TamaShore"),TEXT("TamaTower"),TEXT("TamaBlock"),TEXT("TamaRow"),
        TEXT("TownFlat3"),TEXT("TownFlat5"),TEXT("TownFlat5B"),TEXT("TownFlat8"),TEXT("TownFlat8B"),TEXT("TownFlat11"),TEXT("TownFlat15"),TEXT("TownFlat28"),TEXT("TownOffice3"),TEXT("TownOffice6"),TEXT("TownOffice10"),TEXT("TownOffice22"),TEXT("TownSchool"),TEXT("TownWorks"),TEXT("TownHomeW"),TEXT("TownHomeC"),TEXT("TownHomeF"),TEXT("TownWall"),TEXT("TownBlueGantry"),TEXT("TownGirder"),TEXT("TownHighway"),
        TEXT("LeafOak"),TEXT("LeafElm"),TEXT("LeafBush"),TEXT("LeafGrass"),
        TEXT("LeafSedge"),TEXT("LeafBank"),TEXT("LeafVine"),
        TEXT("RSO_B3F63_End"),TEXT("RSO_B3F63_Rear"),nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,
        TEXT("OTVineTrellisGreen"),TEXT("OTRuralHouseSimple"),TEXT("OTGreeneryCluster")};
    static_assert(UE_ARRAY_COUNT(LandscapeNames)==kNumTileChannels-TC_Track,"landscape channel count");
    // Diagnostic only. A pre-RC3 content set cannot prove the new meshes are present.
    const bool PriorContentProbe=FParse::Param(FCommandLine::Get(),TEXT("OTPriorContentProbe"));
    if(PriorContentProbe)UE_LOG(LogTemp,Warning,TEXT("Old content diagnostic: new scenery meshes excluded"));
    UStaticMesh* Assets[kNumTileChannels]={Cube,Meshes[MeshCalib1m],Cube,Cube,Cube};
    for (int c=TC_Track;c<kNumTileChannels;++c) {
        const TCHAR* Name=LandscapeNames[c-TC_Track];
        if(PriorContentProbe && c>=TC_VineRow){
            Assets[c]=Assets[c==TC_Grove?TC_LeafOak:c==TC_VillageHouse?TC_TownHomeW:TC_LeafBush];
            continue;
        }
        if(!Name){Assets[c]=Cube;continue;}
        Assets[c]=FOTFleet::Load(c==TC_ParkEnd || c==TC_ParkRear || c>=TC_VineRow?FString(Name):FString(TEXT("Land"))+Name);
        if (!Assets[c]) {++Fleet.Missing;UE_LOG(LogTemp,Error,TEXT("Missing scenery %s"),LandscapeNames[c-TC_Track]);}
    }
    auto* LocalSheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/OT/Textures/T_OT_EastPanels.T_OT_EastPanels"));
    if(!LocalSheet)++Fleet.Missing;
    if (Assets[TC_TamaWater]) River=UMaterialInstanceDynamic::Create(Assets[TC_TamaWater]->GetMaterial(0),Scene);
    if (!River)++Fleet.Missing;
    if (Assets[TC_Track]) Landscape=UMaterialInstanceDynamic::Create(Assets[TC_Track]->GetMaterial(0),Scene);
    if (auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_TrackBed.M_OT_TrackBed")))
        PermanentWay=UMaterialInstanceDynamic::Create(Surface,Scene);
    else ++Fleet.Missing;
    for (auto& Slot:TilePool) {
        Slot.Root=NewObject<USceneComponent>(Scene);
        Slot.Root->SetupAttachment(Root);
        Slot.Root->RegisterComponent();
        const int LensMaterials[]={MatSteelDark,MatSignalAmber,MatEmissiveRed};
        for(int j=0;j<3;++j) {
            auto* Lens=NewObject<UInstancedStaticMeshComponent>(Scene);
            Lens->SetupAttachment(Slot.Root);
            Lens->SetStaticMesh(Cube);
            Lens->SetMaterial(0,Materials[LensMaterials[j]]);
            Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Lens->SetCanEverAffectNavigation(false);
            Lens->SetCastShadow(false);
            Lens->RegisterComponent();
            Slot.Lamps[j]=Lens;
        }
        Slot.Channels.Reserve(kNumTileChannels);
        for (int c=0;c<kNumTileChannels;++c) {
            UInstancedStaticMeshComponent* Comp=nullptr;
            if (c>=TC_Track && c!=TC_Bore && c!=TC_Bridge && c!=TC_Portal && c!=TC_Target && c!=TC_Signal) {
                auto* H=NewObject<UHierarchicalInstancedStaticMeshComponent>(Scene);
                H->bAutoRebuildTreeOnInstanceChanges=false;
                Comp=H;
            } else Comp=NewObject<UInstancedStaticMeshComponent>(Scene);
            Comp->SetupAttachment(Slot.Root);
            Comp->SetStaticMesh(Assets[c]);
            Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Comp->SetCanEverAffectNavigation(false);
            Comp->SetCastShadow(false);
            if (c==TC_Ground) Comp->SetMaterial(0,Materials[MatGround]);
            else if (c==TC_Calib1m) Comp->SetMaterial(0,Materials[MatTactile]);
            else if (c==TC_Viaduct) Comp->SetMaterial(0,Materials[MatConcrete]);
            else if (c==TC_Pave) Comp->SetMaterial(0,Materials[MatPave]);
            else if (c==TC_Gravel) Comp->SetMaterial(0,Materials[MatGravel]);
            else if (PermanentWay && (c==TC_Track || c==TC_WayTrack || c==TC_WayBed || c==TC_WayDeck))
                Comp->SetMaterial(0,PermanentWay);
            else if(c==TC_TamaWater && River) Comp->SetMaterial(0,River);
            else if(c==TC_LocalName) {
                Slot.LocalPanel=Comp->CreateDynamicMaterialInstance(0);
                if(!Slot.LocalPanel)++Fleet.Missing;
                else if(LocalSheet)Slot.LocalPanel->SetTextureParameterValue(TEXT("Sky"),LocalSheet);
            }
            else if(c==TC_StationName) {
                Slot.StationPanel=Comp->CreateDynamicMaterialInstance(0);
                if(!Slot.StationPanel)++Fleet.Missing;
            }
            else if(c>=TC_Timber && c<=TC_LED)Comp->SetMaterial(0,Materials[MatTimber+c-TC_Timber]);
            else if (Landscape && c<TC_LeafOak) Comp->SetMaterial(0,Landscape);
            Comp->RegisterComponent();
            Slot.Channels.Add(Comp);
        }
    }

    Fleet.PriorContentProbe=PriorContentProbe;
    Fleet.Init(Scene);
    Platforms.Init(Scene,Landscape);
    Fleet.Missing+=Platforms.Missing;
    Audio.Init(Scene);
    Traffic.Init(Scene); FastLine.Init(Scene);CityLine.Init(Scene);CrossLine.Init(Scene);CommuterLine.Init(Scene);
    HapiStyle=-1;
    Passage[0]=MakeISM(MeshCube,MatSteelDark);
    Passage[1]=MakeISM(MeshCube,MatRail);
    RainBatch = MakeISM(MeshCube, MatFalling);

    ApplyEnvironment(EOTTimeOfDay::Day, EOTWeather::Clear);
    ApplyQuality(FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low));
}

void FOTWorld::Close() {
    Audio.Close();
    Traffic.Close();FastLine.Close();CityLine.Close();CrossLine.Close();CommuterLine.Close();
    if (Scene) Scene->Destroy();
    Scene = nullptr;
    SunLight = nullptr;
    FillLight = nullptr;
    SkyLight = nullptr;
    FogComp = nullptr;
    SkyDomeComp = nullptr;
    for(auto*& Part:PeakParts)Part=nullptr;
    SoLoad.Reset();
    for(auto*& Part:SoYard)Part=nullptr;
    YardDirection=0;
    YardVisible=false;
    HpLoad.Reset();
    BranchLoad.Reset();
    RoadLoad.Reset();RoadSites.clear();RoadRequested=RoadReady=false;RoadBlock=MIN_int32;
    for(auto*& Part:RoadParts)Part=nullptr;
    for(auto*& Part:BranchParts)Part=nullptr;
    LoadedBranch=0;
    BranchStyle=-1;
    HpRequested=false;
    for(auto*& Part:HapiParts)Part=nullptr;
    SoPrepared=SoRequested=HFPrepared=false;
    HapiStyle=-1;
    for(auto*& Part:HFParts)Part=nullptr;
    for(int i=0;i<9;++i){
        SoCurved[i]=SoVisible[i]=false;
        for(auto*& Part:SoParts[i])Part=nullptr;
    }
    Passage[0]=Passage[1]=nullptr;PassageStep=-1;
    RainBatch = nullptr;
    SkyMaterial=nullptr;
    River=nullptr;
    Landscape=nullptr;
    PermanentWay=nullptr;
    PbrMaster=nullptr;
    for (auto*& Material : Materials) Material=nullptr;
    for (auto*& Mesh : Meshes) Mesh=nullptr;
    Platforms.Close();
    Waiting.Close();Fleet.Close();
    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].StationPanel=nullptr;
        TilePool[s].LocalPanel=nullptr;
        TilePool[s].Channels.Empty();
        TilePool[s].AssignedCell = -999999;
    }
}

void FOTWorld::ApplyEnvironment(EOTTimeOfDay Time, EOTWeather Weather) {
    if(SkyInitialized && ActiveTime==Time && ActiveWeather==Weather)return;
    const bool CaptureSky=!SkyInitialized || ActiveTime!=Time;
    ActiveTime = Time;
    ActiveWeather = Weather;
    if (!SunLight || !FillLight || !FogComp) return;

    FRotator SunRot(-31.f, 131.f, 0.f);
    FLinearColor SunCol(1.0f, 0.905f, 0.755f);
    float SunInt = 4.3f;
    FLinearColor FillCol(0.88f, 0.90f, 0.97f);
    float FillInt = .75f;
    // The captured dome is a deep blue. A warmer, stronger sky light keeps the
    // side away from the sun grey instead of navy.
    FLinearColor SkyCol(1.0f, 0.86f, 0.70f);
    float SkyInt = 1.2f;
    FLinearColor FogCol(.422f,.546f,.674f);
    float FogDens = .0072f;

    switch (Time) {
    case EOTTimeOfDay::Morning:
        SunRot = FRotator(-18.f, 52.f, 0.f);
        SunCol = FLinearColor(1.0f, 0.82f, 0.64f);
        SunInt = 2.9f;
        FillCol = FLinearColor(0.68f, 0.76f, 0.92f);
        FillInt = 1.1f;
        SkyCol = FLinearColor(0.84f, 0.82f, 0.88f);
        SkyInt = 0.95f;
        FogCol = FLinearColor(0.72f, 0.74f, 0.82f);
        FogDens = 0.014f;
        break;
    case EOTTimeOfDay::Day:
        // Sun, fill and sky can be tried out from the command line.
        FParse::Value(FCommandLine::Get(),TEXT("OTDaySun="),SunInt);
        FParse::Value(FCommandLine::Get(),TEXT("OTDayFill="),FillInt);
        FParse::Value(FCommandLine::Get(),TEXT("OTDaySky="),SkyInt);
        break;
    case EOTTimeOfDay::Evening:
        SunRot = FRotator(-11.f, -65.f, 0.f);
        SunCol = FLinearColor(1.0f, 0.56f, 0.28f);
        SunInt = 2.6f;
        FillCol = FLinearColor(0.55f, 0.45f, 0.68f);
        FillInt = 0.95f;
        SkyCol = FLinearColor(0.78f, 0.54f, 0.48f);
        SkyInt = 0.85f;
        FogCol = FLinearColor(0.68f, 0.44f, 0.36f);
        FogDens = 0.015f;
        break;
    case EOTTimeOfDay::Night:
        SunRot = FRotator(-35.f, -120.f, 0.f);
        SunCol = FLinearColor(0.32f, 0.44f, 0.72f);
        SunInt = 0.65f;
        FillCol = FLinearColor(0.14f, 0.20f, 0.34f);
        FillInt = 0.42f;
        SkyCol = FLinearColor(0.16f, 0.24f, 0.42f);
        SkyInt = 0.55f;
        FogCol = FLinearColor(0.05f, 0.08f, 0.14f);
        FogDens = 0.020f;
        break;
    }

    const auto& Climate=ot::weather::get(Weather);
    SunInt*=Climate.sun; FillInt*=Climate.fill; SkyInt*=Climate.sky;
    FogDens*=Climate.fog;
    if (Weather==EOTWeather::Cloudy) {
        FogCol=FMath::Lerp(FogCol,FLinearColor(.52f,.56f,.60f),.55f);
    } else if (Weather==EOTWeather::Rain) {
        FogCol=FMath::Lerp(FogCol,FLinearColor(.30f,.36f,.42f),.65f);
    } else if (Weather==EOTWeather::Thunderstorm) {
        FogCol=FMath::Lerp(FogCol,FLinearColor(.16f,.215f,.29f),.71f);
        FillCol=FMath::Lerp(FillCol,FLinearColor(.42f,.56f,.76f),.32f);
    } else if (Weather==EOTWeather::Snow) {
        const auto SnowFog=Time==EOTTimeOfDay::Night?FLinearColor(.135f,.18f,.25f):FLinearColor(.71f,.78f,.85f);
        FogCol=FMath::Lerp(FogCol,SnowFog,.65f);
        SunCol=FMath::Lerp(SunCol,FLinearColor(.83f,.9f,1.f),.42f);
    } else if (Weather==EOTWeather::Blizzard || Weather==EOTWeather::Fog) {
        const bool White=Weather==EOTWeather::Blizzard;
        const auto Veil=Time==EOTTimeOfDay::Night?FLinearColor(.10f,.125f,.165f):White?FLinearColor(.70f,.76f,.83f):FLinearColor(.64f,.68f,.71f);
        FogCol=FMath::Lerp(FogCol,Veil,.82f);
        SunCol=FMath::Lerp(SunCol,FLinearColor(.86f,.91f,.97f),.6f);
    } else if (Weather==EOTWeather::Downpour || Weather==EOTWeather::Typhoon) {
        FogCol=FMath::Lerp(FogCol,Time==EOTTimeOfDay::Night?FLinearColor(.05f,.065f,.085f):FLinearColor(.25f,.30f,.35f),.76f);
    }
    StormLight=-1.f;
    // Clear-weather aerial perspective. Keep storm visibility and night adaptation.
    const bool OpenDay=Weather==EOTWeather::Clear && Time!=EOTTimeOfDay::Night;
    if(OpenDay){
        const bool Noon=Time==EOTTimeOfDay::Day;
        FillInt*=Noon?.89f:.94f;
        FogDens*=Noon?1.12f:1.055f;
        FogCol=FMath::Lerp(FogCol,Noon?FLinearColor(.51f,.65f,.82f):
            FLinearColor(.95f,.67f,.46f),Noon?.13f:.09f);
    }
    SunDay=SunInt; FillDay=FillInt; SkyDay=SkyInt; DarkAdaptation=-1.f;
    SunLight->SetWorldRotation(SunRot);SunTurned=false;
    SunLight->SetLightColor(SunCol);
    SunLight->SetIntensity(SunInt);
    FillLight->SetLightColor(FillCol);
    FillLight->SetIntensity(FillInt);
    if (SkyMaterial) {
        const auto Id=!Climate.open ? OvercastSky :
            (Time==EOTTimeOfDay::Evening || Time==EOTTimeOfDay::Morning) ? SunsetSky : ClearSky;
        if (auto* Tex=SkyTextures[Id]) {
            SkyMaterial->SetTextureParameterValue(TEXT("Sky"),Tex);
            if(River)River->SetTextureParameterValue(TEXT("Sky"),Tex);
        }
        auto Tint=Time==EOTTimeOfDay::Night?FLinearColor(.012f,.02f,.046f):
            Time==EOTTimeOfDay::Morning?FLinearColor(.78f,.843f,1.029f):
            Time==EOTTimeOfDay::Evening?FLinearColor(1.01f,.623f,.487f):FLinearColor(.72f,.80f,.94f);
        Tint*=Climate.tint;
        SkyMaterial->SetVectorParameterValue(TEXT("Tint"),Tint);
        // Lowland rivers are a dull green, far darker than the sky above.
        if(River)River->SetVectorParameterValue(TEXT("Tint"),Tint*FLinearColor(.46f,.44f,.33f));
        ProbeLight=Tint*(Climate.open?1.f:.79f);
    }
    if (SkyLight) {
        SkyLight->SetLightColor(SkyCol);
        SkyLight->SetIntensity(SkyInt);
        // Retain the time-of-day irradiance during live weather changes.
        // Climate already updates the fill, light intensity, fog, dome and
        // water. A full cubemap capture here can stall the simulation clock.
        if (CaptureSky) SkyLight->RecaptureSky();
        SkyInitialized=true;
    }
    FogComp->SetFogInscatteringColor(FogCol);
    FogComp->SetFogDensity(FogDens);
    FogComp->SetStartDistance(Climate.snow?2400.f:(OpenDay?3200.f:0.f));
    FogComp->SetFogMaxOpacity(Climate.snow?.92f:1.f);
    if(Materials[MatFalling]){
        Materials[MatFalling]->SetVectorParameterValue(TEXT("EmissiveColor"),FogCol*(Climate.snow?1.22f:1.38f));
        Materials[MatFalling]->SetScalarParameterValue(TEXT("EmissiveStrength"),1.f);
    }
    FogComp->SetFogHeightFalloff(.11f);
    // The engine's second fog layer lies on the ground: mist in the fields,
    // spray in heavy rain, drifting snow. Volumetric fog can be tried with
    // OT.VolumetricFog 1; it is off until measured on this machine.
    const float Low=Weather==EOTWeather::Fog?.045f:Weather==EOTWeather::Blizzard?.05f:Weather==EOTWeather::Typhoon?.03f:
        Weather==EOTWeather::Downpour?.022f:0.f;
    FogComp->SecondFogData.FogDensity=Low;
    FogComp->SecondFogData.FogHeightFalloff=.55f;
    FogComp->SecondFogData.FogHeightOffset=-200.f;
    static TAutoConsoleVariable<int32> VolumeFog(TEXT("OT.VolumetricFog"),0,TEXT("1: light shafts in fog and heavy rain"));
    FogComp->SetVolumetricFog(VolumeFog.GetValueOnGameThread()!=0 && Climate.fog>4.f);
    FogComp->MarkRenderStateDirty();
    // Haze glows towards the sun; thick cloud hides that glow.
    FogComp->SetDirectionalInscatteringExponent(6.f);
    FogComp->SetDirectionalInscatteringStartDistance(4500.f);
    FogComp->SetDirectionalInscatteringColor(SunCol*(Time==EOTTimeOfDay::Night?.03f:.42f)*Climate.sun);

    // PBR Wetness modulation in Rain (clamped roughness >= 0.18 inside M_OT_PBR_Master)
    const float Wet=Climate.wet;
    if (PermanentWay)PermanentWay->SetScalarParameterValue(TEXT("Wetness"),Wet);
    if (Landscape) {
        Landscape->SetScalarParameterValue(TEXT("Wetness"),ot::weather::sceneryWet(Weather));
        Landscape->SetScalarParameterValue(TEXT("EmissiveStrength"),Time==EOTTimeOfDay::Night?2.05f:1.22f);
    }
    for (EMatSlot M : {MatBallast, MatRail, MatSleeper, MatConcrete, MatTactile, MatRoof, MatGround, MatLand, MatPave, MatGravel, MatHouseWall, MatBuilding}) {
        if (Materials[M]) Materials[M]->SetScalarParameterValue(TEXT("Wetness"),
            M==MatRail || M==MatBallast || M==MatSleeper?Wet:ot::weather::sceneryWet(Weather)*
                (M==MatHouseWall?.32f:M==MatBuilding?.45f:M==MatGravel?.52f:
                 M==MatConcrete?.68f:M==MatGround || M==MatLand?.60f:1.f));
    }

    // Dynamic Emissive boost at Evening / Night for lamps, cab panel, and urban windows
    const bool bDark = (Time == EOTTimeOfDay::Evening || Time == EOTTimeOfDay::Night);
    if (Materials[MatEmissiveWarm]) Materials[MatEmissiveWarm]->SetScalarParameterValue(TEXT("EmissiveStrength"), bDark ? 6.5f : 2.2f);
    if (Materials[MatCabPanel]) Materials[MatCabPanel]->SetScalarParameterValue(TEXT("EmissiveStrength"), bDark ? 0.65f : 0.18f);
    if (Materials[MatBuilding]) {
        Materials[MatBuilding]->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(0.95f, 0.82f, 0.55f));
        Materials[MatBuilding]->SetScalarParameterValue(TEXT("EmissiveStrength"), Time == EOTTimeOfDay::Night ? 0.22f : (Time == EOTTimeOfDay::Evening ? 0.08f : 0.0f));
    }

    if (RainBatch && !ot::weather::falls(Weather)) {
        RainBatch->SetVisibility(false);
    }
}

void FOTWorld::SetTunnelLight(float Depth,float Station,float Flash) {
    if (FMath::IsNearlyEqual(DarkAdaptation,Depth,.001f) &&
        FMath::IsNearlyEqual(PlatformLight,Station,.001f) &&
        FMath::IsNearlyEqual(StormLight,Flash,.001f))return;
    StormLight=Flash;
    DarkAdaptation=Depth;PlatformLight=Station;
    if (SunLight)SunLight->SetIntensity(FMath::Lerp(SunDay+.65f*Flash,.053f+.21f*Station,Depth));
    if (FillLight)FillLight->SetIntensity(FMath::Lerp(FillDay+.50f*Flash,.185f+.56f*Station,Depth));
    if (SkyLight)SkyLight->SetIntensity(FMath::Lerp(SkyDay,.050f+.44f*Station,Depth));
}

void FOTWorld::ApplyQuality(const FOTGraphicsSettings& Request) {
    auto Settings=Request;
#if PLATFORM_MAC
    // After a verified Intel Iris Plus / Metal watchdog reset, keep the
    // authored contact occlusion and platform lighting. Do not submit CSM
    // depth passes here. The saved preference is portable to another GPU.
    if (UsesBakedShadows())Settings.Shadows=false;
#endif
    const bool Replant=ActiveQuality.Foliage!=Settings.Foliage ||
        (ActiveQuality.Preset==EOTQualityPreset::Low)!=(Settings.Preset==EOTQualityPreset::Low);
    ActiveQuality = Settings;
    LayoutDirty=true;
    SetCVarInt(TEXT("r.MotionBlurQuality"),0);
    SetCVarInt(TEXT("r.DepthOfFieldQuality"),0);
    SetCVarInt(TEXT("r.BloomQuality"),Settings.Preset==EOTQualityPreset::Low?0:3);
    SetCVarInt(TEXT("r.AllowOcclusionQueries"),1);
    for (auto& Slot:TilePool) for (int i=TC_Track;i<Slot.Channels.Num();++i) {
        const bool Blades=i==TC_WayGrass || i==TC_LeafGrass || i==TC_LeafSedge;
        const float Base=i==TC_VineRow?180.f:i==TC_Grove?290.f:i==TC_VillageHouse?362.f:i>=TC_SubBracket && i<=TC_LocalName?134.f:
            i>=TC_SubTube && i<=TC_SubEnd?648.f:i==TC_Shrub || i==TC_Fence || i==TC_Bench || Blades?144.f:
            i==TC_LeafVine?136.f:i==TC_LeafBush || i==TC_LeafBank?197.f:
            i>=TC_TownFlat3 && i<=TC_TownHighway?(i>=TC_TownHomeW && i<=TC_TownHomeF?362.f:i==TC_TownWall?410.f:i==TC_TownBlueGantry?490.f:620.f):
            i>=TC_TamaTruss && i<=TC_TamaRow?(i==TC_TamaRow?493.f:i==TC_TamaBlock?717.f:1080.f):
            i==TC_Hill || i==TC_TokyoDeck || i==TC_TokyoPier?1000.f:i==TC_WayTrack || i==TC_WayBrick || i==TC_WayShaft || i==TC_WayCrest || i==TC_WayStone || i==TC_Track || i==TC_Bore || i==TC_Portal || i==TC_Office?675.f:
            i==TC_Apart || i==TC_Line || i==TC_Gantry || i>=TC_ParkEnd?490.f:332.f;
        const bool Fine=i==TC_Fence || i==TC_Pole || i==TC_Shrub || i==TC_Bench || i==TC_Margin || Blades || i==TC_WayVerge;
        const float Distance=Settings.Preset==EOTQualityPreset::Low ? Base*(Fine?.62f:i==TC_Hill?.61f:.81f):Base;
        const int32 End=int(100*Distance*(1.f+int(Settings.Preset)*.238f));
        Slot.Channels[i]->SetCullDistances(End*9/10,End);
        if(i==TC_Signal)for(auto* Lens:Slot.Lamps)Lens->SetCullDistances(End*9/10,End);
        Slot.Channels[i]->SetCastShadow(Settings.Shadows && i!=TC_TamaWater && i!=TC_TamaShore && !(i>=TC_SubTube && i<=TC_StationName) && i!=TC_Track && i!=TC_Line && i!=TC_Hill && i!=TC_WayTrack && i!=TC_WayWire);
    }
    if (SunLight) {
        const bool Ultra=Settings.Preset==EOTQualityPreset::Ultra;
        const bool Near=Settings.Preset==EOTQualityPreset::Low || Settings.Preset==EOTQualityPreset::Medium;
        SunLight->SetDynamicShadowDistanceMovableLight(Near?3400.f:Ultra?14500.f:8300.f);
        SunLight->SetDynamicShadowCascades(Near?1:Ultra?3:2);
        SunLight->SetCascadeDistributionExponent(2.35f);
        SunLight->SetCascadeTransitionFraction(.155f);
        SunLight->SetShadowDistanceFadeoutFraction(.22f);
        SunLight->SetCastShadows(Settings.Shadows);
    }
    // The project default is a higher-priority CVar than SetByGameSetting.
    // Reapply an explicit per-player AA choice without altering the engine ini.
    const bool Upsample=Settings.AntiAliasing==2 && Settings.ScreenPercentage<100;
    if (auto* AA=IConsoleManager::Get().FindConsoleVariable(TEXT("r.DefaultFeature.AntiAliasing")))
        AA->Set(FMath::Clamp(Settings.AntiAliasing,0,2), ECVF_SetByCode);
    SetCVarInt(TEXT("r.PostProcessAAQuality"),Settings.AntiAliasing==2?4:Settings.AntiAliasing==1?2:0);
    SetCVarInt(TEXT("r.TemporalAA.Algorithm"),0);
    SetCVarInt(TEXT("r.TemporalAA.Upsampling"),Upsample?1:0);
    SetCVarInt(TEXT("r.DynamicRes.OperationMode"),0);
    SetCVarInt(TEXT("sg.TextureQuality"), FMath::Clamp(Settings.TextureQuality, 0, 3));
    SetCVarFloat(TEXT("r.ScreenPercentage"), float(FMath::Clamp(Settings.ScreenPercentage, 50, 100)));
    SetCVarInt(TEXT("r.VSync"), Settings.VSync ? 1 : 0);
    SetCVarFloat(TEXT("t.MaxFPS"), static_cast<float>(Settings.MaxFps));
    SetCVarInt(TEXT("r.ReflectionEnvironment"), Settings.Reflections>0?1:0);
    SetCVarInt(TEXT("r.SSR.Quality"), Settings.Reflections==2?3:0);
    SetCVarInt(TEXT("r.Shadow.MaxResolution"), Settings.Preset==EOTQualityPreset::Ultra?2048:1024);
    // HISM uses foliage.LODDistanceScale in 4.27, independently of static
    // mesh distance. Keep the cockpit and lead car in the close LOD.
    SetCVarFloat(TEXT("foliage.LODDistanceScale"), Settings.Preset==EOTQualityPreset::Low?.41f:
                 Settings.Preset==EOTQualityPreset::Medium?.67f:Settings.Preset==EOTQualityPreset::High?.87f:1.11f);
    SetCVarFloat(TEXT("r.StaticMeshLODDistanceScale"), Settings.Preset==EOTQualityPreset::Low?1.15f:
                 Settings.Preset==EOTQualityPreset::Ultra?.54f:Settings.Preset==EOTQualityPreset::High?.79f:1.f);
    if (Replant) for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].AssignedCell = -999999;
    }
}

bool FOTWorld::UsesBakedShadows() const {
#if PLATFORM_MAC
    return GRHIAdapterName.Contains(TEXT("Intel")) && GRHIAdapterName.Contains(TEXT("Iris"));
#else
    return false;
#endif
}

// Only the instrumented drive uses these independent A/B switches. They
// never write settings or alter the number of vehicles or occupied cells.
void FOTWorld::ApplyDiagnostic(int Shadows,float InstanceScale,float MeshScale,bool NoBloom) {
    if (SunLight && Shadows>=2 && Shadows<=4 && ActiveQuality.Shadows) {
        const bool Far=Shadows==3;
        SunLight->SetDynamicShadowDistanceMovableLight(Far?9600.f:5600.f);
        SunLight->SetDynamicShadowCascades(Far?2:1);
        SetCVarInt(TEXT("r.Shadow.MaxResolution"),1024);
        SetCVarInt(TEXT("r.Shadow.MaxCSMResolution"),1024);
        if (Shadows==4) for (auto& Slot:TilePool) for (int i=TC_Track;i<Slot.Channels.Num();++i) {
            // Distant static occlusion and fine wires have authored shading.
            const bool Cast=(i>=TC_HomeA && i<=TC_Elm) || (i>=TC_Shelter && i<=TC_Bridge) ||
                i==TC_WayFlyover || i==TC_WayDeck || i==TC_TokyoDeck || i==TC_Gantry ||
                i==TC_LeafOak || i==TC_LeafElm || i==TC_WayMast;
            Slot.Channels[i]->SetCastShadow(Cast);
        }
    }
    if(InstanceScale>0)SetCVarFloat(TEXT("foliage.LODDistanceScale"),FMath::Clamp(InstanceScale,.32f,1.4f));
    if(MeshScale>0)SetCVarFloat(TEXT("r.StaticMeshLODDistanceScale"),FMath::Clamp(MeshScale,.50f,1.5f));
    if(NoBloom)SetCVarInt(TEXT("r.BloomQuality"),0);
}

void FOTWorld::ShowSunrisePassage(const FVector& First,const FVector& Second,float Progress){
    // Use the two actual car poses on curves and grades. Only update the
    // instance buffer when an exercise advances, never on a passing frame.
    const FVector Delta=Second-First;
    const float Length=Delta.Size();
    if(!FMath::IsFinite(Length) || Length<20.f || Length>160.f){HidePassage();return;}
    const FTransform Frame(Delta.Rotation(),(First+Second)*.5f,
        FVector(Length/(200.f*ot::game::sunriseInset),1.f,1.f));
    for(auto* Batch:Passage)Batch->SetRelativeTransform(Frame);
    const int Step=ot::game::sunriseStepBase+FMath::RoundToInt(Progress*1000.f);
    if(Step==PassageStep)return;
    PassageStep=Step;
    TArray<FTransform> Parts[2];
    ot::game::sunrisePassage(Progress,[&](int Id,float X,float Y,float Z,float L,float W,float H,float Yaw){
        Parts[Id].Emplace(FRotator(0.f,Yaw,0.f),FVector(X,Y,Z)*100.f,FVector(L,W,H));
    });
    for(int Id=0;Id<2;++Id){
        auto* Batch=Passage[Id];
        if(Batch->GetInstanceCount()!=Parts[Id].Num()){
            Batch->ClearInstances();
            Batch->AddInstances(Parts[Id],false);
        }else Batch->BatchUpdateInstancesTransforms(0,Parts[Id],false,true,true);
        Batch->SetVisibility(true);
    }
}

void FOTWorld::HidePassage(){
    if(PassageStep<0)return;
    for(auto* Batch:Passage)if(Batch)Batch->SetVisibility(false);
    PassageStep=-1;
}

void FOTWorld::AddInst(TArray<UInstancedStaticMeshComponent*>& Target, int32 Channel, FVector CenterM, FVector Scale, FRotator Rot) {
    if (Channel < 0 || Channel >= Target.Num() || !Target[Channel]) return;
    Target[Channel]->AddInstance(FTransform(Rot, CenterM * 100.f, Scale));
}

FString FOTWorld::ResolveTileAssetId(int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle) const {
    if (!Bundle || Cell < 0) return TEXT("zone_approach_ext");
    const double SampleM = static_cast<double>(Cell) * 500.0 + 1.0;
    const auto& RP = Line.geography(Sim.resolvedPath());
    if (RP.cumulativeM.size() < 2) return TEXT("zone_generic");

    for (size_t e = 0; e < RP.edgeIds.size(); ++e) {
        const double EStart = RP.cumulativeM[e];
        const double EEnd = RP.cumulativeM[e + 1];
        if (SampleM >= EStart && SampleM < EEnd) {
            const auto* Leg=ot::game::rapidLeg(RP.edgeIds[e]);
            const std::string_view EdgeId=Leg?std::string_view(Leg->source):std::string_view(RP.edgeIds[e]);
            const double LocalM=SampleM-EStart+(Leg?Leg->offset:0);
            for (const auto& Edge : Bundle->edges) {
                if (Edge.id!=EdgeId) continue;
                for (const auto& Tid:Edge.tileIds) {
                    for (const auto& T:Bundle->tiles) {
                        if (T.id!=Tid) continue;
                        if (LocalM>=T.startM && LocalM<T.endM && !T.assetId.empty())
                            return UTF8_TO_TCHAR(T.assetId.c_str());
                        break;
                    }
                }
                break;
            }
        }
    }
    return TEXT("zone_tail_ext");
}

void FOTWorld::SubmitChannels(FTileSlot& Slot,int32 Budget) {
    const double SubmissionStart=FPlatformTime::Seconds();
    while (Slot.NextChannel<kNumTileChannels && Budget>0) {
        const int i=Slot.NextChannel++;
        auto* Batch=Slot.Channels[i];
        const auto& Instances=Slot.Instances[i];
        if (!Instances.Num() && !Batch->GetInstanceCount()) continue;
        --Budget;
        ++RegistrationCount;
        if (Batch->GetInstanceCount()) Batch->ClearInstances();
        if (Instances.Num()) Batch->AddInstances(Instances,false);
        if (auto* Tree=Cast<UHierarchicalInstancedStaticMeshComponent>(Batch)) {
            if (Instances.Num()) Tree->BuildTreeIfOutdated(true,false);
        }
    }
    SubmissionMs+=(FPlatformTime::Seconds()-SubmissionStart)*1000.;
}

void FOTWorld::BuildTileSlot(FTileSlot& Slot, int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle, bool bGallery, bool Stage) {
    const double StartSec = FPlatformTime::Seconds();
#include "BuildLandscape.inl"
    PlacementMs+=(FPlatformTime::Seconds()-StartSec)*1000.;
    Slot.NextChannel=0;
    if (!Stage) SubmitChannels(Slot,kNumTileChannels);
    Slot.AssignedCell = Cell;
    Slot.AssignedSession = Session;
    Slot.bGalleryMode = bGallery;

    const double SwapMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
    ++TotalTileSwaps;
    LastSwapMs = SwapMs;
    MaxSwapMs = FMath::Max(MaxSwapMs, SwapMs);
}

void FOTWorld::UpdatePrecipitation(const FVector& AnchorCm,float YawDeg,double NowSec,double HeadMetres) {
    if(!RainBatch)return;
    const bool Show=ot::weather::visible(ActiveWeather,IsTunnel,ActiveQuality.RainDrops);
    RainBatch->SetVisibility(Show);
    if(!Show)return;
    // Rain and snow share the original instance buffer and the same draw call.
    // Rotate with the track to avoid leaving the precipitation behind on bends.

    const FQuat Bearing=FRotator(0.f,YawDeg,0.f).Quaternion();
    const int Falling=ot::weather::get(ActiveWeather).drops;
    RainTransforms.Reset(Falling);
    for(int i=0;i<Falling;++i) {
        const auto P=ot::weather::particle(ActiveWeather,i,NowSec,HeadMetres);
        const auto Spot=AnchorCm+Bearing.RotateVector(FVector(P.x,P.y,P.z)*100.f);
        RainTransforms.Emplace(Bearing*FRotator(P.tilt,0.f,0.f).Quaternion(),Spot,
                               FVector(P.width,P.width,P.length));
    }
    if(RainBatch->GetInstanceCount()!=Falling){
        RainBatch->ClearInstances();
        RainBatch->AddInstances(RainTransforms,false);
    }
    else RainBatch->BatchUpdateInstancesTransforms(0,RainTransforms,false,true,true);
}

void FOTWorld::UpdateOfflineAudio(const ot::sim::Simulation& Sim,uint64 Generation,float Throttle,float Brake) {
    const auto& S=Sim.currentSnapshot();
    if(Session!=Generation || S.tick<OfflineTick) {
        Line.reset(Sim.resolvedPath(),false,Sim.service().serviceClass=="so_trial_3");
        Session=Generation;
        OfflineTick=S.tick;
        Fleet.DoorOpen=0.f;
    }
    Line.updateFujisawa(Sim);
    const float Dt=FMath::Min(float(S.tick-OfflineTick)/60.f,.25f);
    OfflineTick=S.tick;
    Fleet.DoorOpen=FOTFleet::DoorPosition(S.phase,FOTFleet::DoorsMayOpen(Sim,Line),Fleet.DoorOpen,Dt);
    const double HeadM=Line.location(S.pathM);
    const bool Tunnel=Line.enclosed(HeadM);
    const auto Storm=ot::weather::stormAt(ActiveWeather,double(S.tick)/60.,Tunnel);
    // The isolated test measures the cab and PA. It has no passing train scene.
    UpdateAudio(Sim,Generation,Throttle,Brake,true,false,Tunnel,HeadM,Storm.rumble,{});
}

void FOTWorld::UpdateAudio(const ot::sim::Simulation& Sim,uint64 Generation,float Throttle,float Brake,
                           bool Cabin,bool bGallery,bool Tunnel,double HeadM,float Rumble,
                           const ot::traffic::Encounter& Other) {
    const auto& S=Sim.currentSnapshot();
    const auto& Consist=Sim.resolvedFormation().cars;
    const double JourneyM=bGallery?0.:S.pathM;
    const auto& Calls=Sim.service().calls;
    const size_t Call=S.callIndex;
    const auto* LineAudio=!TitleCamera && Call+1<Calls.size()?ot::audio::station(Calls[Call+1].nodeId):nullptr;
    const bool LastCall=Call+2==Calls.size() && Line.Branch.kind()!=ot::rail::BranchRoute::Negishi;
    const double SinceStop=LineAudio?S.pathM-Sim.resolvedPath().cumulativeM[size_t(Calls[Call].vertex)]:0.;
    const double LegLength=LineAudio?Sim.resolvedPath().cumulativeM[size_t(Calls[Call+1].vertex)]-
        Sim.resolvedPath().cumulativeM[size_t(Calls[Call].vertex)]:0.;
    ot::game::Departure CrewInfo;
    CrewInfo.serviceId=Sim.service().id;CrewInfo.cars=int(Consist.size());
    const bool Solo=ot::game::crewOf(CrewInfo)==ot::game::Crew::OneMan;
    Audio.NextStop(Generation,Call,ot::audio::service(Sim.service().id),LineAudio,LastCall,SinceStop,LegLength,AnnouncementMode,S.phase==ot::sim::RunPhase::Running,
        !Quiet && !bGallery && !TitleCamera && !S.detachBlackout && S.phase!=ot::sim::RunPhase::Paused,
        Solo,ShortTurn,ShortTurn && Call+2==Calls.size(),int(ot::game::Disruption::variation(S.runId+Calls.back().nodeId)%3));
    ot::audio::Mechanical EquipmentState;
    if(!Consist.empty())EquipmentState.stock=Consist.front().series;
    EquipmentState.session=Generation;
    EquipmentState.tick=S.tick;
    EquipmentState.m=JourneyM;
    EquipmentState.bend=float((Line.at(HeadM+8.).axis-Line.at(HeadM-8.).axis).length());
    // Use the same ramps as the visible extra rails. Only the train passing
    // a turnout gets a wheel impact. An ordinary island platform has none.
    if(Line.Branch.at(HeadM)){
        const int StopIdx=Line.Branch.nearest(HeadM);
        const auto Layout=Line.Branch.station(StopIdx);
        const double StopM=Line.Branch.mark(StopIdx);
        if(Layout.roads>2 || (Layout.roads==2 && Line.Branch.base(StopM)<.1)){
            const double ForkM=HeadM<StopM?StopM-20.*Line.Branch.cars()-166.:StopM+166.;
            if(ForkM>=Line.Branch.info->offset())EquipmentState.frog=ForkM;
        }
    }else if(Line.sotetsuRoute()){
        const auto Section=Line.stationThroat(HeadM);
        if(Section.plan.roads>2)
            EquipmentState.frog=HeadM-Section.rel+(Section.rel<0.?-358.:162.);
        if(Line.fromEbina() && JourneyM>=66. && JourneyM<143.)
            EquipmentState.frog=JourneyM<111.?66.:113.;
    }
    Audio.DoorWarning=!TitleCamera && !bGallery && ot::game::DoorCycle::warning(Sim);
    Audio.Tick(float(S.speedMps),Throttle,Brake,EquipmentState,Cabin,ActiveWeather,Rumble,
        Tunnel,Fleet.DoorOpen,Other.direction,Other.distance,Other.length,Other.speed,Other.tone,
        Quiet || bGallery || S.phase==ot::sim::RunPhase::Paused);
}

void FOTWorld::Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle,
                      uint64 Generation, int View, int Gallery, float Angle, float Radius, float Throttle, float Brake,const ot::game::UnoCoupling* Link) {
    PlacementMs=SubmissionMs=AsyncReadyMs=0.;
    AssetWaits=RegistrationCount=0;
    if (!Scene || !Camera) return;
    const auto& S = Sim.currentSnapshot();
    const bool bGallery = (Gallery >= 0);
    const bool Changed=Session!=Generation || (PreviousGallery>=0)!=bGallery;
    if(Changed) {
        // Swap the complete sign sheet once at service selection. All slots
        // share it, including future prefetched tiles. Reset on a return to JR.
        const bool HpSheet=ot::game::hapi::active(Sim.service().id);
        const bool SoSheet=ot::game::sotetsu::active(Sim.service().id);
        // Only the Asuwa crossing uses red-brown paint. Clear the override
        // on every route change so the Tama bridge retains its own finish.
        const auto* BranchSheet=ot::game::expansion::pathInfo(Sim.resolvedPath().id);
        const bool Arakawa=BranchSheet && (BranchSheet->route==ot::rail::BranchRoute::TozaiThrough ||
            BranchSheet->route==ot::rail::BranchRoute::ToyoThrough);
        // The timber cubes are only used on Usui. Rebind on every service change.
        auto* TubeLight=Arakawa?CreatePbrMat(Scene,TEXT("PaintedBody"),FLinearColor::White,
            1.f,1.f,.4f,0.f,FLinearColor(.83f,.94f,1.f),2.2f):nullptr;
        for(auto& Tile:TilePool)if(Tile.Channels.IsValidIndex(TC_Timber) && Tile.Channels[TC_Timber])
            Tile.Channels[TC_Timber]->SetMaterial(0,TubeLight?TubeLight:Materials[MatTimber]);
        auto* TrussCoat=Arakawa?CreatePbrMat(Scene,TEXT("PaintedBody"),
            FLinearColor::FromSRGBColor({162,191,210}),1.f,1.f,1.21f,.27f):HpSheet?CreatePbrMat(Scene,TEXT("PaintedBody"),
            FLinearColor::FromSRGBColor({151,66,45}),1.f,1.f,1.21f,.27f):nullptr;
        for(auto& Tile:TilePool)if(Tile.Channels.IsValidIndex(TC_TamaTruss) && Tile.Channels[TC_TamaTruss])
            Tile.Channels[TC_TamaTruss]->SetMaterial(0,TrussCoat);

        const bool Western=BranchSheet && (BranchSheet->route==ot::rail::BranchRoute::Gotemba || ot::game::expansion::uno(BranchSheet->route));
        const TCHAR* SheetName=HpSheet?TEXT("HapiPanels"):SoSheet?TEXT("SotetsuPanels"):
            Western?TEXT("WestPanels"):TEXT("PlatformPanels");
        if(auto* Sheet=LoadObject<UTexture2D>(nullptr,*FString::Printf(
            TEXT("/Game/OT/Textures/T_OT_%s.T_OT_%s"),SheetName,SheetName))) {
            for(auto& Tile:TilePool)if(Tile.StationPanel)
                Tile.StationPanel->SetTextureParameterValue(TEXT("Sky"),Sheet);
        } else ++Fleet.Missing;
    }
    if (Changed || CurrentCell==-999999){
        Line.reset(Sim.resolvedPath(),bGallery || Traffic.Inspect>=0,Sim.service().serviceClass=="so_trial_3");
        Line.Branch.info=ot::game::expansion::tozaiTrack(Line.Branch.info,Sim.service().id);
    }
    // The odometer and station index stay continuous. The track, terminal
    // and platform are now viewed from the cab at the other end of the set.
    if(!bGallery && !Link && Traffic.Inspect<0 && Line.updateFujisawa(Sim)){
        for(auto& Tile:TilePool)Tile.AssignedCell=-999999;
        LayoutDirty=true;
    }
    LinkScene=Link!=nullptr;
    const double JourneyM = Link?Link->location():bGallery?0.:S.pathM;
    const double HeadM = Line.location(JourneyM);
    const int32 Cell = static_cast<int32>(std::floor(HeadM / 500.0));
    const double OriginM = static_cast<double>(Cell) * 500.0;
    const int32 LookAhead=FMath::Clamp(ActiveQuality.ViewDistanceTiles,2,4);
    const int32 MinCell=bGallery?-1:Cell-(Line.down?LookAhead:1);
    const int32 MaxCell=bGallery?1:Cell+(Line.down?1:LookAhead);
    const auto Origin=Line.point(OriginM);
    auto Cm=[](ot::rail::XY p){return FVector(float(p.x*100.),float(p.y*100.),0);};
    if (Changed || Cell!=CurrentCell || LayoutDirty) {
        Session=Generation;
        for (int32 TargetCell=MinCell;TargetCell<=MaxCell;++TargetCell) {
            auto& Slot=TilePool[(TargetCell%kTilePoolSlots+kTilePoolSlots)%kTilePoolSlots];
            if (Slot.AssignedCell!=TargetCell || Slot.AssignedSession!=Session || Slot.bGalleryMode!=bGallery)
                BuildTileSlot(Slot,TargetCell,Sim,Bundle,bGallery);
            // A seek can skip the entire prefetch interval. Never show a partial tile.
            if (Slot.NextChannel<kNumTileChannels) SubmitChannels(Slot,kNumTileChannels);
            Slot.Root->SetRelativeLocation(Cm(Line.point(500.*TargetCell)-Origin));
        }
        for (auto& Slot:TilePool) {
            const bool Active=Slot.AssignedCell>=MinCell && Slot.AssignedCell<=MaxCell && Slot.AssignedSession==Session;
            if (Active!=Slot.Visible) {Slot.Visible=Active;Slot.Root->SetVisibility(Active,true);}
        }
        CurrentCell=Cell;
        CurrentTileAsset=ResolveTileAssetId(Cell,Sim,Bundle);
        LayoutDirty=false;
    }
    const bool ReleasedZushi=ot::game::zushiReleased(S,Sim.service());
    const int32 Released=(Sim.service().id.rfind("svc_so_",0)==0 || Sim.service().id.rfind("svc_hp_",0)==0 || Line.Branch.active())?
        2*int32(S.callIndex)+2+int32(ReleasedZushi):int32(ReleasedZushi);
    for(auto& Slot:TilePool) {
        if(!Slot.Visible || Slot.LastRelease==Released)continue;
        Slot.LastRelease=Released;
        for(auto* Lens:Slot.Lamps)if(Lens->GetInstanceCount())Lens->ClearInstances();
        for(const auto& Head:Slot.Heads) {
            const auto Aspect=Sim.service().id=="svc_hp_1023m" && Head.Approach && Head.Call>0 &&
                Head.Call+1<int(Sim.service().calls.size())?ot::game::RouteLamp::Green:Head.Call>=0?
                (Head.Call<=int(S.callIndex) && Head.Call+1<int(Sim.service().calls.size())?
                    ot::game::RouteLamp::Green:Head.Approach?ot::game::RouteLamp::Yellow:ot::game::RouteLamp::Red):
                Head.Metres==60068.?ot::game::RouteLamp::Red:
                Head.Metres==59568.?ot::game::RouteLamp::Yellow:
                ot::game::routeLamp(Line.down,Head.Metres,Head.Adjacent,ReleasedZushi);
            if(Aspect==ot::game::RouteLamp::Green)continue;
            // Cover the cooked pilot, then light the selected aperture.
            // Use three strips per lens to stay inside the existing hood.
            auto Disc=[&](int Index,float Height) {
                for(int Strip=-1;Strip<=1;++Strip) {
                    const float Width=Index==0?.255f:(Strip==0?.235f:.17f);
                    const FTransform Lens(FQuat::Identity,FVector(-32.f,0,Height+Strip*8.4f),
                        FVector(.018f,Width,.084f));
                    Slot.Lamps[Index]->AddInstance(Lens*Head.Base);
                }
            };
            Disc(0,467.6f);
            if(Aspect==ot::game::RouteLamp::Red)Disc(2,389.f);
            else Disc(1,428.3f);
        }
    }
    // Prepare one hidden tile halfway through the current 500 m cell.
    // Spread the HISM submissions over successive updates, never touching the
    // active ring. Generation, gallery and density changes invalidate staging.
    if (!bGallery && (Line.down?HeadM-OriginM<=250.:HeadM-OriginM>=250.)) {
        const int32 Next=Line.down?MinCell-1:MaxCell+1;
        auto& Slot=TilePool[(Next%kTilePoolSlots+kTilePoolSlots)%kTilePoolSlots];
        if (Slot.AssignedCell!=Next || Slot.AssignedSession!=Session || Slot.bGalleryMode) {
            Slot.Visible=false;
            Slot.Root->SetVisibility(false,true);
            BuildTileSlot(Slot,Next,Sim,Bundle,false,true);
        } else if (Slot.NextChannel<kNumTileChannels) {
            SubmitChannels(Slot,2);
        }
    }
    PreviousGallery=Gallery;
    PreviousView=View;
    const auto& Consist=Sim.resolvedFormation().cars;
    // On the up side of Usui Pass two EF63 lead the train, driver included.
    if(Changed || S.speedMps>.01 || S.tick<LeadStopTick)LeadStopTick=S.speedMps>.01?UINT64_MAX:S.tick;
    Fleet.Lead=bGallery || Link || !Line.Branch.active()?ot::game::expansion::LeadEngines{}:
        ot::game::expansion::leadEngines(Line.Branch.kind(),S.pathM,S.callIndex,
            LeadStopTick==UINT64_MAX?-1.:double(S.tick-LeadStopTick)/60.);
    const double LeadM=Fleet.Lead.coupled && View<2?2.*ot::game::expansion::BankerPitch:0.;
    const double DriverM=JourneyM+(View==0?LeadM:0.);
    // Leaving Nihongi the train backs into the siding, then passes the station.
    Line.refugePhase=0;
    if(!bGallery && !Link && Line.Branch.refugeStop()>0. && S.phase!=ot::sim::RunPhase::Stopped &&
       S.callIndex<Sim.service().calls.size() && Sim.service().calls[S.callIndex].switchbackM>0.)
        Line.refugePhase=S.displayPathM==S.pathM && S.pathM!=Line.Branch.refugeStop()?2:1;
    const auto CabPose=Line.cab(DriverM,Consist.empty()?20.:Consist[0].lengthM);
    const FVector FrontCm=Cm(CabPose.p-Origin)+FVector(0,0,100.*Line.cabHeight(DriverM));
    const bool ShowOther=bGallery && Traffic.Inspect>=0;
    const auto& Metro=Line.Metro;
    const bool Tunnel=Line.Branch.at(HeadM) || Line.fukuiRoute() || Line.sotetsuRoute() || Line.coastal(HeadM) || Metro.corridor(HeadM) || Line.Gates.airportBore(HeadM) || Line.Gates.hill(HeadM)?Line.enclosed(HeadM):
        (!bGallery && IsTileTube(CurrentTileAsset));
    // The leading flakes are up to 28 m ahead of the cab. Stop the
    // entire local emitter before it reaches the roof, in either direction.
    IsTunnel=Tunnel || Line.enclosed(Line.location(DriverM+14.)) ||
        Line.enclosed(Line.location(DriverM+28.)) || Line.enclosed(Line.location(DriverM-4.));
    const bool Tozai=Line.Branch.at(HeadM) && (Line.Branch.kind()==ot::rail::BranchRoute::TozaiThrough ||
        Line.Branch.kind()==ot::rail::BranchRoute::ToyoThrough) && HeadM<27000.;
    if(FogComp)FogComp->SetVisibility(!(Tunnel && (Tozai || ot::weather::get(ActiveWeather).snow)));
    float Depth=Tunnel?1.f:0.f;
    if (Line.coastal(HeadM)) {
        const double M=Line.chainage(HeadM);
        if (const auto* T=ot::rail::bore(M))
            Depth=FMath::Clamp(float(std::min(M-T->a,T->b-M)/14.),0.f,1.f);
    }
    if(Metro.corridor(HeadM))Depth=float(Metro.darkness(HeadM));
    if(Line.Gates.airportBore(HeadM))
        Depth=float(ot::rail::Metropolitan::smooth((HeadM-Line.Gates.airport.mark+2000.)/75.));
    if(Line.Branch.at(HeadM) || Line.fukuiRoute() || Line.sotetsuRoute() || Line.Gates.hill(HeadM)){
        if(Line.regionalCovered(HeadM))Depth=float(Line.coverDepth(HeadM));
    }
    float Station=float(FMath::Max(Metro.light(HeadM),Line.Gates.light(HeadM)));
    if(Tozai && Tunnel)for(int k=0;k<Line.Branch.info->count;++k){
        const double Delta=HeadM-Line.Branch.mark(k);
        Station=FMath::Max(Station,float(ot::rail::Metropolitan::smooth(std::min(Delta+255.,65.-Delta)/50.)));
    }
    if(Line.sotetsuRoute()){
        const double Relative=HeadM-Line.yamatoM();
        Station=float(ot::rail::Metropolitan::smooth(std::min(Relative+249.,99.-Relative)/53.));
    }
    const double WeatherSeconds=bGallery?FPlatformTime::Seconds():double(S.tick)/60.;
    const auto Storm=ot::weather::stormAt(ActiveWeather,WeatherSeconds,Tunnel || bGallery);
    SetTunnelLight(Depth,Station,Storm.light);
    const bool RoutePreview=TitleCamera && bGallery && TitleShift>0.f && !Link && BoardCamera<0;
    Fleet.DetailPreview=RoutePreview;
    if(Link){
        // Engines for an up train come towards its cab, against the line.
        const bool Facing=Link->fromAhead();
        const FRotator Forward(float(Line.carPitch(JourneyM-10.))*(Facing?-1.f:1.f),float(CabPose.axis.degrees())+(Facing?180.f:0.f),0.f);
        const float OffsetIn=float(100.*Link->reach(Link->movingModel())),OffsetOut=float(100.*Link->reach(Link->waitingModel()));
        const auto Moving=FrontCm+Forward.RotateVector(FVector(OffsetIn-100.f*Link->motion.metres(),0,0));
        const auto Fixed=FrontCm+Forward.RotateVector(FVector(-OffsetOut,0,0));
        Fleet.PoseCoupling(Scene,Link->movingModel(),Moving,Forward,Throttle,Brake,float(Link->motion.kmh()),ActiveQuality.Shadows,Link->atOkayama() && Link->joinedCars()==14,Link->atOkayama());
        const auto FacingBack=(Forward.Quaternion()*FRotator(0,180,0).Quaternion()).Rotator();
        Waiting.PoseCoupling(Scene,Link->waitingModel(),Fixed,FacingBack,0.f,1.f,0.f,ActiveQuality.Shadows,Link->atOkayama());
#include "LinkGangway.inl"
        Fleet.MaskCab(!Link->selecting() && Link->view==ot::game::UnoCoupling::View::Front && !Link->cab);
        Waiting.SetEnvironment(ProbeLight,0.f,0.f);
    }else{
        Fleet.HideCoupling();Waiting.HideCoupling();LinkContact=false;Audio.EndCoupling();
        Fleet.Update(Sim,Generation,View,Gallery,ShowOther?FrontCm+FVector(0,-80000,0):FrontCm,Throttle,Brake,ActiveQuality.Shadows,Line,CabPose);
    }
    Platforms.Update(Sim,Line,Generation,HeadM,Cell,Origin,Fleet.DoorOpen);
    Fleet.SetEnvironment(FMath::Lerp(ProbeLight,FLinearColor(.83f,.89f,.955f),Station),
        ot::weather::get(ActiveWeather).wet*(1.f-Depth),Depth*(1.f-.65f*Station));
    const auto& GeoPath=Line.geography(Sim.resolvedPath());
    const ot::traffic::PassingPlan Plan(GeoPath,Sim.service().id,Line.down);
    const bool PrivateLine=Line.Branch.at(HeadM) || Sim.service().id.rfind("svc_so_",0)==0 || Sim.service().id.rfind("svc_hp_",0)==0;
    BranchSeenIndex=INDEX_NONE;
    RegionalSeen=0;
    ot::traffic::Encounter RegionalAudio;
    auto AudibleTrain=[&RegionalAudio](double DistanceM,double SpeedKmh,float TrainLength,int Tone){
        if(RegionalAudio.direction && FMath::Abs(RegionalAudio.distance)<FMath::Abs(float(DistanceM)))return;
        RegionalAudio.direction=1;
        RegionalAudio.distance=float(DistanceM);
        RegionalAudio.length=TrainLength;
        RegionalAudio.speed=float(SpeedKmh/3.6);
        RegionalAudio.tone=Tone;
    };
#include "HapiTraffic.inl"
#include "SotetsuTraffic.inl"
#include "BranchTraffic.inl"
#include "RoadTraffic.inl"
    auto Meet=(bGallery || PrivateLine)?ot::traffic::Encounter{}:Plan.oncoming(GeoPath,HeadM,S.tick,&Sim.resolvedPath(),&Sim.service());
    if (Traffic.Inspect>=0) Meet=ot::traffic::make(Traffic.Inspect,1,ShowOther?-10.f:Traffic.InspectM,22.5f);
    const auto& CityPlan=Plan.city;
    Traffic.Update(Meet,Line,Origin,HeadM,Tunnel);
    if(!Link){
        FVector FirstAnchor,SecondAnchor;
        if(Traffic.SunriseAnchors(FirstAnchor,SecondAnchor))
            ShowSunrisePassage(FirstAnchor,SecondAnchor,1.f);
        else HidePassage();
    }
    auto CityTrains=PrivateLine || bGallery || Traffic.Inspect>=0?ot::traffic::CityTraffic{}:
        ot::traffic::cityTraffic(CityPlan,HeadM,Sim.resolvedPath(),Sim.service(),S.tick,Line.down,
            Line.longKosugi && !Line.down?KosugiTime.advance(HeadM-CityPlan.kosugi,S.tick,Changed):-1.);
    const auto NgRoute=Line.Branch.kind();
    const double NgM=ot::game::expansion::fromUeno(NgRoute,Line.Branch.local(HeadM))-217200.;
    if(Generation!=NaganoSession || NgM<1050. || S.tick<NaganoStart){
        NaganoSession=Generation;NaganoStart=0;
    }
    if(!bGallery && Traffic.Inspect<0 && (NgRoute==ot::rail::BranchRoute::Myoko || NgRoute==ot::rail::BranchRoute::Shinetsu)
       && NgM>=1050. && NgM<3550. && ot::game::Disruption::variation(S.runId)%10!=0){
        if(!NaganoStart && NgM<1125.)NaganoStart=S.tick;
        if(NaganoStart){
            // Stand-in until Hokuriku-specific stock is available.
            const double Tail=855.+(S.tick-NaganoStart)*(33./60.);
            if(Tail<3240.){
                auto& Bullet=CityTrains.fast;
                Bullet=ot::traffic::make(ot::traffic::N700S,2,float(Tail-NgM),33.f);
                Bullet.nagano=true;
            }
        }
    }
    FastLine.Update(CityTrains.fast,Line,Origin,HeadM,Tunnel);
    CityLine.Update(CityTrains.local,Line,Origin,HeadM,Tunnel);
    CrossLine.Update(CityTrains.crossing,Line,Origin,HeadM,Tunnel);
    const auto Additional=PrivateLine || bGallery || Traffic.Inspect>=0?ot::traffic::Encounter{}:
        ot::traffic::KanagawaTraffic(GeoPath,Line.down).train(HeadM);
    CommuterLine.Update(Additional,Line,Origin,HeadM,Tunnel);
    for(const auto* Stream:{&Traffic,&FastLine,&CityLine,&CrossLine,&CommuterLine}) {
        AsyncReadyMs=FMath::Max(AsyncReadyMs,Stream->LastReadyMs);
        AssetWaits+=Stream->Awaited?1:0;
    }
    const auto& Other=RegionalAudio.direction?RegionalAudio:Nearby();
    if(Link) {
        const bool Contact=Link->ended() && Link->motion.gap==0;
        Audio.CouplingTick(*Link,Generation,Throttle,Brake,Contact && !LinkContact,Quiet);
        LinkContact=Contact;
    }else UpdateAudio(Sim,Generation,Throttle,Brake,View!=1,bGallery,Tunnel,HeadM,Storm.rumble,Other);
    if (SkyDomeComp) SkyDomeComp->SetRelativeLocation(FrontCm);
    UpdatePeak(FrontCm,DriverM,bGallery || Tunnel || Link!=nullptr);
    // The haze belongs to the ground around the train. Left at the first
    // station it buried a line that descends 600 m from Karuizawa.
    if(FogComp && FMath::Abs(FogComp->GetComponentLocation().Z-FrontCm.Z)>150.f)
        FogComp->SetWorldLocation(FVector(0,0,FrontCm.Z));

    const int Group=Gallery<0?-1:Gallery/3;
    if (PermanentWay) {
        // Use the same track-space datum as the meshes even while rebasing.
        const float Extent=bGallery?(Group==4?20.f:10.f):0.f;
        const float Length=bGallery && Fleet.PreviewCars?FMath::Max(20.f,Fleet.PreviewLengthM):bGallery?Extent*2.f:(Line.coastal(HeadM)?32.f:FMath::Min(240.f,float(S.totalLengthM)));
        const FVector Foot=TrackDatum+FrontCm+FVector(Extent*100.f,ShowOther?400.f:0.f,0)+
            (Link?Cm(CabPose.axis*(Link->fromAhead()?Link->length(Link->movingModel())+Link->motion.metres():Link->length(Link->waitingModel()))):Cm(CabPose.axis*(View==1?LeadM:0.)));
        PermanentWay->SetVectorParameterValue(TEXT("FrontCm"),FLinearColor(Foot.X,Foot.Y,Link?float(Link->length(Link->movingModel())+Link->length(Link->waitingModel())+Link->motion.metres()):Length));
        PermanentWay->SetVectorParameterValue(TEXT("Axis"),
            FLinearColor(float(CabPose.axis.x),float(CabPose.axis.y),ActiveQuality.Shadows?.62f:1.f));
    }
    const bool bDriver=(!bGallery && View==0) || Group==6;
    const bool bZoom=bDriver && Cab.mode==ot::game::CabMode::Zoom;
    const bool bClear=bDriver && Cab.mode==ot::game::CabMode::Clear;
    float Fov=84.f;
    const float Rz=FOTFleet::RailZ;
    // A raised express cab lifts the desk, the dials and the eye together.
    const float Raised=bGallery || Sim.resolvedFormation().cars.empty()?0.f:
        View==0 && Fleet.Lead.coupled?0.f:float(100.*ot::game::expansion::cabRise(ot::game::expansion::stock(Sim.resolvedFormation().cars.front().series)));
    const float Inward=bGallery || Sim.resolvedFormation().cars.empty()?0.f:
        float(100.*ot::game::expansion::cabSide(ot::game::expansion::stock(Sim.resolvedFormation().cars.front().series)));
    FVector Eye(-215.f,-82.f+Inward,265.5f+Raised+Rz), Aim=Eye+FVector(8000,0,-1518);
    if (bGallery && Group!=6) {
        Eye=FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),GalleryElevation);
        Aim=FVector(Group==0 && FMath::Abs(FMath::Cos(Angle))>.15f?565.f:Group==5?-565.f:0.f,0.f,215.f);
        Fov=Inspect?45.f:54.f;
    } else if (bDriver) {
        // Gangwayed fronts have small panes. The driver sits close behind
        // the glass there, so bring the eye forward and look less far down.
        if(!bGallery && !Sim.resolvedFormation().cars.empty()){
            using St=ot::data::TrainSeries;
            const auto Kind=Sim.resolvedFormation().cars.front().series;
            if(Fleet.Lead.coupled){
                // Behind the two small panes, far enough back to read the dials.
                Eye.X=-190.f;Aim=Eye+FVector(8000,0,-1400);
            }else if(Kind==St::Series115_Shonan || Kind==St::Series115_Nagano || Kind==St::Series115_Shinano ||
               Kind==St::Series113 || Kind==St::Series113_Shonan || Kind==St::Series113_Kansai || Kind==St::Series113_Okayama || Kind==St::Series115_Okayama || Kind==St::SeriesSR1 || Kind==St::SeriesET127){
                Eye.X=-172.f;Aim=Eye+FVector(8000,0,-1180);
            }
            if(!Fleet.Lead.coupled){
                const float Back=float(100.*ot::game::expansion::cabBack(ot::game::expansion::stock(Kind)));
                Eye.X-=Back;Aim.X-=Back;
            }
        }
        if (bClear) {Eye=FVector(24,-79.5f+Inward,264.f+Raised+Rz);Aim=Eye+FVector(8000,0,-355);Fov=74.f;}
        if (bZoom) {Fov=52.f;Aim=Eye+FVector(8000,0,-392);}
        if (Group==6) { Eye.X+=1000.f; Aim.X+=1000.f; }
    } else if (View==1) {
        const float T=FMath::Max(Depth,float(Metro.confined(HeadM)));
        Eye=FMath::Lerp(FVector(915.f,-723.f,382.f),FVector(865.f,-193.f,312.f),T);
        Aim=FMath::Lerp(FVector(-538.f,0,211.f),FVector(-223.f,0,226.f),T);
        Fov=58.f;
    }
    if ((!bGallery && View>=2) || Group>=7) {
        const bool Green=Group>=7 || (View>=3 && Fleet.HasUpper());
        const bool Upstairs=Group==7 || (!bGallery && View==3);
        const bool Flat=Group==9;
        const float Center=bGallery?0.f:100.f*(Green?Fleet.Green4M:-10.f);
        const float Height=!Green || Flat?257.f:Upstairs?339.f:151.f;
        Eye=FVector(Center-372.f,0.f,Height+Rz);
        Aim=Eye+FVector(830,Green?24.f:132.f,-78);
        Fov=80.f;
    }
    if (ShowOther) {
        Eye=FVector(-Radius*FMath::Cos(Angle),400.f+Radius*FMath::Sin(Angle),GalleryElevation);
        Aim=FVector(FMath::Cos(Angle)>.16f?-547.f:0.f,400.f,221.f);
        Fov=46.f;
    }
    // The hall looks at the other train from the far side: bring the sun along.
    if (SunLight && SunTurned!=(ShowOther && ShowShift>0.f)) {
        FRotator Sun=SunLight->GetComponentRotation();Sun.Yaw+=180.f;
        SunLight->SetWorldRotation(Sun);SunTurned=!SunTurned;
    }
    if (bGallery && ShowShift>0.f && Group<6) {
        // Aim along the car without a jump as the camera walks around it.
        if(ShowOther){
            // Walk around the other train the same way round as around ours.
            Eye.Y=400.f-Radius*FMath::Sin(Angle);Fov=54.f;
        }
        const float Along=Group>=1 && Group<=4?0.f:FMath::Cos(Angle)*(ShowOther?-547.f:565.f);
        Aim.X=Along;
        // Head on, the nose stands ten metres closer than the car's middle.
        const float Head=FMath::Pow(FMath::Cos(Angle),8.f);
        const float Reach=FMath::Lerp(Radius,FMath::Max(300.f,Radius-1000.f),Head);
        const FVector Beside=FVector::CrossProduct(FVector::UpVector,Aim-Eye).GetSafeNormal()*(Reach*ShowShift);
        Eye-=Beside;Aim-=Beside;
        // Along the train to the chosen car. Never stand inside its neighbours.
        const float Behind=100.f*(ShowOther?float(ot::traffic::carCentre(Traffic.Inspect,ShowCar)-ot::traffic::carCentre(Traffic.Inspect,0)):
            Fleet.PreviewCentres.IsValidIndex(ShowCar)?Fleet.PreviewCentres[ShowCar]:0.f);
        const float Way=ShowOther?1.f:-1.f; // the other train leaves the other way
        Eye.X+=Way*Behind;Aim.X+=Way*Behind;
        const float Rest=100.f*(ShowOther?float(ot::traffic::carCentre(Traffic.Inspect,ot::traffic::Types[Traffic.Inspect].count-1))+10.f:Fleet.PreviewLengthM);
        const float Reached=Way*Eye.X;
        if(Rest>0.f && Reached>-1060.f && Reached<Rest-940.f){
            const float Track=ShowOther?400.f:0.f,Away=Eye.Y-Track;
            if(FMath::Abs(Away)<430.f)Eye.Y=Track+(Away<0.f?-430.f:430.f);
        }
    }
    if (TitleCamera && bGallery) {
        Eye=FVector(2086.f,702.f,192.f);
        Aim=FVector(584.f-.423f*TitleShift,.906f*TitleShift,230.f);
        Fov=41.f;
        if(RoutePreview){
            const auto Frame=ot::game::DeparturePreview::frame(PreviewPractice,Fleet.PreviewRoofCm);
            Eye=FVector(Fleet.PreviewNoseCm+Frame.back,Frame.side,Frame.height);
            Aim=Eye+FRotator(-Frame.pitch,180.f+Frame.yaw,0.f).Vector()*2000.f;
            Fov=Frame.fov;
        }
    }
    if (BoardCamera>=0) {
        const float Nose=bGallery?1000.f:0.f;
        const float Level=Rz+309.f;
        Eye=FVector(Nose+755.f,0.f,Level);Aim=FVector(Nose-35.f,0.f,Level);Fov=21.f;
        if (BoardCamera==1) {
            Eye=FVector(Nose+1690.f,0.f,219.f);Aim=FVector(Nose-35.f,0.f,219.f);Fov=26.f;
        } else if (BoardCamera==2) {
            Eye=FVector(Nose+1450.f,465.f,141.f);Aim=FVector(Nose-45.f,0.f,216.f);Fov=31.f;
        } else if (BoardCamera==3) {
            Eye=FVector(Nose+560.f,-162.f,Rz+317.f);
            Aim=FVector(Nose-42.f,-105.f,Rz+318.f);Fov=15.f;
        } else if (BoardCamera==4) {
            const float X=Fleet.Series==0?-1368.5f:Fleet.Series==1?-1507.f:-1503.f;
            Eye=FVector(X,345.f,Rz+308.f);Aim=FVector(X,142.f,Rz+312.f);Fov=36.f;
        } else if (!bGallery && BoardCamera==5) {
            Eye=FVector(1440.f,0.f,Rz+197.f);
            Aim=FVector(-18.f,0.f,Rz+211.f);Fov=30.f;
        } else if (!bGallery && BoardCamera==6) {
            // Stay on the train side of the nearest catenary mast at Kozu.
            Eye=FVector(997.f,-338.f,Rz+209.f);
            Aim=FVector(-436.f,0.f,Rz+213.f);Fov=44.f;
        } else if (!bGallery && BoardCamera==7) {
            Eye=FVector(-467.f,-1014.f,Rz+338.f);
            Aim=FVector(-547.f,0.f,Rz+177.f);Fov=66.f;
        } else if (!bGallery && BoardCamera==8) {
            const float Tail=-100.f*float(S.totalLengthM);
            Eye=FVector(Tail-1220.f,-324.f,Rz+206.f);
            Aim=FVector(Tail+255.f,0.f,Rz+219.f);Fov=37.f;
        } else if (!bGallery && BoardCamera==9) {
            Eye=FVector(903.f,-796.f,Rz+1120.f);
            Aim=FVector(-1251.f,0.f,Rz+306.f);Fov=50.f;
        } else if (!bGallery && BoardCamera==10) {
            Eye=FVector(768.f,-268.f,Rz+222.f);
            Aim=FVector(-303.f,0.f,Rz+212.f);Fov=54.f;
        } else if (!bGallery && BoardCamera==11) {
            Eye=FVector(-594.f,-729.f,Rz+263.f);
            Aim=FVector(-584.f,0.f,Rz+177.f);Fov=81.f;
        } else if (!bGallery && BoardCamera==12) {
            const float Tail=-100.f*float(S.totalLengthM);
            Eye=FVector(Tail-1050.f,0.f,Rz+212.f);
            Aim=FVector(Tail+49.f,0.f,Rz+214.f);Fov=42.f;
        } else if (!bGallery && BoardCamera>=13 && BoardCamera<=20) {
            // Matched elevations. Look along Y without pitching towards the
            // train. The rear cab faces away, so its driving side is +Y.
            const float Tail=-100.f*float(S.totalLengthM);
            const bool Full=BoardCamera==14 || BoardCamera==16 || BoardCamera==20;
            const bool Right=BoardCamera==15 || BoardCamera==16 || BoardCamera==17 || BoardCamera==19;
            const float Cx=BoardCamera==20?-3000.f:BoardCamera==19?-1810.f:
                BoardCamera>=17?Tail+292.f:Full?-1000.f:-292.f;
            const float Height=Rz+(Full?206.f:198.f);
            Eye=FVector(Cx,(Right?1.f:-1.f)*(Full?1132.f:792.f),Height);
            Aim=FVector(Cx,0.f,Height);Fov=Full?96.f:57.f;
        }
    }
    if (bGallery && BoardCamera>=21 && BoardCamera<=24 && Fleet.ReviewRow>=0) {
        // Keep the coupler datum fixed for head-on, three-quarter and cab
        // side views. Only the full broadside follows first-car length.
        const float X=Fleet.ReviewHalfCm;
        const float Z=Rz+202.f;
        if(Fleet.ReviewScenery){
            // The mesh bounds, not a train length, frame the isolated preview.
            Aim=Fleet.ReviewCenter+FVector(0.f,0.f,Rz);
            const float Distance=5.f*FMath::Max(100.f,Fleet.ReviewRadius);
            const FVector Angles[]={FVector(1,0,.20f),FVector(1,-1,.45f),
                FVector(0,-1,.25f),FVector(-1,1,.55f)};
            Eye=Aim+Angles[BoardCamera-21].GetSafeNormal()*Distance;
            Fov=45.f;
        }else if(BoardCamera==21){
            Eye=FVector(X+1460.f,0.f,Z);Aim=FVector(X,0.f,Z);Fov=29.f;
        }else if(BoardCamera==22){
            Eye=FVector(X+968.f,-792.f,Z+54.f);Aim=FVector(X-364.f,0.f,Z);Fov=41.f;
        }else if(BoardCamera==23){
            Eye=FVector(X-301.f,-934.f,Z);Aim=FVector(X-301.f,0.f,Z);Fov=51.f;
        }else{
            Eye=FVector(0.f,-X*1.919f,Z);Aim=FVector(0.f,0.f,Z);Fov=61.f;
        }
    }
    if (!bGallery && BoardCamera==40) {
        Eye=LensEye;Aim=LensAim;Fov=50.f;
    }
    if (!bGallery && GateCamera>=0) {
        // Non-scoring inspection cameras, positioned on the active platform.
        Eye=FVector(354.f,443.f,301.f);Aim=FVector(-629.f,137.f,224.f);Fov=61.f;
        if(GateCamera==1) {
            Eye=FVector(-2436.f,738.f,316.f);Aim=FVector(-3014.f,151.f,228.f);Fov=83.f;
        } else if(GateCamera==2) {
            Eye=FVector(-690.f,477.f,286.f);Aim=FVector(-1110.f,154.f,222.f);Fov=65.f;
        }
    }
    if (!bGallery && PlantCamera>=0) {
        struct FPlantView {FVector Eye,Aim;float Fov;};
        static const FPlantView Views[]={
            {{112.f,169.f,42.f},{319.f,298.f,17.f},56.f},
            {{123.f,219.f,68.f},{395.f,536.f,61.f},61.f},
            {{125.f,-157.f,103.f},{589.f,-465.f,168.f},62.f},
            {{135.f,13.f,245.f},{1581.f,-721.f,512.f},58.f},
            {{94.f,-79.f,273.f},{2512.f,84.f,611.f},50.f},
            {{68.f,-65.f,279.f},{2751.f,-263.f,247.f},63.f}
        };
        const auto& V=Views[FMath::Clamp(PlantCamera,0,int32(UE_ARRAY_COUNT(Views))-1)];
        Eye=V.Eye; Aim=V.Aim; Fov=V.Fov;
    }
    if (!bGallery && MeetCameraM>0.f) {
        // Non-scoring camera looking down the adjacent running line.
        Eye=FVector(58.f,-104.f,Rz+236.f);
        const float OffsetM=Line.Branch.at(HeadM)?float(Line.Branch.opposite(HeadM+MeetCameraM)):3.82f;
        Aim=FVector(100.f*MeetCameraM+430.f,100.f*OffsetM,Rz+207.f);
        Fov=42.f;
    }
#include "UnoLinkCamera.inl"
    FRotator Facing=(Aim-Eye).Rotation();
    if (bDriver) Facing.Yaw+=Cab.yaw;
    if (bDriver || (!bGallery && View>=2)) {
        Facing.Roll+=Fleet.Roll*.69f;
        Eye.Z+=Fleet.Bounce*.69f;
    }
    auto* Lens=Camera->GetCameraComponent();
    Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;
    Lens->PostProcessSettings.MotionBlurAmount=0.f;
    // Preserve neutral paint and backlit instruments under a warmer key.
    auto& Grade=Lens->PostProcessSettings;
    // Stay relative to the neutral bias of the engine for a fixed range.
    static const auto* Neutral=IConsoleManager::Get().FindTConsoleVariableDataFloat(TEXT("r.DefaultFeature.AutoExposure.Bias"));
    const float Stops=Eye4Hdr.update(ot::present::EyeAdaptation::target(Depth,Station,ActiveTime==EOTTimeOfDay::Night,
            Metro.corridor(HeadM) || Line.Gates.airportBore(HeadM)),
        JourneyM,bGallery?FPlatformTime::Seconds():double(S.tick)/60.);
    Grade.bOverride_AutoExposureBias=true;
    Grade.AutoExposureBias=(Neutral?Neutral->GetValueOnGameThread():1.f)+(bGallery?0.f:Stops);
    Grade.bOverride_ColorContrast=true;
    Grade.ColorContrast=FVector4(1.f,1.f,1.f,FMath::Lerp(1.075f,1.015f,Depth));
    Grade.bOverride_ColorSaturation=true;
    Grade.ColorSaturation=FVector4(1.f,1.f,1.f,ot::weather::get(ActiveWeather).open?.97f:.80f);
    // Cinematic split tone: teal shade, amber light, neutral paint between.
    // All of this is baked in the tonemapper's lookup, so it costs no GPU time.
    const bool Dark=ActiveTime==EOTTimeOfDay::Night;
    Grade.bOverride_ColorGainShadows=true;
    Grade.ColorGainShadows=Dark?FVector4(.88f,1.02f,1.10f,1.f):FVector4(.98f,1.f,1.015f,1.f);
    Grade.bOverride_ColorGainHighlights=true;
    Grade.ColorGainHighlights=Dark?FVector4(1.07f,1.f,.90f,1.f):FVector4(1.045f,1.f,.935f,1.f);
    Grade.bOverride_FilmSlope=true;Grade.FilmSlope=.91f;
    Grade.bOverride_FilmToe=true;Grade.FilmToe=.60f;
    Grade.bOverride_FilmShoulder=true;Grade.FilmShoulder=.29f;
    Grade.bOverride_GrainIntensity=true;Grade.GrainIntensity=bGallery?.09f:.022f;
    // Radius in world units keeps the scale of contact shade independent of FOV.
    const bool PreviewShade=RoutePreview && (ActiveQuality.Preset==EOTQualityPreset::High ||
                                              ActiveQuality.Preset==EOTQualityPreset::Ultra);
    const bool LocalShade=PreviewShade || (!bGallery && ActiveQuality.Preset!=EOTQualityPreset::Low);
    Grade.bOverride_AmbientOcclusionIntensity=LocalShade;
    Grade.bOverride_AmbientOcclusionRadius=LocalShade;
    Grade.bOverride_AmbientOcclusionRadiusInWS=LocalShade;
    Grade.AmbientOcclusionRadiusInWS=true;
    Grade.AmbientOcclusionRadius=PreviewShade?45.f:115.f;
    Grade.AmbientOcclusionIntensity=FMath::Lerp(Dark?.50f:.78f,.40f,Depth);
    Grade.bOverride_BloomThreshold=true;Grade.BloomThreshold=.85f;
    Grade.bOverride_VignetteIntensity=true;
    Grade.VignetteIntensity=RoutePreview?.10f:bDriver?.28f:.40f;
    Grade.bOverride_BloomIntensity=true;
    Grade.BloomIntensity=RoutePreview?.22f:Dark?.72f:.38f;
    Lens->SetFieldOfView(Fov);
    // Interior sight lines stay rigidly attached to the occupied car.
    auto ViewPose=CabPose;
    double ViewZ=Line.cabHeight(DriverM),ViewPitch=Line.carPitch(DriverM-10.);
    if(View==1 && LeadM>0.){
        ViewPose=Line.cab(JourneyM+LeadM);
        ViewZ=Line.cabHeight(JourneyM+LeadM);
        ViewPitch=Line.carPitch(JourneyM+LeadM-10.);
    }
    if (!bGallery && View>=2) {
        const double Centre=View>=3 && Fleet.HasUpper()?Fleet.Green4M:-10.;
        ViewPose=Line.car(JourneyM+Centre);
        ViewZ=Line.carHeight(JourneyM+Centre);
        ViewPitch=Line.carPitch(JourneyM+Centre);
        Eye.X-=float(Centre*100.);
    }
    const bool Reversed=Link && Link->fromAhead();
    const FRotator Bearing(float(ViewPitch)*(Reversed?-1.f:1.f),float(ViewPose.axis.degrees())+(Reversed?180.f:0.f),0);
    Facing=(Bearing.Quaternion()*Facing.Quaternion()).Rotator();
    Camera->SetActorLocationAndRotation(TrackDatum+Cm(ViewPose.p-Origin)+FVector(0,0,100.*ViewZ)+Bearing.RotateVector(Eye),Facing);
    UpdatePrecipitation(FrontCm,float(CabPose.axis.degrees()),WeatherSeconds,JourneyM);
}
