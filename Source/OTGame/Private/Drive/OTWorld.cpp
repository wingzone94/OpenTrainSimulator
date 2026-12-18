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

    if (UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))) {
        SkyDomeComp = NewObject<UStaticMeshComponent>(Scene);
        SkyDomeComp->SetupAttachment(Root);
        SkyDomeComp->SetStaticMesh(SphereMesh);
        SkyDomeComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SkyDomeComp->SetCastShadow(false);
        SkyDomeComp->SetRelativeScale3D(FVector(-6000.f, -6000.f, -6000.f)); // Inverted giant sky dome (radius ~300km cm = 3km)
        if (Materials[MatSkyDome]) SkyDomeComp->SetMaterial(0, Materials[MatSkyDome]);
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

    // Setup Train Channels
    const EMeshSlot TrainMeshMap[kNumTrainChannels] = {
        MeshCube, MeshCube, MeshCube, MeshCube, MeshCube, MeshCube, MeshCube,
        MeshCube, MeshCube, MeshBogie, MeshNoseE217, MeshCabConsole, MeshCube, MeshCube, MeshCube
    };
    const EMatSlot TrainMatMap[kNumTrainChannels] = {
        MatCream113, MatNavy113, MatStainless, MatBlueBand, MatWhiteBand, MatSteelDark,
        MatRoof, MatGlass, MatSeat, MatSteelDark, MatStainless, MatCabPanel,
        MatEmissiveWarm, MatEmissiveGreen, MatEmissiveRed
    };
    TrainChannels.Reserve(kNumTrainChannels);
    for (int c = 0; c < kNumTrainChannels; ++c) {
        TrainChannels.Add(MakeISM(TrainMeshMap[c], TrainMatMap[c]));
    }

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
    TrainChannels.Empty();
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
    if (Materials[MatSkyDome]) {
        Materials[MatSkyDome]->SetVectorParameterValue(TEXT("EmissiveColor"), FogCol);
        Materials[MatSkyDome]->SetScalarParameterValue(TEXT("EmissiveStrength"), Time == EOTTimeOfDay::Night ? 0.45f : 1.0f);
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
    if (Settings.MaxFps > 0) {
        SetCVarFloat(TEXT("t.MaxFPS"), static_cast<float>(Settings.MaxFps));
    }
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
            for (float Side : {-0.535f, 0.535f}) {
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
            AddInst(B, TC_Calib1m, {12.5f, -3.2f, 0.0f}, {1.0f, 1.0f, 1.0f});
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

void FOTWorld::BuildCar(ot::data::TrainSeries Series, double CenterM, double LengthM, bool Reverse, bool IsLead, bool OpenFrontWindshield, float Throttle, float Brake) {
    using S = ot::data::TrainSeries;
    const bool b113 = (Series == S::Series113);
    const bool bE217 = (Series == S::SeriesE217);
    const bool bE235 = (Series == S::SeriesE235_1000);

    const int32 BodyCh = b113 ? TR_Cream113 : TR_Stainless;
    const int32 BandCh = b113 ? TR_Navy113 : TR_BlueBand;
    const int32 AccentCh = bE235 ? TR_WhiteBand : TR_Cream113;

    auto Part = [&](int32 Ch, double X, double Y, double Z, double L, double W, double H, FRotator Rot = FRotator::ZeroRotator) {
        const double SX = Reverse ? -X : X;
        const double SY = Reverse ? -Y : Y;
        AddInst(TrainChannels, Ch, FVector(static_cast<float>(CenterM + SX), static_cast<float>(SY), static_cast<float>(Z)),
                FVector(static_cast<float>(L), static_cast<float>(W), static_cast<float>(H)), Rot);
    };

    // Underframe, body waist, upper cantrail, roof HVAC, and pantograph
    Part(TR_SteelDark, 0, 0, 0.86, LengthM - 0.9, 2.38, 0.46);
    Part(BodyCh, 0, 0, 1.32, LengthM - 0.30, 2.88, 0.44);
    Part(BodyCh, 0, 0, 3.66, LengthM - 0.30, 2.88, 0.30);
    Part(TR_Roof, 0, 0, 3.94, b113 ? 4.8 : 6.4, b113 ? 1.45 : 1.75, 0.28);
    if (b113) {
        for (double vx : {-6.5, -3.8, 3.8, 6.5}) {
            Part(TR_Roof, vx, 0, 3.92, 0.65, 0.75, 0.22);
        }
    } else if (bE235) {
        Part(TR_SteelDark, -5.8, 0, 4.02, 1.4, 1.2, 0.18);
        Part(TR_Roof, -5.8, 0, 4.45, 0.14, 1.15, 0.72, FRotator(28.f, 0.f, 0.f));
    }

    for (int Sign : {-1, 1}) {
        // Real cylindrical-wheel bogies (SM_OT_Bogie) sitting cleanly on rail head (Z=0.14m)
        const double BX = CenterM + (Reverse ? -Sign : Sign) * (LengthM * 0.5 - 2.9);
        AddInst(TrainChannels, TR_Bogie, FVector(static_cast<float>(BX), 0.f, 0.14f), FVector(1.f, 1.f, 1.f));

        // Yokosuka stripes
        Part(BandCh, 0, Sign * 1.445, 1.72, LengthM - 0.29, 0.08, b113 ? 0.48 : 0.36);
        Part(AccentCh, 0, Sign * 1.445, b113 ? 3.38 : 1.48, LengthM - 0.30, 0.085, b113 ? 0.24 : 0.14);
        if (!b113) {
            Part(BandCh, 0, Sign * 1.445, 3.38, LengthM - 0.30, 0.085, bE235 ? 0.22 : 0.18);
        }
        Part(TR_Seat, 0, Sign * 1.04, 1.82, LengthM - 5.8, 0.58, 0.50);

        const int Doors = b113 ? 3 : 4;
        for (int i = 0; i < Doors; ++i) {
            const double DX = (i + 0.5) * LengthM / Doors - LengthM * 0.5;
            Part(BodyCh, DX, Sign * 1.41, 2.57, 1.38, 0.08, 1.32);
            if (bE235) Part(BandCh, DX, Sign * 1.45, 2.57, 0.22, 0.03, 1.15);
        }
        for (int i = -5; i <= 5; ++i) {
            Part(BodyCh, i * LengthM / 11.0, Sign * 1.40, 2.57, 0.14, 0.14, 1.32);
        }

        // Front & rear end masks (leave lead windshield open in Cab view!)
        const double EndX = Sign * (LengthM * 0.5 - 0.20);
        Part(BodyCh, EndX, 0, 1.78, 0.16, 2.84, 0.68);
        Part(BandCh, EndX, 0, 3.32, 0.16, 2.84, 0.38);
        const bool DrawOpaqueMask = !(OpenFrontWindshield && Sign == 1);
        if (DrawOpaqueMask) {
            if (bE217) {
                // Sloped aerodynamic E217 nose prism + dark windshield mask + pass-through center
                if (Sign == 1) {
                    const double NoseX = CenterM + (Reverse ? -(LengthM * 0.5 - 0.16) : (LengthM * 0.5 - 0.16));
                    AddInst(TrainChannels, TR_NoseE217, FVector(static_cast<float>(NoseX), 0.f, 1.35f), FVector(1.f, 1.f, 1.f), FRotator(0.f, Reverse ? 180.f : 0.f, 0.f));
                }
                Part(TR_Glass, EndX + Sign * 0.06, 0, 2.58, 0.12, 2.66, 1.02);
                Part(TR_Stainless, EndX + Sign * 0.09, 0, 2.35, 0.10, 0.72, 1.45);
            } else if (bE235) {
                Part(TR_Glass, EndX + Sign * 0.04, 0, 2.62, 0.12, 2.74, 1.18);
                Part(TR_Headlight, EndX + Sign * 0.10, Sign * 0.92, 3.34, 0.08, 0.32, 0.14);
                Part(TR_Headlight, EndX + Sign * 0.10, -Sign * 0.92, 3.34, 0.08, 0.32, 0.14);
            } else {
                Part(TR_Cream113, EndX + Sign * 0.04, 0, 2.56, 0.14, 0.78, 1.42);
                Part(TR_Headlight, EndX + Sign * 0.10, 1.02, 1.88, 0.10, 0.28, 0.22);
                Part(TR_Headlight, EndX + Sign * 0.10, -1.02, 1.88, 0.10, 0.28, 0.22);
            }
        }
        for (int Side : {-1, 1}) {
            Part(BandCh, EndX, Side * 1.33, 2.61, 0.18, 0.20, 1.12);
            if (!bE235) {
                Part(TR_Headlight, EndX + Sign * 0.09, Side * 1.06, 1.87, 0.09, 0.27, 0.18);
            }
        }
    }

    // Lead cab interior: real SM_OT_CabConsole (angled gauge panel with T_OT_CabPanel!) + synced throttle/brake levers
    if (IsLead) {
        const double FrontX = CenterM + LengthM * 0.5 - 0.58;
        AddInst(TrainChannels, TR_CabConsole, FVector(static_cast<float>(FrontX), 0.f, 1.64f), FVector(1.f, 1.f, 1.f));
        const float ThrottlePitch = -22.f + Throttle * 44.f;
        const float BrakePitch = -22.f + Brake * 44.f;
        AddInst(TrainChannels, TR_SteelDark, {static_cast<float>(FrontX - 0.22), -0.92f, 2.12f}, {0.05f, 0.05f, 0.22f}, FRotator(ThrottlePitch, 0.f, 0.f));
        AddInst(TrainChannels, TR_LeverGreen, {static_cast<float>(FrontX - 0.22), -0.92f, 2.22f}, {0.06f, 0.16f, 0.05f}, FRotator(ThrottlePitch, 0.f, 0.f));
        AddInst(TrainChannels, TR_SteelDark, {static_cast<float>(FrontX - 0.22), -0.02f, 2.12f}, {0.05f, 0.05f, 0.22f}, FRotator(BrakePitch, 0.f, 0.f));
        AddInst(TrainChannels, TR_LeverRed, {static_cast<float>(FrontX - 0.22), -0.02f, 2.22f}, {0.06f, 0.16f, 0.05f}, FRotator(BrakePitch, 0.f, 0.f));
    }
}

void FOTWorld::RebuildTrain(const ot::sim::Simulation& Sim, int View, int Gallery, float Throttle, float Brake) {
    for (auto* B : TrainChannels) if (B) B->ClearInstances();
    if (Gallery >= 0) {
        BuildCar(static_cast<ot::data::TrainSeries>(Gallery), 0.0, 20.0, false, true, false, Throttle, Brake);
    } else {
        double Offset = 0.0;
        bool First = true;
        for (const auto& C : Sim.resolvedFormation().cars) {
            BuildCar(C.series, -Offset - C.lengthM * 0.5, C.lengthM, C.reversed, First, First && (View == 0), Throttle, Brake);
            Offset += C.lengthM;
            First = false;
        }
    }
    PrevThrottle = Throttle;
    PrevBrake = Brake;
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
    if (TrainChannels.Num() != kNumTrainChannels || !Camera) return;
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

    const bool NeedTrainRebuild = (Formation != S.generation || PreviousGallery != Gallery || PreviousView != View ||
        FMath::Abs(Throttle - PrevThrottle) > 0.05f || FMath::Abs(Brake - PrevBrake) > 0.05f ||
        TrainChannels[TR_Bogie]->GetInstanceCount() == 0);
    if (NeedTrainRebuild) {
        RebuildTrain(Sim, View, Gallery, Throttle, Brake);
        Formation = S.generation;
        PreviousGallery = Gallery;
        PreviousView = View;
    }

    const FVector FrontCm(static_cast<float>((HeadM - OriginM) * 100.0), 0.f, 0.f);
    for (auto* Batch : TrainChannels) if (Batch) Batch->SetRelativeLocation(FrontCm);
    if (SkyDomeComp) SkyDomeComp->SetRelativeLocation(FrontCm);

    // Cab view positioned neatly behind SM_OT_CabConsole so analog speedometer + levers + track ahead are all visible!
    FVector Eye(-142.f, -48.f, 252.f), Aim(9000.f, 0.f, 80.f);
    if (View == 1) { Eye = FVector(-2550.f, 1150.f, 790.f); Aim = FVector(-830.f, 0.f, 210.f); }
    if (View == 2) { Eye = FVector(-970.f, 0.f, 266.f); Aim = FVector(-530.f, 720.f, 234.f); }
    if (bGallery) {
        Eye = FVector(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle), 440.f);
        Aim = FVector(0.f, 0.f, 200.f);
    }
    const bool bDriver = !bGallery && View == 0;
    const bool bZoom = bDriver && Cab.mode == ot::game::CabMode::Zoom;
    if (bDriver && Cab.mode == ot::game::CabMode::Clear) {
        Eye = FVector(24.f, -48.f, 252.f);
        Aim = Eye + FVector(8000.f, 0.f, -180.f);
    }
    if (bZoom) Aim.Z += 120.f;
    FRotator Facing = (Aim - Eye).Rotation();
    if (bDriver) Facing.Yaw += Cab.yaw;
    Camera->GetCameraComponent()->SetFieldOfView(bZoom ? 53.f : 90.f);
    Camera->SetActorLocationAndRotation(FrontCm + Eye, Facing);
    UpdateRain(FrontCm, FPlatformTime::Seconds());
}
