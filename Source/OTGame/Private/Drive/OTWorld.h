#pragma once
#include "CoreMinimal.h"
#include "CabControl.h"
#include "FleetView.h"
#include "RailAudio.h"
#include "TrafficView.h"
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

// Preserve UE benchmark and saved IDs. The interactive picker exposes three choices.
inline EOTQualityPreset NextQuality(EOTQualityPreset Current,int Delta) {
    constexpr EOTQualityPreset Modes[]={EOTQualityPreset::Low,EOTQualityPreset::High,EOTQualityPreset::Ultra};
    const int Index=Current==EOTQualityPreset::Ultra?2:Current==EOTQualityPreset::High?1:0;
    return Modes[(Index+Delta+3)%3];
}

struct FOTGraphicsSettings {
    EOTQualityPreset Preset = EOTQualityPreset::Low;
    int32 ViewDistanceTiles = 3; // Ahead tiles (2..4)
    bool Shadows = false;
    int32 AntiAliasing = 2;      // 0=Off, 1=FXAA, 2=TAA
    int32 TextureQuality = 1;    // 0..3
    int32 ScreenPercentage = 100;
    bool RainDrops = true;
    int32 Foliage = 1; // 0 off, 1 standard, 2 dense
    bool VSync = false;
    int32 Resolution = 0; // 720p, 900p, 1080p, 1440p, 2160p
    int32 Reflections = 1; // off, environment, detailed
    int32 MaxFps = 0;            // 0 = uncapped

    static FOTGraphicsSettings FromPreset(EOTQualityPreset P);
};

// Original PBR right of way, 330 routed tile IDs and a seven-slot ring.
class FOTWorld {
public:
    ot::game::CabControl Cab;
    FOTFleet Fleet;
    FOTRailAudio Audio;
    FOTTraffic Traffic,FastLine,CityLine,CrossLine;
    const ot::traffic::Encounter& Nearby() const {
        if (CrossLine.Current.family>=0)return CrossLine.Current;
        if (FastLine.Current.family>=0)return FastLine.Current;
        if (CityLine.Current.family>=0)return CityLine.Current;
        return Traffic.Current;
    }
    bool Quiet=false;
    bool TitleCamera=false;
    // Explicit photo tests only. Neither the rider nor the replay camera sets this.
    int32 PlantCamera=-1;
    int32 BoardCamera=-1;
    float GalleryElevation=320.f;
    bool Inspect=false;
    bool ShowRuler=false;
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
    static constexpr int32 kTilePoolSlots = 7; // [Cell-1 .. Cell+4] plus one hidden staging slot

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

    // Reusable batches per 500 m cell. Keep the order in sync with LandscapeNames.
    enum ETileChannel : int32 {
        TC_Ground=0, TC_Calib1m,
        TC_Track,TC_Gantry,TC_Line,TC_Signal,TC_Target,
        TC_Fence,TC_Margin,TC_Pole,TC_HomeA,TC_HomeB,TC_HomeC,
        TC_Apart,TC_Office,TC_Shed,TC_Oak,TC_Elm,TC_Shrub,TC_Hill,
        TC_Platform,TC_Shelter,TC_Bench,TC_Board,TC_Bridge,TC_Bore,TC_Portal,
        TC_WayTrack,TC_WayWire,TC_WayMast,TC_WayBrick,TC_WayStone,TC_WayShaft,
        TC_WayStop,TC_WayBank,TC_WayGrass,TC_WayRoad,TC_WayFlyover,TC_WayDeck,TC_WayGate,TC_WayMotor,
        TC_WayCrest,TC_WayWing,TC_WayVerge,TC_WayLawn,TC_WayBed,
        TC_TokyoDeck,TC_TokyoPier,TC_LeafOak,TC_LeafElm,TC_LeafBush,TC_LeafGrass,TC_LeafSedge,TC_LeafBank,TC_LeafVine,
        kNumTileChannels
    };

    struct FTileSlot {
        int32 AssignedCell = -999999;
        uint64 AssignedSession = 0;
        bool bGalleryMode = false;
        TArray<UInstancedStaticMeshComponent*> Channels;
        USceneComponent* Root=nullptr;
        TArray<FTransform> Instances[kNumTileChannels];
        TArray<class UTextRenderComponent*> Signs;
        bool Visible=false;
        int32 NextChannel=kNumTileChannels;
    };

    UMaterialInstanceDynamic* CreatePbrMat(UObject* Outer, const TCHAR* Family, FLinearColor Tint,
                                           float UVU = 1.f, float UVV = 1.f, float RoughScale = 1.f,
                                           float MetalScale = 1.f, FLinearColor Emissive = FLinearColor::Black,
                                           float EmissiveStr = 0.f);
    void AddInst(TArray<UInstancedStaticMeshComponent*>& Target, int32 Channel, FVector CenterM, FVector Scale, FRotator Rot = FRotator::ZeroRotator);
    FString ResolveTileAssetId(int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle) const;
    void BuildTileSlot(FTileSlot& Slot, int32 Cell, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle, bool bGallery, bool Stage=false);
    void SubmitChannels(FTileSlot& Slot,int32 Budget);
    TArray<FTransform> RainTransforms;
    void UpdateRain(const FVector& AnchorCm, double NowSec);

    AActor* Scene = nullptr;
    UDirectionalLightComponent* SunLight = nullptr;
    UDirectionalLightComponent* FillLight = nullptr;
    USkyLightComponent* SkyLight = nullptr;
    UExponentialHeightFogComponent* FogComp = nullptr;
    UStaticMeshComponent* SkyDomeComp = nullptr;
    UMaterialInterface* PbrMaster = nullptr;
    FLinearColor ProbeLight=FLinearColor::White;
    UMaterialInstanceDynamic* SkyMaterial = nullptr;
    UMaterialInstanceDynamic* Landscape = nullptr;
    UMaterialInstanceDynamic* PermanentWay = nullptr;
    bool LayoutDirty=true;
    ot::rail::Alignment Line;
    bool IsTunnel=false;
    float SunDay=0.f,FillDay=0.f,SkyDay=0.f,DarkAdaptation=-1.f;
    void SetTunnelLight(float Depth);

    UStaticMesh* Meshes[kNumMeshes] = {};
    UMaterialInstanceDynamic* Materials[kNumMats] = {};

    UInstancedStaticMeshComponent* RainBatch = nullptr;
    FTileSlot TilePool[kTilePoolSlots];

    uint64 Session = 0;
    int32 CurrentCell = -999999;
    int32 PreviousGallery = -2;
    int32 PreviousView = -1;
    uint32 Formation = 0;
    EOTTimeOfDay ActiveTime = EOTTimeOfDay::Day;
    EOTWeather ActiveWeather = EOTWeather::Clear;
    FOTGraphicsSettings ActiveQuality;
    FString CurrentTileAsset;

    int32 TotalTileSwaps = 0;
    double LastSwapMs = 0.0;
    double MaxSwapMs = 0.0;
};
