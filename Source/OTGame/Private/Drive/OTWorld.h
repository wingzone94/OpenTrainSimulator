#pragma once
#include "EyeAdaptation.h"
#include "CoreMinimal.h"
#include "UObject/GCObject.h"
#include "CabControl.h"
#include "GraphicsSettings.h"
#include "TrainWeather.h"
#include "FleetView.h"
#include "UnoCoupling.h"
#include "PlatformView.h"
#include "RailAudio.h"
#include "RoadTraffic.h"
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
class UTexture2D;

enum class EOTTimeOfDay : int32 { Morning = 0, Day = 1, Evening = 2, Night = 3 };
// Original PBR right of way, 330 routed tile IDs and a seven-slot ring.
class FOTWorld final : public FGCObject {
public:
    // This scene lives in a plain C++ session. Outer alone does not keep
    // materials alive while their mesh or weather is off screen.
    void AddReferencedObjects(FReferenceCollector& Collector) override;
    FString GetReferencerName() const override { return TEXT("OpenTrain drive scene"); }
    int32 BeginMenuGCProbe(TArray<TWeakObjectPtr<UObject>>& Controls) const;
    ot::game::CabControl Cab;
    FOTFleet Fleet,Waiting;
    uint64 LeadStopTick=0;
    bool LinkContact=false,LinkScene=false;
    FOTPlatformView Platforms;
    int32 GateCamera=-1;
    FOTRailAudio Audio;
    bool ShortTurn=false;
    ot::traffic::KosugiClock KosugiTime;
    uint64 NaganoStart=0,NaganoSession=0;
    FOTTraffic Traffic,FastLine,CityLine,CrossLine,CommuterLine;
    ot::traffic::Sightings Seen;
    const ot::traffic::Encounter& Nearby() const {
        if (CommuterLine.Current.family>=0 && std::abs(CommuterLine.Current.distance)<85.f)
            return CommuterLine.Current;
        if (CrossLine.Current.family>=0)return CrossLine.Current;
        if (FastLine.Current.family>=0)return FastLine.Current;
        if (CityLine.Current.family>=0)return CityLine.Current;
        return CommuterLine.Current.family>=0 ? CommuterLine.Current : Traffic.Current;
    }
    bool Quiet=false;
    int AnnouncementMode=0;
    bool TitleCamera=false;
    // Turns the title view so that the train clears the selection columns.
    float TitleShift=0.f;
    bool PreviewPractice=false;
    // Sets the train beside the list of the vehicle hall, as part of the
    // viewing distance. Zero everywhere else.
    float ShowShift=0.f;
    int ShowCar=0; // of the vehicle hall, from the leading end
    // Explicit photo tests only. Neither the rider nor the replay camera sets this.
    int32 PlantCamera=-1;
    int32 BoardCamera=-1;
    // Free photo lens relative to the front of the train (BoardCamera 40).
    FVector LensEye=FVector::ZeroVector,LensAim=FVector::ZeroVector;
    float MeetCameraM=-1.f;
    int32 BranchSeenIndex=INDEX_NONE;
    int32 RegionalSeen=0;
    int32 EbinaLocalType=-1,EbinaCars=0;
    double EbinaFrontM=0.;
    float GalleryElevation=320.f;
    bool Inspect=false;
    bool ShowRuler=false;
    void Init(UWorld* World,bool SoundOnly=false);
    void UpdateOfflineAudio(const ot::sim::Simulation& Sim,uint64 Generation,float Throttle,float Brake);
    void ApplyEnvironment(EOTTimeOfDay Time, EOTWeather Weather);
    void ApplyQuality(const FOTGraphicsSettings& Settings);
    bool UsesBakedShadows() const;
    const ot::rail::Alignment& DisplayAlignment() const { return Line; }
    bool DynamicShadows() const { return ActiveQuality.Shadows; }
    void ApplyDiagnostic(int Shadows,float InstanceScale,float MeshScale,bool NoBloom);
    void Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, const ot::data::ScenarioBundle* Bundle,
                uint64 Generation, int View, int Gallery, float Angle, float Radius,
                float Throttle = 0.f, float Brake = 0.f,const ot::game::UnoCoupling* Link=nullptr);
    void Close();

    int32 TileSwapCount() const { return TotalTileSwaps; }
    double LastTileSwapMs() const { return LastSwapMs; }
    double MaxTileSwapMs() const { return MaxSwapMs; }
    int32 ActiveCell() const { return CurrentCell; }
    double PlacementMs=0.,SubmissionMs=0.,AsyncReadyMs=0.;
    int32 AssetWaits=0,RegistrationCount=0;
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
        MatSignalAmber,
        MatSkyDome,
        MatLand,
        MatPave,MatGravel,MatBrick,MatTimber,MatRender,MatRedRoof,MatSheet,MatPaleGreen,MatPaleBlue,MatPane,MatInox,MatTrim,MatTobu,MatRubber,MatLED,
        MatFalling, // rain and snow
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
        TC_Ground=0, TC_Calib1m, TC_Viaduct, TC_Pave, TC_Gravel,
        TC_Track,TC_Gantry,TC_Line,TC_Signal,TC_Target,
        TC_Fence,TC_Margin,TC_Pole,TC_HomeA,TC_HomeB,TC_HomeC,
        TC_Apart,TC_Office,TC_Shed,TC_Oak,TC_Elm,TC_Shrub,TC_Hill,
        TC_Platform,TC_Shelter,TC_Bench,TC_Board,TC_Bridge,TC_Bore,TC_Portal,
        TC_WayTrack,TC_WayWire,TC_WayMast,TC_WayBrick,TC_WayStone,TC_WayShaft,
        TC_WayStop,TC_WayBank,TC_WayGrass,TC_WayRoad,TC_WayFlyover,TC_WayDeck,TC_WayGate,TC_WayMotor,
        TC_WayCrest,TC_WayWing,TC_WayVerge,TC_WayLawn,TC_WayBed,
        TC_TokyoDeck,TC_TokyoPier,
        TC_SubTube,TC_SubSlab,TC_SubHall,TC_SubTokyo,TC_SubIsland,TC_SubStair,
        TC_SubCut,TC_SubGate,TC_SubEnd,TC_SubBracket,TC_SubStanding,TC_SubCeiling,TC_StationName,TC_LocalName,
        TC_TamaTruss,TC_TamaBed,TC_TamaGirder,TC_TamaPier,TC_TamaWater,TC_TamaShore,TC_TamaTower,TC_TamaBlock,TC_TamaRow,
        TC_TownFlat3,TC_TownFlat5,TC_TownFlat5B,TC_TownFlat8,TC_TownFlat8B,TC_TownFlat11,TC_TownFlat15,TC_TownFlat28,TC_TownOffice3,TC_TownOffice6,TC_TownOffice10,TC_TownOffice22,TC_TownSchool,TC_TownWorks,TC_TownHomeW,TC_TownHomeC,TC_TownHomeF,TC_TownWall,TC_TownBlueGantry,TC_TownGirder,TC_TownHighway,
        TC_LeafOak,TC_LeafElm,TC_LeafBush,TC_LeafGrass,TC_LeafSedge,TC_LeafBank,TC_LeafVine,
        // Parked engines, then plain cubes in more colours than the first five.
        TC_ParkEnd,TC_ParkRear,TC_Timber,TC_Render,TC_RedRoof,TC_Sheet,TC_PaleGreen,TC_PaleBlue,TC_Glass,TC_Inox,TC_Trim,TC_Tobu,TC_Rubber,TC_LED,
        TC_VineRow,TC_VillageHouse,TC_Grove,
        kNumTileChannels
    };

    struct FTileSlot {
        int32 AssignedCell = -999999;
        uint64 AssignedSession = 0;
        bool bGalleryMode = false;
        TArray<UInstancedStaticMeshComponent*> Channels;
        USceneComponent* Root=nullptr;
        TArray<FTransform> Instances[kNumTileChannels];
        struct FHead { FTransform Base; double Metres; bool Adjacent; int Call=-1; bool Approach=false; };
        TArray<FHead> Heads;
        UInstancedStaticMeshComponent* Lamps[3]={};
        int32 LastRelease=-1;
        TArray<class UTextRenderComponent*> Signs;
        UMaterialInstanceDynamic* StationPanel=nullptr;
        UMaterialInstanceDynamic* LocalPanel=nullptr;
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
    void UpdatePrecipitation(const FVector& AnchorCm,float YawDeg,double NowSec,double HeadMetres);

    AActor* Scene = nullptr;
    UDirectionalLightComponent* SunLight = nullptr;
    UDirectionalLightComponent* FillLight = nullptr;
    USkyLightComponent* SkyLight = nullptr;
    UExponentialHeightFogComponent* FogComp = nullptr;
    UStaticMeshComponent* SkyDomeComp = nullptr;
    UStaticMeshComponent* PeakParts[2] = {}; // slope and snow of the volcano on the horizon
    void UpdatePeak(const FVector& FrontCm,double HeadM,bool Hidden);
    UMaterialInterface* PbrMaster = nullptr;
    FLinearColor ProbeLight=FLinearColor::White;
    UMaterialInstanceDynamic* SkyMaterial = nullptr;
    // The skydome and the river sample the same three images. FGCObject
    // retains the inactive images too, including across a menu GC.
    enum ESkyImage { ClearSky, OvercastSky, SunsetSky, SkyImageCount };
    UTexture2D* SkyTextures[SkyImageCount] = {};
    UMaterialInstanceDynamic* River = nullptr;
    UMaterialInstanceDynamic* Landscape = nullptr;
    UMaterialInstanceDynamic* PermanentWay = nullptr;
    bool LayoutDirty=true;
    ot::rail::Alignment Line;
    uint64 OfflineTick=0;
    void UpdateAudio(const ot::sim::Simulation& Sim,uint64 Generation,float Throttle,float Brake,
                     bool Cabin,bool Gallery,bool Tunnel,double HeadM,float Rumble,
                     const ot::traffic::Encounter& Other);
    bool IsTunnel=false;
    bool SunTurned=false; // lights the other track's train in the hall
    float SunDay=0.f,FillDay=0.f,SkyDay=0.f,DarkAdaptation=-1.f;
    ot::present::EyeAdaptation Eye4Hdr;
    float PlatformLight=-1.f;
    bool SkyInitialized=false;
    float StormLight=-1.f;
    void SetTunnelLight(float Depth,float Station,float Flash);

    UStaticMesh* Meshes[kNumMeshes] = {};
    UMaterialInstanceDynamic* Materials[kNumMats] = {};

    UInstancedStaticMeshComponent* BranchParts[12]={};
    TSharedPtr<FStreamableHandle> BranchLoad;
    int LoadedBranch=0,BranchStyle=-1;
    UInstancedStaticMeshComponent* RoadParts[ot::road::VehicleCount]={};
    TSharedPtr<FStreamableHandle> RoadLoad;
    std::vector<ot::road::Site> RoadSites;
    bool RoadRequested=false,RoadReady=false;
    int RoadBlock=MIN_int32;
    uint64 RoadGeneration=0;
    UInstancedStaticMeshComponent* HapiParts[13]={};
    TSharedPtr<FStreamableHandle> HpLoad;
    UInstancedStaticMeshComponent* SoParts[9][6]={};
    UInstancedStaticMeshComponent* SoYard[4]={};
    UInstancedStaticMeshComponent* EbinaParts[4]={};
    int LoadedEbina=-1;
    int YardDirection=0;
    bool YardVisible=false,SoCurved[9]={};
    bool SoPrepared=false,SoVisible[9]={};
    bool SoRequested=false,HFPrepared=false;
    UInstancedStaticMeshComponent* HFParts[12]={};
    TSharedPtr<FStreamableHandle> SoLoad;
    int HapiStyle=-1,HapiCars=0;
    bool HpRequested=false;
    int PassageStep=-1;
    UInstancedStaticMeshComponent* Passage[2]={};
    void HidePassage();
    void ShowSunrisePassage(const FVector& First,const FVector& Second,float Progress);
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
