#pragma once
#include "CoreMinimal.h"
#include "TrafficPlan.h"
class UInstancedStaticMeshComponent;
class USceneComponent;
class AActor;
struct FStreamableHandle;

// A bounded async cache with one reusable scene root. The consist never
// becomes a child of a tile, so a world origin change cannot cut it in two.
class FOTTraffic {
public:
    void Init(AActor* Scene);
    void Update(const ot::traffic::Encounter& Next,const FVector& FrontCm,bool Tunnel,float Heading);
    void Close();
    ot::traffic::Encounter Current;
    int Inspect=-1;
    float InspectM=18;
    int Missing=0;
    int Builds=0;
private:
    USceneComponent* Root=nullptr;
    UInstancedStaticMeshComponent* Parts[ot::traffic::Roles]={};
    int Active=-1, Requested=-1;
    TSharedPtr<FStreamableHandle> Request;
    bool Visible=false;
    void Show(bool Value);
    bool Build(int Id);
};
