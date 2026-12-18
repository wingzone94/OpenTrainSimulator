#include "OTWorld.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <cmath>

namespace {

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

FOTGraphicsSettings FOTGraphicsSettings::FromPreset(EOTQualityPreset P) {
    FOTGraphicsSettings S;
    S.Preset = P;
    S.Resolution = P==EOTQualityPreset::Low?0:P==EOTQualityPreset::Ultra?3:2;
    S.Reflections = int(P)>=2?2:1;
    switch (P) {
    case EOTQualityPreset::Low:
        S.ViewDistanceTiles = 2;
        S.Shadows = false;
        S.AntiAliasing = 1; // FXAA
        S.TextureQuality = 1;
        S.ScreenPercentage = 100;
        S.RainDrops = true;
        S.Foliage = true;
        break;
    case EOTQualityPreset::Medium:
        S.ViewDistanceTiles = 3;
        S.Shadows = false;
        S.AntiAliasing = 2; // TAA
        S.TextureQuality = 2;
        S.ScreenPercentage = 100;
        S.RainDrops = true;
        S.Foliage = true;
        break;
    case EOTQualityPreset::High:
        S.ViewDistanceTiles = 4;
        S.Shadows = true;
        S.AntiAliasing = 2;
        S.TextureQuality = 3;
        S.ScreenPercentage = 100;
        S.RainDrops = true;
        S.Foliage = true;
        break;
    case EOTQualityPreset::Ultra:
        S.ViewDistanceTiles = 4;
        S.Shadows = true;
        S.AntiAliasing = 2;
        S.TextureQuality = 3;
        S.ScreenPercentage = 100;
        S.RainDrops = true;
        S.Foliage = true;
        break;
    }
    return S;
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

void FOTWorld::Init(UWorld* World) {
    Scene = World->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Scene);
    Scene->SetRootComponent(Root);
    Root->RegisterComponent();

    SunLight = NewObject<UDirectionalLightComponent>(Scene);
    SunLight->SetWorldRotation(FRotator(-44.f, 28.f, 0.f));
    SunLight->SetCastShadows(false);
    SunLight->SetIntensity(3.8f);
    SunLight->RegisterComponent();

    FillLight = NewObject<UDirectionalLightComponent>(Scene);
    FillLight->SetWorldRotation(FRotator(-26.f, -145.f, 0.f));
    FillLight->SetCastShadows(false);
    FillLight->SetIntensity(1.4f);
    FillLight->RegisterComponent();

    SkyLight = NewObject<USkyLightComponent>(Scene);
    SkyLight->SourceType = SLS_CapturedScene;
    SkyLight->bLowerHemisphereIsBlack = false;
    SkyLight->LowerHemisphereColor = FLinearColor(0.14f, 0.16f, 0.18f);
    SkyLight->SetIntensity(1.15f);
    SkyLight->SetLightColor(FLinearColor(0.76f, 0.86f, 1.0f));
    SkyLight->RegisterComponent();

    FogComp = NewObject<UExponentialHeightFogComponent>(Scene);
    FogComp->SetFogDensity(0.010f);
    FogComp->SetFogInscatteringColor(FLinearColor(0.46f, 0.67f, 0.88f));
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
    Materials[MatGround]       = CreatePbrMat(Scene, TEXT("TerrainGrass"),   FLinearColor(0.85f, 0.90f, 0.80f), 120.f, 160.f, 1.0f, 0.0f);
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
    Materials[MatGlass]        = CreatePbrMat(Scene, TEXT("StainlessBody"),  FLinearColor(0.08f, 0.14f, 0.20f), 1.0f, 1.0f, 0.35f, 0.35f);
    Materials[MatSeat]         = CreatePbrMat(Scene, TEXT("Concrete"),       FLinearColor::FromSRGBColor({44, 96, 128}),   2.f, 2.f, 1.15f, 0.0f);
    Materials[MatCabPanel]     = CreatePbrMat(Scene, TEXT("CabPanel"),       FLinearColor::White, 1.0f, 1.0f, 1.0f, 0.3f, FLinearColor(0.95f, 0.98f, 1.0f), 0.18f);
    Materials[MatEmissiveWarm] = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(1.0f, 0.92f, 0.72f), 1.f, 1.f, 0.5f, 0.0f, FLinearColor(1.0f, 0.88f, 0.62f), 2.8f);
    Materials[MatEmissiveGreen]= CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(0.18f, 0.88f, 0.38f), 1.f, 1.f, 0.4f, 0.0f, FLinearColor(0.16f, 0.95f, 0.40f), 2.4f);
    Materials[MatEmissiveRed]  = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor(0.88f, 0.20f, 0.16f), 1.f, 1.f, 0.4f, 0.0f, FLinearColor(0.95f, 0.20f, 0.15f), 2.2f);
    Materials[MatSkyDome]      = CreatePbrMat(Scene, TEXT("PaintedBody"),    FLinearColor::Black,              1.f, 1.f, 1.0f, 0.0f, FLinearColor(0.46f, 0.67f, 0.88f), 1.0f);

    if (auto* Sky=FOTFleet::Load(TEXT("Sky"))) {
        SkyDomeComp=NewObject<UStaticMeshComponent>(Scene);
        SkyDomeComp->SetupAttachment(Root);
        SkyDomeComp->SetStaticMesh(Sky);
        SkyDomeComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SkyDomeComp->SetCastShadow(false);
        SkyDomeComp->SetRelativeScale3D(FVector(31.f));
        SkyMaterial=SkyDomeComp->CreateDynamicMaterialInstance(0);
        SkyDomeComp->RegisterComponent();
    }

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

    // Setup Tile Pool slots (6 slots x 19 channels)
    const EMeshSlot TileMeshMap[kNumTileChannels] = {
        MeshCube,       // TC_Ground
        MeshBallast,    // TC_Ballast
        MeshRail,       // TC_Rail
        MeshSleeper,    // TC_Sleeper
        MeshCube,       // TC_Steel
        MeshCube,       // TC_Concrete
        MeshCube,       // TC_Tactile
        MeshCanopy,     // TC_Canopy
        MeshCube,       // TC_White
        MeshCube,       // TC_BlueSign
        MeshTunnelArch, // TC_TunnelArch
        MeshHouse,      // TC_House
        MeshCube,       // TC_Tower
        MeshHill,       // TC_Hill
        MeshTree,       // TC_Tree
        MeshCube,       // TC_LampWarm
        MeshCube,       // TC_SignalGreen
        MeshCube,       // TC_StopRed
        MeshCalib1m     // TC_Calib1m
    };
    const EMatSlot TileMatMap[kNumTileChannels] = {
        MatGround, MatBallast, MatRail, MatSleeper, MatSteelDark, MatConcrete,
        MatTactile, MatRoof, MatWhiteBand, MatBlueBand, MatTunnel, MatHouseWall,
        MatBuilding, MatHill, MatFoliage, MatEmissiveWarm, MatEmissiveGreen,
        MatEmissiveRed, MatTactile
    };

    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].AssignedCell = -999999;
        TilePool[s].AssignedSession = 0;
        TilePool[s].Channels.Reserve(kNumTileChannels);
        for (int c = 0; c < kNumTileChannels; ++c) {
            TilePool[s].Channels.Add(MakeISM(TileMeshMap[c], TileMatMap[c]));
        }
    }

    Fleet.Init(Scene);
    RainBatch = MakeISM(MeshCube, MatWhiteBand);

    ApplyEnvironment(EOTTimeOfDay::Day, EOTWeather::Clear);
    ApplyQuality(FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low));
}

void FOTWorld::Close() {
    if (Scene) Scene->Destroy();
    Scene = nullptr;
    SunLight = nullptr;
    FillLight = nullptr;
    SkyLight = nullptr;
    FogComp = nullptr;
    SkyDomeComp = nullptr;
    RainBatch = nullptr;
    SkyMaterial=nullptr;
    Fleet.Close();
    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].Channels.Empty();
        TilePool[s].AssignedCell = -999999;
    }
}

void FOTWorld::ApplyEnvironment(EOTTimeOfDay Time, EOTWeather Weather) {
    ActiveTime = Time;
    ActiveWeather = Weather;
    if (!SunLight || !FillLight || !FogComp) return;

    FRotator SunRot(-44.f, 28.f, 0.f);
    FLinearColor SunCol(1.0f, 0.97f, 0.92f);
    float SunInt = 3.8f;
    FLinearColor FillCol(0.72f, 0.84f, 1.0f);
    float FillInt = 1.4f;
    FLinearColor SkyCol(0.76f, 0.86f, 1.0f);
    float SkyInt = 1.15f;
    FLinearColor FogCol(0.46f, 0.67f, 0.88f);
    float FogDens = 0.0095f;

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

    if (Weather == EOTWeather::Cloudy) {
        SunInt *= 0.55f;
        FillInt *= 0.85f;
        SkyInt *= 0.85f;
        FogCol = FMath::Lerp(FogCol, FLinearColor(0.52f, 0.56f, 0.60f), 0.55f);
        FogDens *= 1.45f;
    } else if (Weather == EOTWeather::Rain) {
        SunInt *= 0.38f;
        FillInt *= 0.72f;
        SkyInt *= 0.70f;
        FogCol = FMath::Lerp(FogCol, FLinearColor(0.30f, 0.36f, 0.42f), 0.65f);
        FogDens *= 2.15f;
    }

    SunLight->SetWorldRotation(SunRot);
    SunLight->SetLightColor(SunCol);
    SunLight->SetIntensity(SunInt);
    FillLight->SetLightColor(FillCol);
    FillLight->SetIntensity(FillInt);
    if (SkyMaterial) {
        FString Id=Weather!=EOTWeather::Clear?TEXT("SkyOvercast"):
            Time==EOTTimeOfDay::Evening || Time==EOTTimeOfDay::Morning?TEXT("SkySunset"):TEXT("SkyClear");
        if (auto* Tex=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/OT/Textures/T_OT_%s.T_OT_%s"),*Id,*Id)))
            SkyMaterial->SetTextureParameterValue(TEXT("Sky"),Tex);
        auto Tint=Time==EOTTimeOfDay::Night?FLinearColor(.012f,.02f,.046f):
            Time==EOTTimeOfDay::Morning?FLinearColor(.78f,.843f,1.029f):
            Time==EOTTimeOfDay::Evening?FLinearColor(1.01f,.623f,.487f):FLinearColor(1.05f,1.06f,1.07f);
        if (Weather==EOTWeather::Rain) Tint*=.54f;
        SkyMaterial->SetVectorParameterValue(TEXT("Tint"),Tint);
    }
    if (SkyLight) {
        SkyLight->SetLightColor(SkyCol);
        SkyLight->SetIntensity(SkyInt);
        SkyLight->RecaptureSky();
    }
    FogComp->SetFogInscatteringColor(FogCol);
    FogComp->SetFogDensity(FogDens);

    // PBR Wetness modulation in Rain (clamped roughness >= 0.18 inside M_OT_PBR_Master)
    const float Wet = (Weather == EOTWeather::Rain) ? 0.85f : 0.0f;
    for (EMatSlot M : {MatBallast, MatRail, MatSleeper, MatConcrete, MatTactile, MatRoof, MatGround, MatHouseWall}) {
        if (Materials[M]) Materials[M]->SetScalarParameterValue(TEXT("Wetness"), Wet);
    }

    // Dynamic Emissive boost at Evening / Night for lamps, cab panel, and urban windows
    const bool bDark = (Time == EOTTimeOfDay::Evening || Time == EOTTimeOfDay::Night);
    if (Materials[MatEmissiveWarm]) Materials[MatEmissiveWarm]->SetScalarParameterValue(TEXT("EmissiveStrength"), bDark ? 6.5f : 2.2f);
    if (Materials[MatCabPanel]) Materials[MatCabPanel]->SetScalarParameterValue(TEXT("EmissiveStrength"), bDark ? 0.65f : 0.18f);
    if (Materials[MatBuilding]) {
        Materials[MatBuilding]->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(0.95f, 0.82f, 0.55f));
        Materials[MatBuilding]->SetScalarParameterValue(TEXT("EmissiveStrength"), Time == EOTTimeOfDay::Night ? 0.22f : (Time == EOTTimeOfDay::Evening ? 0.08f : 0.0f));
    }

    if (RainBatch && Weather != EOTWeather::Rain) {
        RainBatch->ClearInstances();
    }
}

void FOTWorld::ApplyQuality(const FOTGraphicsSettings& Settings) {
    ActiveQuality = Settings;
    if (SunLight) {
        SunLight->SetCastShadows(Settings.Shadows);
    }
    SetCVarInt(TEXT("r.DefaultFeature.AntiAliasing"), FMath::Clamp(Settings.AntiAliasing, 0, 2));
    SetCVarInt(TEXT("sg.TextureQuality"), FMath::Clamp(Settings.TextureQuality, 0, 3));
    SetCVarInt(TEXT("r.ScreenPercentage"), FMath::Clamp(Settings.ScreenPercentage, 50, 100));
    SetCVarInt(TEXT("r.VSync"), Settings.VSync ? 1 : 0);
    SetCVarFloat(TEXT("t.MaxFPS"), static_cast<float>(Settings.MaxFps));
    SetCVarInt(TEXT("r.ReflectionEnvironment"), Settings.Reflections>0?1:0);
    SetCVarInt(TEXT("r.SSR.Quality"), Settings.Reflections==2?3:0);
    SetCVarInt(TEXT("r.Shadow.MaxResolution"), Settings.Preset==EOTQualityPreset::Ultra?2048:1024);
    SetCVarFloat(TEXT("r.StaticMeshLODDistanceScale"), Settings.Preset==EOTQualityPreset::Low?1.15f:
                 Settings.Preset==EOTQualityPreset::Ultra?.54f:Settings.Preset==EOTQualityPreset::High?.79f:1.f);
    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].AssignedCell = -999999;
    }
}

void FOTWorld::AddInst(TArray<UInstancedStaticMeshComponent*>& Target, int32 Channel, FVector CenterM, FVector Scale, FRotator Rot) {
    if (Channel < 0 || Channel >= Target.Num() || !Target[Channel]) return;
    Target[Channel]->AddInstance(FTransform(Rot, CenterM * 100.f, Scale));
}

FString FOTWorld::ResolveTileAssetId(int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle) const {
    if (!Bundle || Cell < 0) return TEXT("zone_approach_ext");
    const double SampleM = static_cast<double>(Cell) * 500.0 + 1.0;
    const auto& RP = Sim.resolvedPath();
    if (RP.cumulativeM.size() < 2) return TEXT("zone_generic");

    for (size_t e = 0; e < RP.edgeIds.size(); ++e) {
        const double EStart = RP.cumulativeM[e];
        const double EEnd = RP.cumulativeM[e + 1];
        if (SampleM >= EStart && SampleM < EEnd) {
            const std::string& EdgeId = RP.edgeIds[e];
            const size_t LocalTileIdx = static_cast<size_t>(std::floor((SampleM - EStart) / 500.0));
            for (const auto& Edge : Bundle->edges) {
                if (Edge.id == EdgeId && LocalTileIdx < Edge.tileIds.size()) {
                    const std::string& Tid = Edge.tileIds[LocalTileIdx];
                    for (const auto& T : Bundle->tiles) {
                        if (T.id == Tid && !T.assetId.empty()) {
                            return UTF8_TO_TCHAR(T.assetId.c_str());
                        }
                    }
                }
            }
        }
    }
    return TEXT("zone_tail_ext");
}

void FOTWorld::BuildTileSlot(FTileSlot& Slot, int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle, bool bGallery) {
    const double StartSec = FPlatformTime::Seconds();
    for (auto* Comp : Slot.Channels) {
        if (Comp) Comp->ClearInstances();
    }

    const double TileStartM = static_cast<double>(Cell) * 500.0;
    auto& B = Slot.Channels;

    // Ground plane (500m x 760m, PBR grass/earth texture)
    AddInst(B, TC_Ground, {250.f, 0.f, -0.78f}, {502.f, 760.f, 1.0f});

    // Double track: 50 x 10m trapezoidal ballast beds + 50 x 10m true I-profile steel rails + beveled sleepers
    for (float Y : {0.f, 4.f}) {
        for (int s = 0; s < 50; ++s) {
            const float CX = s * 10.f + 5.f;
            AddInst(B, TC_Ballast, {CX, Y, 0.0f}, {1.0f, 1.0f, 1.0f});
            for (float Side : {-0.566f, 0.566f}) {
                AddInst(B, TC_Rail, {CX, Y + Side, 0.08f}, {1.0f, 1.0f, 1.0f});
            }
        }
        // Sleepers every 0.80m (625 per 500m tile)
        for (int i = 0; i < 625; ++i) {
            AddInst(B, TC_Sleeper, {i * 0.80f + 0.4f, Y, 0.0f}, {1.0f, 1.0f, 1.0f});
        }
        // Overhead contact + messenger wires
        AddInst(B, TC_Steel, {250.f, Y, 5.28f}, {500.5f, 0.03f, 0.03f});
        AddInst(B, TC_Steel, {250.f, Y, 5.98f}, {500.5f, 0.025f, 0.025f});
    }

    // Gallery mode: open inspection depot + exact 1.00 m calibration block beside track!
    if (bGallery) {
        for (int x = 25; x < 500; x += 50) {
            AddInst(B, TC_Steel, {float(x), 7.6f, 3.6f}, {0.18f, 0.18f, 7.2f});
            AddInst(B, TC_Steel, {float(x), 3.4f, 6.25f}, {0.12f, 8.8f, 0.12f});
        }
        if (Cell == 0) {
            // 1.00 m (100 cm) scale verification reference block at (X=12.5m, Y=-3.2m, Z=0)
            if (!Inspect) AddInst(B, TC_Calib1m, {12.5f, -3.2f, 0.0f}, {1.0f, 1.0f, 1.0f});
        }
        Slot.AssignedCell = Cell;
        Slot.AssignedSession = Session;
        Slot.bGalleryMode = true;
        return;
    }

    // Resolve exact tile assetId from 330-tile network (prevents cross-branch scenery mixing!)
    const FString TileAsset = ResolveTileAssetId(Cell, Sim, Bundle);
    const bool bTunnel = TileAsset.Contains(TEXT("tunnel"));
    const bool bUrban = TileAsset.Contains(TEXT("urban")) || TileAsset.Contains(TEXT("tokyo")) || TileAsset.Contains(TEXT("yokohama")) || TileAsset.Contains(TEXT("industrial"));
    const bool bHills = TileAsset.Contains(TEXT("hills")) || TileAsset.Contains(TEXT("valley")) || TileAsset.Contains(TEXT("slice_")) || TileAsset.Contains(TEXT("coast")) || TileAsset.Contains(TEXT("rural"));

    // Catenary masts & insulators every 50m
    for (int x = 0; x < 500; x += 50) {
        AddInst(B, TC_Steel, {float(x), 6.7f, 3.6f}, {0.18f, 0.18f, 7.2f});
        AddInst(B, TC_Steel, {float(x), 3.0f, 6.2f}, {0.11f, 8.0f, 0.11f});
        AddInst(B, TC_White, {float(x), 0.0f, 5.95f}, {0.10f, 0.10f, 0.25f});
        AddInst(B, TC_White, {float(x), 4.0f, 5.95f}, {0.10f, 0.10f, 0.25f});
    }

    if (bTunnel) {
        // 20 x 25m curved concrete horseshoe tunnel arch segments + warm tunnel lights
        for (int t = 0; t < 20; ++t) {
            const float TX = t * 25.f + 12.5f;
            AddInst(B, TC_TunnelArch, {TX, 0.f, 0.f}, {1.0f, 1.0f, 1.0f});
            AddInst(B, TC_LampWarm, {TX, -2.9f, 4.35f}, {1.8f, 0.16f, 0.18f});
            AddInst(B, TC_LampWarm, {TX, 6.9f, 4.35f}, {1.8f, 0.16f, 0.18f});
        }
    } else {
        for (int x = 0; x < 500; x += 50) {
            const int Seed = FMath::Abs(Cell * 17 + x / 50 * 31 + 11);
            if (bUrban) {
                const float H1 = 16.f + float((Seed * 19) % 42);
                const float H2 = 12.f + float((Seed * 23) % 30);
                AddInst(B, TC_Tower, {float(x) + 14.f, 22.f + float(Seed % 16), H1 * 0.5f}, {18.f, 16.f, H1});
                AddInst(B, TC_Tower, {float(x) + 26.f, -24.f - float(Seed % 18), H2 * 0.5f}, {16.f, 15.f, H2});
            } else {
                // Japanese pitched-roof residential houses + multi-tier trees + distant sloped mountain ridges
                const float ScaleH = 0.85f + 0.35f * float(Seed % 3);
                AddInst(B, TC_House, {float(x) + 16.f, 20.f + float(Seed % 18), -0.25f}, {ScaleH, ScaleH, ScaleH}, FRotator(0.f, (Seed % 2) ? 0.f : 90.f, 0.f));
                if (Seed % 2 == 0) {
                    AddInst(B, TC_House, {float(x) + 32.f, -21.f - float(Seed % 14), -0.25f}, {0.9f, 0.9f, 0.9f});
                }
                if (ActiveQuality.Foliage) {
                    const float TreeS = 0.85f + 0.35f * float(Seed % 3);
                    AddInst(B, TC_Tree, {float(x) + 8.f, -15.f - float(Seed % 12), -0.25f}, {TreeS, TreeS, TreeS});
                    AddInst(B, TC_Tree, {float(x) + 36.f, 15.f + float(Seed % 10), -0.25f}, {TreeS * 0.9f, TreeS * 0.9f, TreeS * 0.9f});
                }
                if (bHills && x % 100 == 0) {
                    const float HillS = 0.8f + 0.4f * float(Seed % 3);
                    AddInst(B, TC_Hill, {float(x) + 50.f, -92.f, -0.5f}, {1.2f, 1.0f, HillS});
                    AddInst(B, TC_Hill, {float(x) + 50.f, 108.f, -0.5f}, {1.2f, 1.0f, HillS * 0.9f});
                }
            }
        }
    }

    // Wayside block signal at start of each 500m tile
    AddInst(B, TC_Steel, {2.f, -2.15f, 2.2f}, {0.10f, 0.10f, 4.4f});
    AddInst(B, TC_Steel, {2.f, -2.15f, 4.1f}, {0.42f, 0.52f, 1.15f});
    AddInst(B, TC_SignalGreen, {1.76f, -2.15f, 4.35f}, {0.10f, 0.28f, 0.28f});

    // Station platforms owned by this 500m tile (V-shaped butterfly canopy + tactile paving + warm lamps)
    for (const auto& Call : Sim.service().calls) {
        const double StopM = Sim.resolvedPath().cumulativeM[static_cast<size_t>(Call.vertex)];
        const double RelStop = StopM - TileStartM;
        if (RelStop < 0.0 || RelStop >= 500.0) continue;
        const float X = static_cast<float>(RelStop);
        AddInst(B, TC_Concrete, {X - 140.f, -5.0f, 0.60f}, {320.f, 6.0f, 1.20f});
        AddInst(B, TC_Tactile, {X - 140.f, -2.42f, 1.22f}, {320.f, 0.36f, 0.05f});
        // 15 x 20m V-shaped butterfly platform canopy segments
        for (int p = 0; p < 15; ++p) {
            const float PX = X - 10.f - float(p) * 20.f;
            AddInst(B, TC_Canopy, {PX, -5.0f, 4.78f}, {1.0f, 1.0f, 1.0f});
            AddInst(B, TC_White, {PX, -5.0f, 2.95f}, {0.26f, 0.26f, 3.9f});
            AddInst(B, TC_LampWarm, {PX, -4.1f, 4.72f}, {3.6f, 0.24f, 0.08f});
        }
        // Station nameboard & overbridge
        AddInst(B, TC_White, {X - 40.f, -4.8f, 3.65f}, {3.2f, 0.14f, 0.95f});
        AddInst(B, TC_BlueSign, {X - 40.f, -4.72f, 3.25f}, {3.22f, 0.06f, 0.16f});
        AddInst(B, TC_Concrete, {X - 95.f, 1.5f, 6.95f}, {8.0f, 16.0f, 2.4f});
        // Stop-position target marker
        AddInst(B, TC_Steel, {X, -1.85f, 1.0f}, {0.08f, 0.08f, 2.0f});
        AddInst(B, TC_White, {X, -1.85f, 2.1f}, {0.14f, 0.34f, 0.85f});
        AddInst(B, TC_StopRed, {X - 0.08f, -1.85f, 2.25f}, {0.04f, 0.24f, 0.28f});
    }

    Slot.AssignedCell = Cell;
    Slot.AssignedSession = Session;
    Slot.bGalleryMode = false;

    const double SwapMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
    ++TotalTileSwaps;
    LastSwapMs = SwapMs;
    MaxSwapMs = FMath::Max(MaxSwapMs, SwapMs);
}

void FOTWorld::UpdateRain(const FVector& AnchorCm, double NowSec) {
    if (!RainBatch) return;
    if (ActiveWeather != EOTWeather::Rain || !ActiveQuality.RainDrops) {
        if (RainBatch->GetInstanceCount() > 0) RainBatch->ClearInstances();
        return;
    }
    RainBatch->ClearInstances();
    const float Phase = static_cast<float>(std::fmod(NowSec * 18.0, 12.0));
    for (int i = 0; i < 90; ++i) {
        const float X = 350.f + float((i * 197) % 2400);
        const float Y = -900.f + float((i * 313) % 1800);
        const float Z = 100.f + std::fmod(1200.f - Phase * 100.f + float((i * 89) % 1100), 1100.f);
        RainBatch->AddInstance(FTransform(FRotator(10.f, 0.f, 0.f), AnchorCm + FVector(X, Y, Z), FVector(0.015f, 0.015f, 0.85f)));
    }
}

void FOTWorld::Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle,
                      uint64 Generation, int View, int Gallery, float Angle, float Radius, float Throttle, float Brake) {
    if (!Scene || !Camera) return;
    const auto& S = Sim.currentSnapshot();
    const double HeadM = (Gallery < 0) ? S.pathM : 0.0;
    const int32 Cell = static_cast<int32>(std::floor(HeadM / 500.0));
    const double OriginM = static_cast<double>(Cell) * 500.0;
    const bool bGallery = (Gallery >= 0);

    const int32 MinCell = bGallery ? -1 : (Cell - 1);
    const int32 MaxCell = bGallery ? 1 : (Cell + FMath::Clamp(ActiveQuality.ViewDistanceTiles, 2, 4));

    if (Session != Generation || PreviousGallery != Gallery) {
        Session = Generation;
        for (int s = 0; s < kTilePoolSlots; ++s) {
            TilePool[s].AssignedCell = -999999;
        }
    }

    for (int32 TargetCell = MinCell; TargetCell <= MaxCell; ++TargetCell) {
        const int32 SlotIdx = ((TargetCell % kTilePoolSlots) + kTilePoolSlots) % kTilePoolSlots;
        FTileSlot& Slot = TilePool[SlotIdx];
        if (Slot.AssignedCell != TargetCell || Slot.AssignedSession != Session || Slot.bGalleryMode != bGallery) {
            BuildTileSlot(Slot, TargetCell, Sim, Bundle, bGallery);
        }
        const FVector TileOffsetCm(static_cast<float>((static_cast<double>(TargetCell) * 500.0 - OriginM) * 100.0), 0.f, 0.f);
        for (auto* Batch : Slot.Channels) {
            if (Batch) {
                Batch->SetVisibility(true);
                Batch->SetRelativeLocation(TileOffsetCm);
            }
        }
    }
    for (int s = 0; s < kTilePoolSlots; ++s) {
        const int32 C = TilePool[s].AssignedCell;
        if (C < MinCell || C > MaxCell) {
            for (auto* Batch : TilePool[s].Channels) {
                if (Batch) Batch->SetVisibility(false);
            }
        }
    }
    CurrentCell = Cell;
    CurrentTileAsset = ResolveTileAssetId(Cell, Sim, Bundle);

    PreviousGallery=Gallery;
    PreviousView=View;
    const FVector FrontCm(static_cast<float>((HeadM-OriginM)*100.0),0.f,0.f);
    Fleet.Update(Sim,Generation,View,Gallery,FrontCm,Throttle,Brake,ActiveQuality.Shadows);
    if (SkyDomeComp) SkyDomeComp->SetRelativeLocation(FrontCm);

    const int Group=Gallery<0?-1:Gallery/3;
    const bool bDriver=(!bGallery && View==0) || Group==6;
    const bool bZoom=bDriver && Cab.mode==ot::game::CabMode::Zoom;
    const bool bClear=bDriver && Cab.mode==ot::game::CabMode::Clear;
    float Fov=84.f;
    const float Rz=FOTFleet::RailZ;
    FVector Eye(-212.f,-82.f,267.f+Rz), Aim=Eye+FVector(8000,0,-1326);
    if (bGallery && Group!=6) {
        Eye=FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),GalleryElevation);
        Aim=FVector(Group==0 && FMath::Abs(FMath::Cos(Angle))>.15f?565.f:Group==5?-565.f:0.f,0.f,215.f);
        Fov=Inspect?45.f:54.f;
    } else if (bDriver) {
        if (bClear) {Eye=FVector(24,-79.5f,264.f+Rz);Aim=Eye+FVector(8000,0,-425);}
        if (bZoom) {Fov=52.f;Aim=Eye+FVector(8000,0,-392);}
        if (Group==6) { Eye.X+=1000.f; Aim.X+=1000.f; }
    } else if (View==1) {
        Eye=FVector(915.f,-723.f,382.f);Aim=FVector(-538.f,0,211.f);Fov=58.f;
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
    FRotator Facing=(Aim-Eye).Rotation();
    if (bDriver) Facing.Yaw+=Cab.yaw;
    if (bDriver || (!bGallery && View>=2)) {
        Facing.Roll+=Fleet.Roll*.69f;
        Eye.Z+=Fleet.Bounce*.69f;
    }
    Camera->GetCameraComponent()->SetFieldOfView(Fov);
    Camera->SetActorLocationAndRotation(FrontCm+Eye,Facing);
    UpdateRain(FrontCm,FPlatformTime::Seconds());
}
