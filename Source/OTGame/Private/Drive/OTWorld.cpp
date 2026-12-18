#include "OTWorld.h"
#include "Camera/CameraActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <cmath>

namespace {

enum Paint {
    Ground = 0,
    Ballast,
    Steel,
    Wood,
    Concrete,
    White,
    Navy,
    Cream,
    Blue,
    Silver,
    Glass,
    Yellow,
    Green,
    Red,
    Seat,
    DarkMetal,
    HillGreen,
    WarmLight
};

const FColor kPalette[] = {
    {86, 114, 82},   // Ground
    {132, 126, 118}, // Ballast
    {112, 122, 132}, // Steel
    {92, 72, 56},    // Wood
    {168, 166, 156}, // Concrete
    {242, 238, 228}, // White
    {28, 52, 96},    // Navy (113 Yokosuka)
    {228, 210, 170}, // Cream (113 Yokosuka)
    {26, 116, 182},  // Blue (E217 / E235 Yokosuka)
    {186, 194, 202}, // Silver (Stainless steel)
    {22, 42, 56},    // Glass
    {244, 196, 46},  // Yellow (tactile / warning)
    {58, 186, 98},   // Green (signal / foliage)
    {198, 58, 48},   // Red (tail / brake)
    {44, 92, 118},   // Seat
    {38, 42, 48},    // DarkMetal (bogie / desk / tunnel)
    {62, 94, 60},    // HillGreen
    {255, 228, 168}  // WarmLight (station / tunnel / headlight)
};

static_assert(sizeof(kPalette) / sizeof(kPalette[0]) == 18, "Palette count mismatch");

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

} // namespace

FOTGraphicsSettings FOTGraphicsSettings::FromPreset(EOTQualityPreset P) {
    FOTGraphicsSettings S;
    S.Preset = P;
    switch (P) {
    case EOTQualityPreset::Low:
        S.ViewDistanceTiles = 2;
        S.Shadows = false;
        S.AntiAliasing = 1; // FXAA
        S.TextureQuality = 0;
        S.ScreenPercentage = 100;
        S.RainDrops = true;
        S.Foliage = true;
        break;
    case EOTQualityPreset::Medium:
        S.ViewDistanceTiles = 3;
        S.Shadows = false;
        S.AntiAliasing = 2; // TAA
        S.TextureQuality = 1;
        S.ScreenPercentage = 100;
        S.RainDrops = true;
        S.Foliage = true;
        break;
    case EOTQualityPreset::High:
        S.ViewDistanceTiles = 4;
        S.Shadows = true;
        S.AntiAliasing = 2;
        S.TextureQuality = 2;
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

void FOTWorld::Init(UWorld* World) {
    Scene = World->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Scene);
    Scene->SetRootComponent(Root);
    Root->RegisterComponent();

    SunLight = NewObject<UDirectionalLightComponent>(Scene);
    SunLight->SetWorldRotation(FRotator(-43.f, 28.f, 0.f));
    SunLight->SetCastShadows(false);
    SunLight->SetIntensity(4.0f);
    SunLight->RegisterComponent();

    FillLight = NewObject<UDirectionalLightComponent>(Scene);
    FillLight->SetWorldRotation(FRotator(-25.f, -145.f, 0.f));
    FillLight->SetCastShadows(false);
    FillLight->SetIntensity(2.0f);
    FillLight->RegisterComponent();

    FogComp = NewObject<UExponentialHeightFogComponent>(Scene);
    FogComp->SetFogDensity(0.012f);
    FogComp->SetFogInscatteringColor(FLinearColor(0.45f, 0.65f, 0.86f));
    FogComp->RegisterComponent();

    CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!CubeMesh || !BaseMat) return;

    auto CreateBatchArray = [&](TArray<UInstancedStaticMeshComponent*>& OutArr) {
        OutArr.Reserve(kNumPaints);
        for (int i = 0; i < kNumPaints; ++i) {
            auto* Batch = NewObject<UInstancedStaticMeshComponent>(Scene);
            Batch->SetupAttachment(Root);
            Batch->SetStaticMesh(CubeMesh);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCastShadow(false);
            auto* Mat = UMaterialInstanceDynamic::Create(BaseMat, Batch);
            Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(kPalette[i]));
            Batch->SetMaterial(0, Mat);
            Batch->RegisterComponent();
            OutArr.Add(Batch);
        }
    };

    CreateBatchArray(TrainBatches);
    CreateBatchArray(CabLeverBatches);
    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].AssignedCell = -999999;
        TilePool[s].AssignedSession = 0;
        CreateBatchArray(TilePool[s].Batches);
    }

    RainBatch = NewObject<UInstancedStaticMeshComponent>(Scene);
    RainBatch->SetupAttachment(Root);
    RainBatch->SetStaticMesh(CubeMesh);
    RainBatch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RainBatch->SetCastShadow(false);
    auto* RainMat = UMaterialInstanceDynamic::Create(BaseMat, RainBatch);
    RainMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.75f, 0.84f, 0.94f));
    RainBatch->SetMaterial(0, RainMat);
    RainBatch->RegisterComponent();

    ApplyEnvironment(EOTTimeOfDay::Day, EOTWeather::Clear);
    ApplyQuality(FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low));
}

void FOTWorld::Close() {
    if (Scene) Scene->Destroy();
    Scene = nullptr;
    SunLight = nullptr;
    FillLight = nullptr;
    FogComp = nullptr;
    RainBatch = nullptr;
    TrainBatches.Empty();
    CabLeverBatches.Empty();
    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].Batches.Empty();
        TilePool[s].AssignedCell = -999999;
    }
}

void FOTWorld::ApplyEnvironment(EOTTimeOfDay Time, EOTWeather Weather) {
    ActiveTime = Time;
    ActiveWeather = Weather;
    if (!SunLight || !FillLight || !FogComp) return;

    FRotator SunRot(-42.f, 28.f, 0.f);
    FLinearColor SunCol(1.0f, 0.97f, 0.92f);
    float SunInt = 4.0f;
    FLinearColor FillCol(0.72f, 0.82f, 0.96f);
    float FillInt = 1.9f;
    FLinearColor FogCol(0.46f, 0.66f, 0.86f);
    float FogDens = 0.011f;

    switch (Time) {
    case EOTTimeOfDay::Morning:
        SunRot = FRotator(-18.f, 52.f, 0.f);
        SunCol = FLinearColor(1.0f, 0.82f, 0.64f);
        SunInt = 3.1f;
        FillCol = FLinearColor(0.68f, 0.76f, 0.92f);
        FillInt = 1.5f;
        FogCol = FLinearColor(0.72f, 0.74f, 0.82f);
        FogDens = 0.015f;
        break;
    case EOTTimeOfDay::Day:
        SunRot = FRotator(-48.f, 25.f, 0.f);
        SunCol = FLinearColor(1.0f, 0.98f, 0.94f);
        SunInt = 4.2f;
        FillCol = FLinearColor(0.74f, 0.85f, 1.0f);
        FillInt = 2.0f;
        FogCol = FLinearColor(0.46f, 0.67f, 0.88f);
        FogDens = 0.010f;
        break;
    case EOTTimeOfDay::Evening:
        SunRot = FRotator(-11.f, -65.f, 0.f);
        SunCol = FLinearColor(1.0f, 0.56f, 0.28f);
        SunInt = 2.8f;
        FillCol = FLinearColor(0.55f, 0.45f, 0.68f);
        FillInt = 1.2f;
        FogCol = FLinearColor(0.68f, 0.44f, 0.36f);
        FogDens = 0.016f;
        break;
    case EOTTimeOfDay::Night:
        SunRot = FRotator(-35.f, -120.f, 0.f);
        SunCol = FLinearColor(0.32f, 0.44f, 0.72f);
        SunInt = 0.75f;
        FillCol = FLinearColor(0.16f, 0.22f, 0.36f);
        FillInt = 0.55f;
        FogCol = FLinearColor(0.05f, 0.08f, 0.14f);
        FogDens = 0.022f;
        break;
    }

    if (Weather == EOTWeather::Cloudy) {
        SunInt *= 0.55f;
        FillInt *= 0.85f;
        FogCol = FMath::Lerp(FogCol, FLinearColor(0.52f, 0.56f, 0.60f), 0.55f);
        FogDens *= 1.45f;
    } else if (Weather == EOTWeather::Rain) {
        SunInt *= 0.38f;
        FillInt *= 0.72f;
        FogCol = FMath::Lerp(FogCol, FLinearColor(0.32f, 0.38f, 0.44f), 0.65f);
        FogDens *= 2.15f;
    }

    SunLight->SetWorldRotation(SunRot);
    SunLight->SetLightColor(SunCol);
    SunLight->SetIntensity(SunInt);
    FillLight->SetLightColor(FillCol);
    FillLight->SetIntensity(FillInt);
    FogComp->SetFogInscatteringColor(FogCol);
    FogComp->SetFogDensity(FogDens);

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
    // Force tile refresh if foliage/view distance changed
    for (int s = 0; s < kTilePoolSlots; ++s) {
        TilePool[s].AssignedCell = -999999;
    }
}

void FOTWorld::AddBox(TArray<UInstancedStaticMeshComponent*>& Target, int Color, FVector CenterM, FVector SizeM, FRotator Rot) {
    if (Color < 0 || Color >= Target.Num() || !Target[Color]) return;
    Target[Color]->AddInstance(FTransform(Rot, CenterM * 100.f, SizeM));
}

void FOTWorld::BuildTileSlot(FTileSlot& Slot, int32 Cell, const ot::sim::Simulation& Sim, bool bGallery) {
    const double StartSec = FPlatformTime::Seconds();
    for (auto* Batch : Slot.Batches) {
        if (Batch) Batch->ClearInstances();
    }

    const double TileStartM = static_cast<double>(Cell) * 500.0;
    auto& B = Slot.Batches;

    // Ground & ballast bed strictly inside [0, 500) m relative to tile origin
    AddBox(B, Ground, {250.f, 0.f, -0.58f}, {502.f, 760.f, 1.0f});
    for (float Y : {0.f, 4.f}) {
        AddBox(B, Ballast, {250.f, Y, -0.05f}, {500.5f, 3.6f, 0.14f});
        for (float Side : {-0.535f, 0.535f}) {
            AddBox(B, Steel, {250.f, Y + Side, 0.12f}, {500.5f, 0.08f, 0.16f});
        }
        // Sleepers every 0.75m (667 sleepers per 500m tile -> fast HISM/ISM batch)
        for (int i = 0; i < 667; ++i) {
            AddBox(B, Wood, {i * 0.75f, Y, 0.04f}, {0.20f, 2.34f, 0.13f});
        }
        // Overhead contact + messenger wires
        AddBox(B, DarkMetal, {250.f, Y, 5.25f}, {500.5f, 0.03f, 0.03f});
        AddBox(B, DarkMetal, {250.f, Y, 5.95f}, {500.5f, 0.025f, 0.025f});
    }

    // In Gallery mode, keep Cell 0 & -1 completely open (no canopies or buildings blocking 360° orbit!)
    if (bGallery) {
        for (int x = 25; x < 500; x += 50) {
            AddBox(B, Steel, {float(x), 7.4f, 3.6f}, {0.18f, 0.18f, 7.2f});
            AddBox(B, Steel, {float(x), 3.4f, 6.25f}, {0.12f, 8.6f, 0.12f});
        }
        Slot.AssignedCell = Cell;
        Slot.AssignedSession = Session;
        Slot.bGalleryMode = true;
        return;
    }

    // Determine regional biome from absolute route distance (m)
    const double AbsMidM = TileStartM + 250.0;
    const bool bTauraTunnel = (AbsMidM >= 5500.0 && AbsMidM <= 6750.0) || (AbsMidM >= 7250.0 && AbsMidM <= 8250.0);
    const bool bUrban = (AbsMidM >= 22000.0 && AbsMidM <= 42000.0) || (AbsMidM >= 57000.0 && AbsMidM <= 62000.0);
    const bool bHills = (AbsMidM < 15000.0) || (AbsMidM > 64000.0);

    // Overhead catenary masts & signals every 50m
    for (int x = 0; x < 500; x += 50) {
        AddBox(B, Steel, {float(x), 6.7f, 3.6f}, {0.18f, 0.18f, 7.2f});
        AddBox(B, Steel, {float(x), 3.0f, 6.2f}, {0.11f, 8.0f, 0.11f});
        AddBox(B, White, {float(x), 0.0f, 5.95f}, {0.10f, 0.10f, 0.25f}); // Insulator
        AddBox(B, White, {float(x), 4.0f, 5.95f}, {0.10f, 0.10f, 0.25f});

        if (bTauraTunnel) {
            // Tunnel walls, arched ceiling, and interior warm tunnel lights
            AddBox(B, DarkMetal, {float(x) + 25.f, -3.2f, 3.3f}, {50.2f, 0.8f, 6.8f});
            AddBox(B, DarkMetal, {float(x) + 25.f, 7.2f, 3.3f}, {50.2f, 0.8f, 6.8f});
            AddBox(B, DarkMetal, {float(x) + 25.f, 2.0f, 6.85f}, {50.2f, 11.2f, 0.7f});
            AddBox(B, WarmLight, {float(x) + 25.f, -2.6f, 4.6f}, {1.6f, 0.18f, 0.22f});
            AddBox(B, WarmLight, {float(x) + 25.f, 6.6f, 4.6f}, {1.6f, 0.18f, 0.22f});
        } else {
            const int Seed = FMath::Abs(Cell * 13 + x / 50 * 29 + 7);
            if (bUrban) {
                // Dense multi-story urban buildings on both sides
                const float H1 = 12.f + float((Seed * 19) % 34);
                const float H2 = 9.f + float((Seed * 23) % 26);
                AddBox(B, (Seed % 3 == 0) ? White : Concrete, {float(x) + 12.f, 20.f + float(Seed % 16), H1 * 0.5f}, {18.f, 16.f, H1});
                AddBox(B, Glass, {float(x) + 12.f, 12.1f + float(Seed % 16), H1 * 0.55f}, {16.f, 0.25f, H1 * 0.75f});
                AddBox(B, (Seed % 2 == 0) ? Concrete : Silver, {float(x) + 24.f, -22.f - float(Seed % 18), H2 * 0.5f}, {16.f, 15.f, H2});
            } else {
                // Suburban houses + distant hills/trees
                const float H = 4.5f + float((Seed * 11) % 12);
                AddBox(B, (Seed % 2 == 0) ? Concrete : White, {float(x) + 14.f, 20.f + float(Seed % 22), H * 0.5f}, {12.f, 11.f, H});
                if (ActiveQuality.Foliage) {
                    AddBox(B, Green, {float(x) + 8.f, -16.f - float(Seed % 14), 3.2f}, {4.2f, 4.8f, 6.4f});
                }
                if (bHills && x % 100 == 0) {
                    const float HillH = 22.f + float((Seed * 7) % 28);
                    AddBox(B, HillGreen, {float(x) + 50.f, -95.f, HillH * 0.5f}, {110.f, 80.f, HillH});
                    AddBox(B, HillGreen, {float(x) + 50.f, 110.f, HillH * 0.45f}, {110.f, 80.f, HillH * 0.9f});
                }
            }
        }
    }

    // Wayside signal at start of each 500m block
    AddBox(B, Steel, {2.f, -2.15f, 2.2f}, {0.10f, 0.10f, 4.4f});
    AddBox(B, DarkMetal, {2.f, -2.15f, 4.1f}, {0.42f, 0.52f, 1.15f});
    AddBox(B, Green, {1.76f, -2.15f, 4.35f}, {0.10f, 0.28f, 0.28f});

    // Station platforms owned by this 500m tile
    for (const auto& Call : Sim.service().calls) {
        const double StopM = Sim.resolvedPath().cumulativeM[static_cast<size_t>(Call.vertex)];
        const double RelStop = StopM - TileStartM;
        if (RelStop < 0.0 || RelStop >= 500.0) continue;
        const float X = static_cast<float>(RelStop);
        // Platform deck + yellow tactile strip + canopy + pillars + station sign + stop board
        AddBox(B, Concrete, {X - 140.f, -5.0f, 0.60f}, {320.f, 6.0f, 1.20f});
        AddBox(B, Yellow, {X - 140.f, -2.42f, 1.22f}, {320.f, 0.36f, 0.05f});
        AddBox(B, Steel, {X - 140.f, -5.0f, 5.05f}, {310.f, 6.2f, 0.22f});
        for (int p = 0; p < 300; p += 20) {
            AddBox(B, White, {X - float(p), -5.0f, 3.0f}, {0.26f, 0.26f, 4.0f});
            AddBox(B, WarmLight, {X - float(p), -4.2f, 4.88f}, {3.2f, 0.25f, 0.08f});
        }
        // Station nameboard & overbridge
        AddBox(B, White, {X - 40.f, -4.8f, 3.65f}, {3.2f, 0.14f, 0.95f});
        AddBox(B, Blue, {X - 40.f, -4.72f, 3.25f}, {3.22f, 0.06f, 0.16f});
        AddBox(B, Concrete, {X - 95.f, 1.5f, 6.95f}, {8.0f, 16.0f, 2.4f}); // Overbridge
        // Stop-position target marker
        AddBox(B, Steel, {X, -1.85f, 1.0f}, {0.08f, 0.08f, 2.0f});
        AddBox(B, Yellow, {X, -1.85f, 2.1f}, {0.14f, 0.34f, 0.85f});
        AddBox(B, Red, {X - 0.08f, -1.85f, 2.25f}, {0.04f, 0.24f, 0.28f});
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

    const int Body = b113 ? Cream : Silver;
    const int Band = b113 ? Navy : Blue;
    const int Accent = bE235 ? White : Cream;

    auto Part = [&](int Color, double X, double Y, double Z, double L, double W, double H, FRotator Rot = FRotator::ZeroRotator) {
        const double SX = Reverse ? -X : X;
        const double SY = Reverse ? -Y : Y;
        AddBox(TrainBatches, Color, FVector(static_cast<float>(CenterM + SX), static_cast<float>(SY), static_cast<float>(Z)),
               FVector(static_cast<float>(L), static_cast<float>(W), static_cast<float>(H)), Rot);
    };

    // Floor, underframe, roof, and roof HVAC / pantograph equipment
    Part(DarkMetal, 0, 0, 0.84, LengthM - 0.9, 2.38, 0.48);
    Part(Body, 0, 0, 1.32, LengthM - 0.30, 2.88, 0.44);
    Part(Body, 0, 0, 3.66, LengthM - 0.30, 2.88, 0.30);
    Part(Steel, 0, 0, 3.94, b113 ? 4.8 : 6.4, b113 ? 1.45 : 1.75, 0.28);
    if (b113) {
        // 113 series roof globe-style ventilator blocks
        for (double vx : {-6.5, -3.8, 3.8, 6.5}) {
            Part(Steel, vx, 0, 3.92, 0.65, 0.75, 0.22);
        }
    } else if (bE235) {
        // E235-1000 sleek single-arm pantograph base & roof shroud
        Part(DarkMetal, -5.8, 0, 4.02, 1.4, 1.2, 0.18);
        Part(Steel, -5.8, 0, 4.45, 0.14, 1.15, 0.72, FRotator(28.f, 0.f, 0.f));
    }

    for (int Sign : {-1, 1}) {
        // Bogies + wheelsets
        Part(DarkMetal, Sign * (LengthM * 0.5 - 2.9), 0, 0.44, 2.85, 2.55, 0.68);
        // Yokosuka stripes (distinct per series)
        Part(Band, 0, Sign * 1.445, 1.72, LengthM - 0.29, 0.08, b113 ? 0.48 : 0.36);
        Part(Accent, 0, Sign * 1.445, b113 ? 3.38 : 1.48, LengthM - 0.30, 0.085, b113 ? 0.24 : 0.14);
        if (!b113) {
            Part(Band, 0, Sign * 1.445, 3.38, LengthM - 0.30, 0.085, bE235 ? 0.22 : 0.18);
        }
        // Interior seats
        Part(Seat, 0, Sign * 1.04, 1.82, LengthM - 5.8, 0.58, 0.50);

        // Doors & window pillars (3 doors for 113, 4 doors for E217/E235)
        const int Doors = b113 ? 3 : 4;
        for (int i = 0; i < Doors; ++i) {
            const double DX = (i + 0.5) * LengthM / Doors - LengthM * 0.5;
            Part(Body, DX, Sign * 1.41, 2.57, 1.38, 0.08, 1.32);
            if (bE235) {
                // Vertical Yokosuka accent on E235 doors
                Part(Band, DX, Sign * 1.45, 2.57, 0.22, 0.03, 1.15);
            }
        }
        for (int i = -5; i <= 5; ++i) {
            Part(Body, i * LengthM / 11.0, Sign * 1.40, 2.57, 0.14, 0.14, 1.32);
        }

        // Front & rear end masks (distinct per series; leave lead windshield clear in Cab view!)
        const double EndX = Sign * (LengthM * 0.5 - 0.20);
        Part(Body, EndX, 0, 1.78, 0.16, 2.84, 0.68);
        Part(Band, EndX, 0, 3.32, 0.16, 2.84, 0.38);
        const bool DrawOpaqueMask = !(OpenFrontWindshield && Sign == 1);
        if (DrawOpaqueMask) {
            if (bE217) {
                // E217 black window mask + central pass-through door accent
                Part(DarkMetal, EndX + Sign * 0.04, 0, 2.58, 0.12, 2.68, 1.05);
                Part(Silver, EndX + Sign * 0.06, 0, 2.35, 0.10, 0.72, 1.45);
            } else if (bE235) {
                // E235-1000 iconic dark flat glass face + Yokosuka blue/white border + high LED headlights
                Part(DarkMetal, EndX + Sign * 0.04, 0, 2.62, 0.12, 2.74, 1.18);
                Part(WarmLight, EndX + Sign * 0.10, Sign * 0.92, 3.34, 0.08, 0.32, 0.14);
                Part(WarmLight, EndX + Sign * 0.10, -Sign * 0.92, 3.34, 0.08, 0.32, 0.14);
            } else {
                // 113 series twin lower headlights + central pass-through door
                Part(Cream, EndX + Sign * 0.04, 0, 2.56, 0.14, 0.78, 1.42);
                Part(WarmLight, EndX + Sign * 0.10, 1.02, 1.88, 0.10, 0.28, 0.22);
                Part(WarmLight, EndX + Sign * 0.10, -1.02, 1.88, 0.10, 0.28, 0.22);
            }
        }
        for (int Side : {-1, 1}) {
            Part(Band, EndX, Side * 1.33, 2.61, 0.18, 0.20, 1.12);
            if (!bE235) {
                Part(WarmLight, EndX + Sign * 0.09, Side * 1.06, 1.87, 0.09, 0.27, 0.18);
            }
        }
    }

    // Driver cab desk & console in lead car (plus synced throttle/brake levers in CabLeverBatches)
    if (IsLead) {
        const double FrontX = CenterM + LengthM * 0.5 - 0.62;
        AddBox(TrainBatches, DarkMetal, {static_cast<float>(FrontX), 0.f, 1.94f}, {0.62f, 2.30f, 0.44f});
        AddBox(TrainBatches, Glass, {static_cast<float>(FrontX - 0.18), -0.45f, 2.18f}, {0.16f, 0.72f, 0.22f}, FRotator(-24.f, 0.f, 0.f));
        AddBox(TrainBatches, WarmLight, {static_cast<float>(FrontX - 0.24), -0.45f, 2.20f}, {0.04f, 0.22f, 0.12f}, FRotator(-24.f, 0.f, 0.f));

        // Master controller (left lever, pitches forward with Throttle) & Brake handle (right lever, pitches with Brake)
        const float ThrottlePitch = -22.f + Throttle * 44.f;
        const float BrakePitch = -22.f + Brake * 44.f;
        AddBox(CabLeverBatches, Steel, {static_cast<float>(FrontX - 0.22), -0.78f, 2.24f}, {0.05f, 0.05f, 0.22f}, FRotator(ThrottlePitch, 0.f, 0.f));
        AddBox(CabLeverBatches, Green, {static_cast<float>(FrontX - 0.22), -0.78f, 2.34f}, {0.06f, 0.16f, 0.05f}, FRotator(ThrottlePitch, 0.f, 0.f));
        AddBox(CabLeverBatches, Steel, {static_cast<float>(FrontX - 0.22), -0.14f, 2.24f}, {0.05f, 0.05f, 0.22f}, FRotator(BrakePitch, 0.f, 0.f));
        AddBox(CabLeverBatches, Red, {static_cast<float>(FrontX - 0.22), -0.14f, 2.34f}, {0.06f, 0.16f, 0.05f}, FRotator(BrakePitch, 0.f, 0.f));
    }
}

void FOTWorld::RebuildTrain(const ot::sim::Simulation& Sim, int View, int Gallery, float Throttle, float Brake) {
    for (auto* B : TrainBatches) if (B) B->ClearInstances();
    for (auto* B : CabLeverBatches) if (B) B->ClearInstances();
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

void FOTWorld::Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, uint64 Generation,
                      int View, int Gallery, float Angle, float Radius, float Throttle, float Brake) {
    if (TrainBatches.Num() != kNumPaints || !Camera) return;
    const auto& S = Sim.currentSnapshot();
    const double HeadM = (Gallery < 0) ? S.pathM : 0.0;
    const int32 Cell = static_cast<int32>(std::floor(HeadM / 500.0));
    const double OriginM = static_cast<double>(Cell) * 500.0;
    const bool bGallery = (Gallery >= 0);

    // 500m Ring Pool Streaming: keep [Cell-1 .. Cell + ViewDistanceTiles] resident.
    // Only build the single newly-entered cell; never clear & rebuild already-resident tiles!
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
            BuildTileSlot(Slot, TargetCell, Sim, bGallery);
        }
        // Keep tile world offset anchored cleanly relative to current cell origin (cm)
        const FVector TileOffsetCm(static_cast<float>((static_cast<double>(TargetCell) * 500.0 - OriginM) * 100.0), 0.f, 0.f);
        for (auto* Batch : Slot.Batches) {
            if (Batch) {
                Batch->SetVisibility(true);
                Batch->SetRelativeLocation(TileOffsetCm);
            }
        }
    }
    // Hide unused slots outside [MinCell, MaxCell] without destroying instances unnecessarily
    for (int s = 0; s < kTilePoolSlots; ++s) {
        const int32 C = TilePool[s].AssignedCell;
        if (C < MinCell || C > MaxCell) {
            for (auto* Batch : TilePool[s].Batches) {
                if (Batch) Batch->SetVisibility(false);
            }
        }
    }
    CurrentCell = Cell;

    const bool NeedTrainRebuild = (Formation != S.generation || PreviousGallery != Gallery || PreviousView != View ||
        FMath::Abs(Throttle - PrevThrottle) > 0.05f || FMath::Abs(Brake - PrevBrake) > 0.05f ||
        TrainBatches[0]->GetInstanceCount() == 0);
    if (NeedTrainRebuild) {
        RebuildTrain(Sim, View, Gallery, Throttle, Brake);
        Formation = S.generation;
        PreviousGallery = Gallery;
        PreviousView = View;
    }

    const FVector FrontCm(static_cast<float>((HeadM - OriginM) * 100.0), 0.f, 0.f);
    for (auto* Batch : TrainBatches) if (Batch) Batch->SetRelativeLocation(FrontCm);
    for (auto* Batch : CabLeverBatches) if (Batch) Batch->SetRelativeLocation(FrontCm);

    // Clean cab eye position (inside front cab behind desk/levers, unobstructed forward view)
    FVector Eye(-120.f, -45.f, 258.f), Aim(10000.f, 0.f, 130.f);
    if (View == 1) { Eye = FVector(-2550.f, 1150.f, 790.f); Aim = FVector(-830.f, 0.f, 210.f); }
    if (View == 2) { Eye = FVector(-970.f, 0.f, 266.f); Aim = FVector(-530.f, 720.f, 234.f); }
    if (bGallery) {
        Eye = FVector(Radius * FMath::Cos(Angle), Radius * FMath::Sin(Angle), 470.f);
        Aim = FVector(0.f, 0.f, 210.f);
    }
    Camera->SetActorLocationAndRotation(FrontCm + Eye, (Aim - Eye).Rotation());
    UpdateRain(FrontCm, FPlatformTime::Seconds());
}
