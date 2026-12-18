#pragma once
#include "CoreMinimal.h"
#include "CabControl.h"
#include "Data/OTDataTypes.h"
#include "Sim/OTSimulation.h"

class ACameraActor;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkyLightComponent;
class UStaticMesh;

enum class EOTTimeOfDay : int32 { Morning = 0, Day = 1, Evening = 2, Night = 3 };
enum class EOTWeather : int32 { Clear = 0, Cloudy = 1, Rain = 2 };
enum class EOTQualityPreset : int32 { Low = 0, Medium = 1, High = 2, Ultra = 3 };

struct FOTGraphicsSettings {
    EOTQualityPreset Preset = EOTQualityPreset::Low;
    int32 ViewDistanceTiles = 3; // Ahead tiles (2..4)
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

// M6/M7 PBR world using original procedural PBR Master Material, 36 PBR textures (BC/N/ORM),
// 12 bespoke procedural StaticMeshes, 330-tile assetId routing, and 6-slot 500m ring pooling.
class FOTWorld {
public:
    ot::game::CabControl Cab;
    void Init(UWorld* World);
    void ApplyEnvironment(EOTTimeOfDay Time, EOTWeather Weather);
    void ApplyQuality(const FOTGraphicsSettings& Settings);
    void Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle,
                uint64 Generation, int View, int Gallery, float Angle, float Radius,
                float Throttle = 0.f, float Brake = 0.f);
    void Close();

    int32 TileSwapCount() const { return TotalTileSwaps; }
    double LastTileSwapMs() const { return LastSwapMs; }
    double MaxTileSwapMs() const { return MaxSwapMs; }
    int32 ActiveCell() const { return CurrentCell; }
    const FString& ActiveTileAssetId() const { return CurrentTileAsset; }

private:
    static constexpr int32 kTilePoolSlots = 6; // Resident window [Cell-1 .. Cell+4]

    enum EMatSlot : int32 {
        MatGround = 0,
        MatBallast,
        MatRail,
        MatSleeper,
        MatConcrete,
        MatTactile,
        MatRoof,
        MatBuilding,
        MatTunnel,
        MatHouseWall,
        MatHill,
        MatFoliage,
        MatSteelDark,
        MatCream113,
        MatNavy113,
        MatStainless,
        MatBlueBand,
        MatWhiteBand,
        MatGlass,
        MatSeat,
        MatCabPanel,
        MatEmissiveWarm,
        MatEmissiveGreen,
        MatEmissiveRed,
        MatSkyDome,
        kNumMats
    };

    enum EMeshSlot : int32 {
        MeshCube = 0,
        MeshBallast,
        MeshRail,
        MeshSleeper,
        MeshTunnelArch,
        MeshCanopy,
        MeshHouse,
        MeshHill,
        MeshTree,
        MeshBogie,
        MeshNoseE217,
        MeshCabConsole,
        MeshCalib1m,
        kNumMeshes
    };

    // World tile batch channels (fixed small set of mesh+material pairs for low draw calls!)
    enum ETileChannel : int32 {
        TC_Ground = 0,
        TC_Ballast,
        TC_Rail,
        TC_Sleeper,
        TC_Steel,
        TC_Concrete,
        TC_Tactile,
        TC_Canopy,
        TC_White,
        TC_BlueSign,
        TC_TunnelArch,
        TC_House,
        TC_Tower,
        TC_Hill,
        TC_Tree,
        TC_LampWarm,
        TC_SignalGreen,
        TC_StopRed,
        TC_Calib1m,
        kNumTileChannels
    };

    // Train batch channels
    enum ETrainChannel : int32 {
        TR_Cream113 = 0,
        TR_Navy113,
        TR_Stainless,
        TR_BlueBand,
        TR_WhiteBand,
        TR_SteelDark,
        TR_Roof,
        TR_Glass,
        TR_Seat,
        TR_Bogie,
        TR_NoseE217,
        TR_CabConsole,
        TR_Headlight,
        TR_LeverGreen,
        TR_LeverRed,
        kNumTrainChannels
    };

    struct FTileSlot {
        int32 AssignedCell = -999999;
        uint64 AssignedSession = 0;
        bool bGalleryMode = false;
        TArray<UInstancedStaticMeshComponent*> Channels;
    };

    UMaterialInstanceDynamic* CreatePbrMat(UObject* Outer, const TCHAR* Family, FLinearColor Tint,
                                           float UVU = 1.f, float UVV = 1.f, float RoughScale = 1.f,
                                           float MetalScale = 1.f, FLinearColor Emissive = FLinearColor::Black,
                                           float EmissiveStr = 0.f);
    void AddInst(TArray<UInstancedStaticMeshComponent*>& Target, int32 Channel, FVector CenterM, FVector Scale, FRotator Rot = FRotator::ZeroRotator);
    FString ResolveTileAssetId(int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle) const;
    void BuildTileSlot(FTileSlot& Slot, int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle, bool bGallery);
    void BuildCar(ot::data::TrainSeries Series, double CenterM, double LengthM, bool Reverse, bool IsLead, bool OpenFrontWindshield, float Throttle, float Brake);
    void RebuildTrain(const ot::sim::Simulation& Sim, int View, int Gallery, float Throttle, float Brake);
    void UpdateRain(const FVector& AnchorCm, double NowSec);

    AActor* Scene = nullptr;
    UDirectionalLightComponent* SunLight = nullptr;
    UDirectionalLightComponent* FillLight = nullptr;
    USkyLightComponent* SkyLight = nullptr;
    UExponentialHeightFogComponent* FogComp = nullptr;
    UStaticMeshComponent* SkyDomeComp = nullptr;
    UMaterialInterface* PbrMaster = nullptr;

    UStaticMesh* Meshes[kNumMeshes] = {};
    UMaterialInstanceDynamic* Materials[kNumMats] = {};

    TArray<UInstancedStaticMeshComponent*> TrainChannels;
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
    FString CurrentTileAsset;

    int32 TotalTileSwaps = 0;
    double LastSwapMs = 0.0;
    double MaxSwapMs = 0.0;
};
