#pragma once
#include "CoreMinimal.h"
#include "Sim/OTSimulation.h"

class ACameraActor;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

enum class EOTTimeOfDay : int32 { Morning = 0, Day = 1, Evening = 2, Night = 3 };
enum class EOTWeather : int32 { Clear = 0, Cloudy = 1, Rain = 2 };
enum class EOTQualityPreset : int32 { Low = 0, Medium = 1, High = 2, Ultra = 3 };

struct FOTGraphicsSettings {
    EOTQualityPreset Preset = EOTQualityPreset::Low;
    int32 ViewDistanceTiles = 3; // Ahead tiles (2..5)
    bool Shadows = false;
    int32 AntiAliasing = 2;      // 0=Off, 1=FXAA, 2=TAA
    int32 TextureQuality = 1;    // 0..3
    int32 ScreenPercentage = 100;
    bool RainDrops = true;
    bool Foliage = true;
    bool VSync = false;
    int32 MaxFps = 0;            // 0 = uncapped

    static FOTGraphicsSettings FromPreset(EOTQualityPreset P);
};

// M5/M6/M7 pooled 500m tile world with distinct 3-series trains, cab desk/levers,
// 12 time-of-day x weather conditions, and incremental ring-pooled 500m scenery tiles.
class FOTWorld {
public:
    void Init(UWorld* World);
    void ApplyEnvironment(EOTTimeOfDay Time, EOTWeather Weather);
    void ApplyQuality(const FOTGraphicsSettings& Settings);
    void Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, uint64 Generation,
                int View, int Gallery, float Angle, float Radius,
                float Throttle = 0.f, float Brake = 0.f);
    void Close();

    int32 TileSwapCount() const { return TotalTileSwaps; }
    double LastTileSwapMs() const { return LastSwapMs; }
    double MaxTileSwapMs() const { return MaxSwapMs; }
    int32 ActiveCell() const { return CurrentCell; }

private:
    static constexpr int32 kNumPaints = 18;
    static constexpr int32 kTilePoolSlots = 6; // Covers [Cell-1 .. Cell+4] = 3000m pooled window

    struct FTileSlot {
        int32 AssignedCell = -999999;
        uint64 AssignedSession = 0;
        bool bGalleryMode = false;
        TArray<UInstancedStaticMeshComponent*> Batches;
    };

    void AddBox(TArray<UInstancedStaticMeshComponent*>& Target, int Color, FVector CenterM, FVector SizeM, FRotator Rot = FRotator::ZeroRotator);
    void BuildTileSlot(FTileSlot& Slot, int32 Cell, const ot::sim::Simulation& Sim, bool bGallery);
    void BuildCar(ot::data::TrainSeries Series, double CenterM, double LengthM, bool Reverse, bool IsLead, bool OpenFrontWindshield, float Throttle, float Brake);
    void RebuildTrain(const ot::sim::Simulation& Sim, int View, int Gallery, float Throttle, float Brake);
    void UpdateRain(const FVector& AnchorCm, double NowSec);

    AActor* Scene = nullptr;
    UDirectionalLightComponent* SunLight = nullptr;
    UDirectionalLightComponent* FillLight = nullptr;
    UExponentialHeightFogComponent* FogComp = nullptr;
    UStaticMesh* CubeMesh = nullptr;
    UMaterialInterface* BaseMat = nullptr;

    TArray<UInstancedStaticMeshComponent*> TrainBatches;
    TArray<UInstancedStaticMeshComponent*> CabLeverBatches;
    UInstancedStaticMeshComponent* RainBatch = nullptr;
    FTileSlot TilePool[kTilePoolSlots];

    uint64 Session = 0;
    int32 CurrentCell = -999999;
    int32 PreviousGallery = -2;
    int32 PreviousView = -1;
    uint32 Formation = 0;
    float PrevThrottle = -1.f;
    float PrevBrake = -1.f;
    EOTTimeOfDay ActiveTime = EOTTimeOfDay::Day;
    EOTWeather ActiveWeather = EOTWeather::Clear;
    FOTGraphicsSettings ActiveQuality;

    int32 TotalTileSwaps = 0;
    double LastSwapMs = 0.0;
    double MaxSwapMs = 0.0;
};
