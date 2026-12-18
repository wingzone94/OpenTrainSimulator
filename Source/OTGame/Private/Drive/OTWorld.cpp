#include "OTWorld.h"
#include "Camera/CameraActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <cmath>

namespace {
enum Paint { Ground, Steel, Wood, Concrete, White, Navy, Cream, Blue, Grey, Glass, Yellow, Green, Red, Seat, Train };
const FColor Colors[] = {
    {94,126,91},{110,123,133},{96,75,60},{169,165,151},{243,235,222},
    {33,57,98},{230,211,173},{30,119,177},{175,183,191},{25,49,64},
    {244,193,45},{69,196,109},{190,72,50},{47,94,116}
};
}

void FOTWorld::Init(UWorld* World) {
    Scene = World->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Scene);
    Scene->SetRootComponent(Root);
    Root->RegisterComponent();
    auto* Light = NewObject<UDirectionalLightComponent>(Scene);
    Light->SetWorldRotation(FRotator(-43, 28, 0));
    Light->SetCastShadows(false);
    Light->SetIntensity(4);
    Light->RegisterComponent();
    auto* Fill = NewObject<UDirectionalLightComponent>(Scene);
    Fill->SetWorldRotation(FRotator(-25, -145, 0));
    Fill->SetCastShadows(false);
    Fill->SetIntensity(2);
    Fill->RegisterComponent();
    auto* Fog = NewObject<UExponentialHeightFogComponent>(Scene);
    Fog->SetFogDensity(0.015f);
    Fog->SetFogInscatteringColor(FLinearColor(0.41f,0.62f,0.82f));
    Fog->RegisterComponent();
    auto* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Mesh || !Base) return;
    for (int i=0; i<2; ++i) {
        for (const auto Color : Colors) {
            auto* Batch = NewObject<UInstancedStaticMeshComponent>(Scene);
            Batch->SetupAttachment(Root);
            Batch->SetStaticMesh(Mesh);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetCastShadow(false);
            auto* Mat = UMaterialInstanceDynamic::Create(Base, Batch);
            Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
            Batch->SetMaterial(0, Mat);
            Batch->RegisterComponent();
            Batches.Add(Batch);
        }
    }
}

void FOTWorld::Close() {
    if (Scene) Scene->Destroy();
    Scene = nullptr;
    Batches.Empty();
}

void FOTWorld::Box(int Color, FVector Center, FVector Size, float Yaw) {
    Batches[Color]->AddInstance(FTransform(FRotator(0,Yaw,0), Center * 100.f, Size));
}

void FOTWorld::Car(ot::data::TrainSeries Series, double Center, double Length, bool Reverse) {
    using S = ot::data::TrainSeries;
    const bool Classic = Series == S::Series113;
    const int Body = Classic ? Cream : Grey;
    const int Band = Classic ? Navy : Blue;
    auto Part = [&](int Color, double X, double Y, double Z, double L, double W, double H) {
        Box(Train+Color, FVector(Center+(Reverse ? -X : X),Reverse ? -Y : Y,Z), FVector(L,W,H));
    };
    Part(Body,0,0,1.3,Length-.32,2.86,.44);
    Part(Body,0,0,3.65,Length-.32,2.86,.3);
    Part(Steel,0,0,3.95,6,1.5,.3);
    Part(Glass,0,0,.83,Length-1,2.3,.45);
    for (int Sign : {-1,1}) {
        Part(Steel,Sign*(Length/2-3),0,.43,2.9,2.6,.7);
        Part(Band,0,Sign*1.43,1.72,Length-.31,.08,.42);
        Part(Series == S::SeriesE235_1000 ? White : Cream,0,Sign*1.43,3.37,Length-.32,.09,.27);
        Part(Seat,0,Sign*1.05,1.82,Length-6,.59,.5);
        const int Doors = Classic ? 3 : 4;
        for (int i=0; i<Doors; ++i)
            Part(Body, (i+.5)*Length/Doors-Length/2, Sign*1.4,2.57,1.4,.08,1.32);
        for (int i=-5;i<=5;++i)
            Part(Body,i*Length/11,Sign*1.39,2.57,.14,.15,1.32);
        Part(Body, Sign*(Length/2-.22),0,1.81,.14,2.8,.6);
        Part(Band, Sign*(Length/2-.22),0,3.31,.14,2.8,.38);
        for (int Side : {-1,1}) {
            Part(Band,Sign*(Length/2-.22),Side*1.32,2.61,.19,.2,1.12);
            Part(White,Sign*(Length/2-.13),Side*1.06,1.87,.09,.27,.18);
        }
    }
    Part(Glass,Length/2-.6,0,1.98,.58,2.25,.42);
}

void FOTWorld::Update(ACameraActor* Camera, const ot::sim::Simulation& Sim, uint64 Generation,
                      int View, int Gallery, float Angle, float Radius) {
    if (Batches.Num() != 2*Train || !Camera) return;
    const auto& S = Sim.currentSnapshot();
    const double Head = Gallery < 0 ? S.pathM : 0;
    const int Cell = int(Head/500);
    const double Origin = Cell*500.;
    if (Session != Generation || Section != Cell || PreviousGallery != Gallery) {
        for (int i=0;i<Train;++i) Batches[i]->ClearInstances();
        Box(Ground,{500,0,-.55},{2500,800,1});
        for (float Y : {0.f,4.f}) {
            Box(Concrete,{500,Y,-.05},{2300,3.5,.14});
            for (float Side : {-.535f,.535f}) Box(Steel,{500,Y+Side,.12},{2300,.08,.16});
            for (int i=-880;i<2400;++i) Box(Wood,{i*.68f,Y,.04},{.19,2.36,.14});
            Box(Steel,{500,Y,5.7},{2300,.03,.03});
        }
        for (int i=-600;i<=1600;i+=50) {
            Box(Steel,{float(i),6.7,3.6},{.18,.18,7.2});
            Box(Steel,{float(i),3,6.2},{.11,8,.11});
            const int N = int(Origin)+i+1000;
            float H = 4+(N/50*17)%19;
            Box((N%150) ? Concrete : White,{float(i),21.f+N%31,H/2},{14,13,H});
            Box(Green,{float(i),-18.f-N%13,3},{4,5,6});
            if (i%500 == 0) {
                Box(Steel,{float(i),-2.1,2},{.09,.09,4});
                Box(Glass,{float(i),-2.1,4},{.4,.5,1});
                Box(Green,{i-.22f,-2.1,4.25},{.1,.3,.3});
            }
        }
        for (double Stop : Sim.resolvedPath().cumulativeM) {
            float X = float(Stop-Origin);
            if (X < -600 || X > 1900) continue;
            Box(Concrete,{X-140,-5,0.6},{320,6,1.2});
            Box(Yellow,{X-140,-2.45,1.22},{320,.38,.05});
            Box(Steel,{X-140,-5,5},{310,6,.2});
            for (int i=0;i<300;i+=20) Box(White,{X-i,-5,3},{.25,.25,4});
            Box(Yellow,{X,-1.8,1.9},{.15,.27,1.1});
        }
        Section = Cell;
    }
    if (Session != Generation || Formation != S.generation || PreviousGallery != Gallery) {
        for (int i=Train;i<2*Train;++i) Batches[i]->ClearInstances();
        if (Gallery >= 0) Car(static_cast<ot::data::TrainSeries>(Gallery),0,20,false);
        else {
            double Offset = 0;
            for (const auto& C : Sim.resolvedFormation().cars) {
                Car(C.series,-Offset-C.lengthM/2,C.lengthM,C.reversed);
                Offset += C.lengthM;
            }
        }
        Session = Generation;
        Formation = S.generation;
        PreviousGallery = Gallery;
    }
    const FVector Front(float((Head-Origin)*100.),0,0);
    for (int i=Train;i<2*Train;++i) Batches[i]->SetRelativeLocation(Front);
    FVector Eye(-135,-49,268), Aim(10000,0,130);
    if (View==1) { Eye = FVector(-2550,1150,790); Aim = FVector(-830,0,210); }
    if (View==2) { Eye = FVector(-970,0,266); Aim = FVector(-530,720,234); }
    if (Gallery>=0) {
        Eye = FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),510);
        Aim = FVector(0,0,196);
    }
    Camera->SetActorLocationAndRotation(Front+Eye,(Aim-Eye).Rotation());
}
