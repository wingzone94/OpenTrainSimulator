#pragma once
#include "CoreMinimal.h"
#include "Sim/OTSimulation.h"
#include "ConsistDatums.h"
#include "Alignment.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

// Scene owns all registered components. There is a single moving parent per train.
// A formation change edits instance lists, a driving command only rotates existing controls.
class FOTFleet {
public:
    static constexpr float RailZ=24.2f;
    void Init(AActor* InScene);
    static bool DoorsMayOpen(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line);
    static float DoorPosition(ot::sim::RunPhase Phase,bool Open,float Previous,float Dt);
    void Update(const ot::sim::Simulation& Sim,uint64 Session,int View,int Gallery,const FVector& Front,
                float Power,float Brake,bool Shadows,const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose);
    void PoseCoupling(AActor* Owner,int Model,const FVector& Face,const FRotator& Rotation,
                      float Power,float Brake,float Kmh,bool Shadows,bool DarkEnd=false,bool TokyoFirst=false);
    void HideCoupling();
    void MaskCab(bool Hidden);
    void SetHeadboard(int Page,bool Force=false);
    void SetEnvironment(const FLinearColor& Light,float Wet,float Tunnel);
    void Close();
    float Green4M=0, Green5M=0;
    int Series=1;
    bool DetailPreview=false;
    float PreviewNoseCm=1000.f,PreviewRoofCm=0.f;
    int PreviewStock=-1;
    int PreviewSlot=-1;
    // The vehicle hall shows a whole formation. The number tells one from the next.
    int PreviewTrain=-1;
    const std::vector<ot::data::PhysicalCar>* PreviewCars=nullptr;
    // Middle of each car of the hall's train, metres behind that of the first.
    TArray<float> PreviewCentres;
    float PreviewLengthM=0.f;
    // Isolated photo fixture. Never entered from the interactive selector.
    int ReviewRow=-1,LastReviewRow=-1;
    FString ReviewBody,ReviewBoard,ReviewBand;
    float ReviewHalfCm=1000.f;
    // Isolated scenery review flag; false in normal gameplay and fleet review.
    bool ReviewScenery=false;
    FVector ReviewCenter=FVector::ZeroVector;
    float ReviewRadius=100.f;
    float DoorOpen=0;
    int CutCar=-1;
    bool PriorContentProbe=false;
    int Missing=0;
    int HeadboardPage=-1;
    float Roll=0.f, Bounce=0.f;
    ot::game::expansion::LeadEngines Lead;
    bool HasUpper() const { return Green4M!=0.f; }
    static UStaticMesh* Load(const FString& Id);
    // Retain run-time geometry in the same scene-owned groups used for driving.
    UStaticMesh* PrepareTrainPiece(const FString& Id);
    static bool RuntimeBody(const char* Mesh);
private:
    struct FAttachment {
        UInstancedStaticMeshComponent* Batch=nullptr;
        int32 Index=0, Car=0;
        FTransform Local;
        float Centre=0.f;
        float Travel=0.f;
        int32 Side=0;
        float HalfBase=6.9f;
        bool WithinTaura=true;
        float Inset=.5f; // cm towards the centreline while open
        int32 Hinge=0; // KiHa 120, +1 near leaf and -1 far leaf
    };
    TArray<FAttachment> Attachments;
    // Each end moves as one panel, following the existing headboard instance.
    struct FClassPanel {
        UInstancedStaticMeshComponent* Plate=nullptr;
        UInstancedStaticMeshComponent* Letters=nullptr;
        int32 Anchor=-1;
        FTransform Offset=FTransform::Identity;
        float Width=0.f, Height=0.f;
    };
    FClassPanel ClassPanels[2];
    struct FFrontMark {
        UTextRenderComponent* Text=nullptr;
        int32 Anchor=-1;
        FTransform Offset=FTransform::Identity;
    };
    FFrontMark FrontMarks[14];
    int64 PanelCall=-1;
    int32 PanelKind=-1;
    void UpdateClassPanels(const ot::sim::Simulation& Sim,bool Preview);
    int YardStock=-1;
    bool YardDark=false,YardTokyoFirst=false;
    // Two EF63 on the downhill end between Yokokawa and Karuizawa.
    bool Bankers=false;
    bool FujiCabChanged=false;
    // The same pair at the head of an up train.
    struct FLeadUnit {UInstancedStaticMeshComponent* Batch;int32 Index;float Centre;};
    TArray<FLeadUnit> LeadUnits;
    int LeadShown=0;
    void PoseLead(const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose,double HeadM);
    void ClearStock();
    bool CurvedLast=false;
    // Instances remain referenced by registered mesh components.
    UMaterialInstanceDynamic* MetalMID=nullptr;
    UMaterialInstanceDynamic* GlassMID=nullptr;
    UMaterialInstanceDynamic* BranchGlassMID=nullptr;
    UMaterialInstanceDynamic* BranchDeskMID=nullptr;
    // Bodies of the branch stock by source material, with the daylight value.
    struct FBodySkin {UMaterialInterface* Source;UMaterialInstanceDynamic* Mid;FLinearColor Day;};
    TArray<FBodySkin> BodySkins;
    FLinearColor LastProbe=FLinearColor::Black;
    float LastWet=-1.f;
    int32 PlatformSide=-1;
    void Conform(const ot::rail::Alignment& Line,const ot::rail::Pose& CabPose,double HeadM,
                 int Side,float Fraction,int Cut,bool Rebuild);
    AActor* Scene=nullptr;
    USceneComponent* Root=nullptr;
    TMap<FString,UInstancedStaticMeshComponent*> Groups;
    UStaticMeshComponent *Needle=nullptr,*Main=nullptr,*PowerHandle=nullptr,*BrakeHandle=nullptr;
    UInstancedStaticMeshComponent* Batch(const FString& Id);
    void AddCar(ot::game::CarLayout Plan,float Centre,float Pitch,int Index,bool First,bool Last,bool TokyoFirst=false);
    void Assemble(const ot::sim::Simulation& Sim,int Gallery);
    UStaticMeshComponent *DemandPointer=nullptr,*RightController=nullptr;
    bool DualAxis=false;
    float SpeedScaleKmh=140.f;
    float NeedleBase=0.f;
    bool Cast=false, LeadingOnly=false;
    uint64 LastSession=0,LastTick=0;
    uint32 LastGeneration=0;
    int LastGallery=-2;
    bool LastDetailPreview=false;
    int Commuter=-1;
    bool Rapid521=false;
    bool WestSO=false;
    // Destination plate of a Sotetsu / Tokyu body beyond its own line.
    const TCHAR* FarSO=nullptr;
    int ClassSO=0, LastPreviewSlot=-1, LastPreviewTrain=-1;
    bool Exterior233=false,SouthUrawa=false,ForOkayama=false,Lakeside=false,ForNamba=false,ForHiroshima=false,ForShimonoseki=false;
    ot::game::expansion::Route RunRoute=ot::game::expansion::Route::None;
    const char* RunNote=""; // calling pattern of the driven service
    const TCHAR* BoardRole(int Model) const;
};
