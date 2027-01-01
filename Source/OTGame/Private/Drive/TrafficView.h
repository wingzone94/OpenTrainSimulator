#pragma once
#include "CoreMinimal.h"
#include "TrafficPose.h"
class UInstancedStaticMeshComponent;
class USceneComponent;
class AActor;
struct FStreamableHandle;

// A bounded async cache with one reusable scene root. The consist never
// becomes a child of a tile, so a world origin change cannot cut it in two.
class FOTTraffic {
public:
    void Init(AActor* Scene);
    void Update(const ot::traffic::Encounter& Next,const ot::rail::Alignment& Line,const ot::rail::XY& Origin,double Head,bool Tunnel);
    void Close();
    // Both anchors are in the same scene frame as the visible train.
    bool SunriseAnchors(FVector& First,FVector& Second)const;
    // Request before scoring. Existing components retain the resolved meshes.
    bool PrepareFamily(int Id) {
        if(Id<0 || Id>=ot::traffic::Count)return false;
        Show(false);
        return Build(Id);
    }
    ot::traffic::Encounter Current;
    int Inspect=-1;
    float InspectM=18;
    int Missing=0;
    int Builds=0;
    double LastReadyMs=0.;
    bool Awaited=false; // a visible consist was still loading this frame
private:
    USceneComponent* Root=nullptr;
    UInstancedStaticMeshComponent* Parts[ot::traffic::PartsCount]={};
    UInstancedStaticMeshComponent* Fresh[13]={}; // sculpted bodies, PassingStock.h
    int Active=-1, Requested=-1;
    double RequestedAt=0.;
    TSharedPtr<FStreamableHandle> Request;
    bool PriorContent=false;
    bool Visible=false;
    void Show(bool Value);
    bool Build(int Id);
    bool BuildNewer(int Id);
    void PlaceNewer(const ot::rail::Alignment& Line,const ot::rail::XY& Origin,double Head);
};
