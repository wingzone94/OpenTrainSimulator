// Load the five Hokuriku appearances on entering the corridor. Fixed-step
// movement and the 500 m scenery pool never block for a passing train.
{
    const bool OnHP=!bGallery && ot::game::hapi::active(Sim.service().id);
    const TCHAR* const AssetsHP[]={
        TEXT("R521_M"),TEXT("R521_T"),TEXT("R521_Door"),TEXT("HF_Band"),TEXT("HF_Leaf"),
        TEXT("HF_Head"),TEXT("HF_Tail"),TEXT("JR521_Band"),TEXT("JR521_Leaf"),
        TEXT("IR521_Band"),TEXT("IR521_Leaf"),TEXT("HF_South"),
        TEXT("RSO_J681_End"),TEXT("RSO_J681_Mid"),TEXT("RSO_J681_Pan"),TEXT("RSO_J681_Rear"),
        TEXT("RSO_J683_End"),TEXT("RSO_J683_Mid"),TEXT("RSO_J683_Pan"),TEXT("RSO_J683_Rear"),
        TEXT("RSO_B3F510_End"),TEXT("RSO_B3Koki_Mid"),TEXT("RSO_B3Koki_Pan"),TEXT("RSO_B3Koki_Rear"),TEXT("RSO_B3Koki_Upper")
    };
    auto RefHP=[](const TCHAR* NameHP){
        return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/SM_OT_%s.SM_OT_%s"),NameHP,NameHP));
    };
    if(OnHP && !HpRequested){
        TArray<FSoftObjectPath> PathsHP;
        for(auto* KeyHP:AssetsHP)PathsHP.Add(RefHP(KeyHP));
        HpRequested=true;
        HpLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(PathsHP);
        if(!HpLoad.IsValid())++Fleet.Missing;
    }
    if(OnHP && !HFPrepared && HpLoad.IsValid() && HpLoad->HasLoadCompleted()){
        HFPrepared=true;
        for(int i=0;i<25;++i){
            auto* MeshHP=Cast<UStaticMesh>(RefHP(AssetsHP[i]).ResolveObject());
            if(!MeshHP){++Fleet.Missing;UE_LOG(LogTemp,Error,TEXT("Missing stock %s"),AssetsHP[i]);}
            auto* Part=NewObject<UInstancedStaticMeshComponent>(Scene);
            Part->SetupAttachment(Scene->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetVisibility(false);
            Part->SetStaticMesh(MeshHP);
            Part->RegisterComponent();
            if(i<12)HFParts[i]=Part;
            else HapiParts[i-12]=Part;
        }
    }
    const ot::game::hapi::Meet* ActiveHP=nullptr;
    double TrainM=0;
    if(OnHP && HFPrepared){
        const bool RapidHP=Sim.service().id=="svc_hp_1023m";
        for(const auto& Train:ot::game::hapi::Meets){
            if(Train.at>Sim.resolvedPath().totalLengthM)continue;
            const double M=ot::game::hapi::front(Train,S.tick/60.,RapidHP);
            if(M-HeadM>900. || M-HeadM< -ot::game::hapi::length(Train)-120.)continue;
            ActiveHP=&Train;
            RegionalSeen|=1<<Train.style;
            AudibleTrain(M-HeadM,Train.kmh,float(ot::game::hapi::length(Train)),Train.style<3?2:Train.style==5?1:3);
            TrainM=M;
            break;
        }
    }
    if(HFPrepared){
        const int StyleHP=ActiveHP?ActiveHP->style:-1;
        if(HapiStyle!=StyleHP || (ActiveHP && HapiCars!=ActiveHP->cars)){
            for(auto* Part:HFParts){Part->ClearInstances();Part->SetVisibility(StyleHP>=0 && StyleHP<3);}
            for(auto* Part:HapiParts){Part->ClearInstances();Part->SetVisibility(StyleHP>=3);}
            HapiStyle=StyleHP;HapiCars=ActiveHP?ActiveHP->cars:0;
        }
        if(ActiveHP){
            // Each rigid car follows its own bogie chord, including the
            // coloured leaves. Never rotate a nine-car consist as one object.
            int InstancesHP[25]={};
            auto PlaceHP=[&](int i,const FTransform& F){
                auto* Part=i<12?HFParts[i]:HapiParts[i-12];
                const int Instance=InstancesHP[i]++;
                if(Instance>=Part->GetInstanceCount())Part->AddInstance(F);
                else Part->UpdateInstanceTransform(Instance,F,false,false,true);
            };
            auto PoseHP=[&](double M){
                const auto TrainPose=Line.car(M,Line.opposite(M));
                const FVector Pos=Cm(TrainPose.p-Origin)+FVector(0,0,float(Line.carHeight(M)*100.)+FOTFleet::RailZ);
                return FTransform(FRotator(float(Line.carPitch(M)),float(TrainPose.axis.degrees()),0),Pos);
            };
#include "HFPassing.inl"
            if(StyleHP>=3){
                double AlongHP=TrainM;
                for(int car=0;car<HapiCars;++car){
                    const bool TailHP=car==HapiCars-1;
                    const bool GoodsHP=StyleHP==5;
                    const float PitchHP=GoodsHP?(car?20.4f:19.8f):car==0 || TailHP?21.1f:20.5f;
                    const int Piece=car==0?0:TailHP?3:GoodsHP?(car%7==4?4:car%3==0?2:1):(car%3==1)?2:1;
                    const FTransform LocalHP(FRotator(0,TailHP?0:180,0),FVector::ZeroVector);
                    PlaceHP(12+4*(StyleHP-3)+Piece,LocalHP*PoseHP(AlongHP+PitchHP*.5));
                    AlongHP+=PitchHP;
                }
            }
            for(int i=0;i<25;++i)if(InstancesHP[i])
                (i<12?HFParts[i]:HapiParts[i-12])->MarkRenderStateDirty();
        }
    }
}
