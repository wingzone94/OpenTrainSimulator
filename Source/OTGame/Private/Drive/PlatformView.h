#pragma once
#include "CoreMinimal.h"
#include "Alignment.h"
#include "Sim/OTSimulation.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class FOTPlatformView {
    enum EPart : int32 { Cabinet,Leaf,Tower,Lift,Ropes,Parts };
    struct FMovement {
        int32 Index;
        FTransform Closed,Opened;
    };
    struct FBank {
        UInstancedStaticMeshComponent* Mesh=nullptr;
        TArray<FMovement> Motion;
        TArray<FTransform> Poses;
        void Add(const FTransform& Closed,const FTransform* Open=nullptr);
        void Apply(float Fraction);
    };
    struct FSection {
        USceneComponent* Root=nullptr;
        FBank Bank[Parts];
        int32 Cell=INT32_MIN;
        uint64 Session=0;
        uint32 Generation=0;
        int32 Slots=0,Active=0,Fixed=0,Station=-1,Faces=0;
        float Last=-1.f;
        bool Visible=false,Serves=false,Bound=false;
        void Rebuild(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line,
                     ot::rail::GateSite Site,uint64 Id,int32 StationId);
    };
    // Two rolling sections suffice for the minimum 600 m station interval.
    static constexpr int32 SectionCount=5;
    FSection Sections[SectionCount];
    int32 Current=-1;
public:
    int32 Kind=0,Slots=0,Active=0,Fixed=0,Missing=0;
    float Fraction=0.f;
    bool Misaligned=false;
    void Init(AActor* Scene,UMaterialInstanceDynamic* Surface);
    void Update(const ot::sim::Simulation& Sim,const ot::rail::Alignment& Line,
                uint64 Id,double Head,int32 Cell,ot::rail::XY Origin,float DoorOpen);
    bool Inspect(int32& Moved)const;
    void Close(){*this=FOTPlatformView{};}
};
