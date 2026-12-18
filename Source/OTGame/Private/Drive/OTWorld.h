#pragma once
#include "CoreMinimal.h"
#include "Sim/OTSimulation.h"

class ACameraActor;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;

// M5 prototype. Instance batches are owned by the scene actor.
class FOTWorld {
public:
    void Init(UWorld* World);
    void Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, uint64 Generation,
                int View, int Gallery, float Angle, float Radius);
    void Close();
private:
    void Box(int Color, FVector Center, FVector Size, float Yaw = 0);
    void Car(ot::data::TrainSeries Series, double Center, double Length, bool Reverse);
    AActor* Scene = nullptr;
    TArray<UInstancedStaticMeshComponent*> Batches;
    uint64 Session = 0;
    int Section = -999, PreviousGallery = -2;
    uint32 Formation = 0;
};
