#pragma once
#include "CoreMinimal.h"
#include "Sim/OTSimulation.h"
#include "CarLayout.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

// Scene owns all registered components. There is a single moving parent per train.
// A formation change edits instance lists, a driving command only rotates existing controls.
class FOTFleet {
public:
    static constexpr float RailZ=24.2f;
    void Init(AActor* InScene);
    void Update(const ot::sim::Simulation& Sim,uint64 Session,int View,int Gallery,const FVector& Front,
                float Power,float Brake,bool Shadows);
    void Close();
    float Green4M=0, Green5M=0;
    int Series=1;
    float DoorOpen=0;
    int CutCar=-1;
    int Missing=0;
    float Roll=0.f, Bounce=0.f;
    bool HasUpper() const { return Green4M!=0.f; }
    static UStaticMesh* Load(const FString& Id);
private:
    struct FLeaf {
        UInstancedStaticMeshComponent* Batch=nullptr;
        int32 Index=0, Car=0;
        FVector Closed;
        float Travel=0;
        FRotator Rot;
    };
    TArray<FLeaf> Leaves;
    AActor* Scene=nullptr;
    USceneComponent* Root=nullptr;
    TMap<FString,UInstancedStaticMeshComponent*> Groups;
    UStaticMeshComponent *Needle=nullptr,*Main=nullptr,*PowerHandle=nullptr,*BrakeHandle=nullptr;
    UInstancedStaticMeshComponent* Batch(const FString& Id);
    void AddCar(ot::game::CarLayout Plan,float Centre,float Pitch,int Index,bool First,bool Last);
    void Assemble(const ot::sim::Simulation& Sim,int Gallery);
    void Slide(float Fraction,int Cut);
    float NeedleBase=0.f;
    bool Cast=false, LeadingOnly=false;
    uint64 LastSession=0,LastTick=0;
    uint32 LastGeneration=0;
    int LastGallery=-2;
};
