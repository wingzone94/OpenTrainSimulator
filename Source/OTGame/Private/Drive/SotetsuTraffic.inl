{
    namespace so=ot::game::sotetsu;
    const auto& ServiceSO=Sim.service();
    const bool OnSO=!bGallery && so::active(ServiceSO.id);
    const bool EbinaThrough=!bGallery && Line.ebinaThrough();
    const bool EbinaArea=OnSO || EbinaThrough;
    const TCHAR* RolesSO[]={TEXT("End"),TEXT("Mid"),TEXT("Pan"),TEXT("Rear"),TEXT("Inland"),TEXT("City")};
    const TCHAR* YardNames[]={TEXT("RSO_EbinaBlue_Cab"),TEXT("RSO_EbinaBlue_Mid"),
                               TEXT("RSO_EbinaRed_Cab"),TEXT("RSO_EbinaRed_Mid")};
    // Four vehicles must be ready at the platform, before the first
    // playable frame. Resolve with the player consist (also on a preview),
    // independently of the nine passing trains which stream while driving.
    const bool PreviewYard=bGallery && (so::localSlot(Fleet.PreviewSlot) || so::through(Fleet.PreviewSlot));
    if((EbinaArea || PreviewYard) && !SoYard[0]){
        for(int n=0;n<4;++n){
            auto* YardMesh=FOTFleet::Load(YardNames[n]);
            if(!YardMesh){++Fleet.Missing;UE_LOG(LogTemp,Error,TEXT("Missing yard stock %s"),YardNames[n]);continue;}
            auto* YardPart=NewObject<UInstancedStaticMeshComponent>(Scene);
            YardPart->SetupAttachment(Scene->GetRootComponent());
            YardPart->SetStaticMesh(YardMesh);
            YardPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            YardPart->SetCanEverAffectNavigation(false);
            YardPart->SetCastShadow(false);
            YardPart->SetVisibility(false);
            YardPart->RegisterComponent();
            SoYard[n]=YardPart;
        }
    }
    if(OnSO && !SoRequested){
        TArray<FSoftObjectPath> Paths;
        for(const auto& Spec:so::Roster)for(auto Role:RolesSO){
            const FString Name=FString::Printf(TEXT("SM_OT_Meet%s_%s"),UTF8_TO_TCHAR(Spec.mesh),Role);
            Paths.Emplace(FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Name,*Name));
        }
        SoRequested=true;
        SoLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
        if(!SoLoad.IsValid())++Fleet.Missing;
    }
    if(OnSO && !SoPrepared && SoLoad.IsValid() && SoLoad->HasLoadCompleted()){
        // Load only on first entry to the route. Keep registered components
        // referenced by the scene, and only move the visible consist.
        SoPrepared=true;
        for(int Type=0;Type<9;++Type){
            const auto& Spec=so::Roster[Type];
            for(int Role=0;Role<6;++Role){
                auto Id=FString::Printf(TEXT("Meet%s_%s"),UTF8_TO_TCHAR(Spec.mesh),RolesSO[Role]);
                const FSoftObjectPath PathSO(FString::Printf(TEXT("/Game/OT/Fleet/SM_OT_%s.SM_OT_%s"),*Id,*Id));
                auto* Mesh=Cast<UStaticMesh>(PathSO.ResolveObject());
                if(!Mesh){++Fleet.Missing;UE_LOG(LogTemp,Error,TEXT("Missing passing stock %s"),*Id);continue;}
                auto* Comp=NewObject<UInstancedStaticMeshComponent>(Scene);
                Comp->SetupAttachment(Scene->GetRootComponent());
                Comp->SetStaticMesh(Mesh);
                Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Comp->SetCanEverAffectNavigation(false);
                Comp->SetCastShadow(false);
                Comp->SetVisibility(false);
                Comp->RegisterComponent();
                SoParts[Type][Role]=Comp;
                for(int car=0;car<Spec.cars;++car){
                    const bool Last=car==Spec.cars-1;
                    const int Kind=car==0?0:Last?3:(car==1 || car==5)?2:1;
                    if(Role==Kind || (Role>=4 && (Last || car==0)))Comp->AddInstance(FTransform(FRotator(0,Last?0:180,0),FVector(1000+2000*car,0,0)));
                }
            }
        }
    }
    if(SoYard[0]){
        // The yard shares the route's horizontal datum, not the active train's
        // moving body frame. Only the four roots change at a tile boundary.
        const bool ShowYard=EbinaArea && Line.ebinaSceneM(HeadM)<720.;
        if(ShowYard){
            const auto YardOrigin=Line.point(Line.ebinaSceneM(0.));
            const int NewDirection=Line.ebinaOut()?1:-1;
            if(NewDirection!=YardDirection || Changed){
                YardDirection=NewDirection;
                for(auto* Part:SoYard)if(Part)Part->ClearInstances();
                for(int Set=0;Set<2;++Set){
                    const int Cars=Set?7:10;
                    auto OnSpur=[&](double FromEbina){
                        const double At=Line.ebinaSceneM(FromEbina);
                        return Line.point(At,Line.yardTrack(At,Set?6:4));
                    };
                    for(int Car=0;Car<Cars;++Car){
                        const double Mid=(Set?85.:10.)+20.*Car;
                        const auto A=OnSpur(Mid-6.9),B=OnSpur(Mid+6.9);
                        auto* Part=SoYard[Set*2+int(Car>0 && Car<Cars-1)];
                        if(Part)Part->AddInstance(FTransform(FRotator(0,float((B-A).degrees())+(Car?0.f:180.f),0),
                            Cm((A+B)*.5-YardOrigin)+FVector(0,0,float(Line.height(Line.ebinaSceneM(Mid))*100.))));
                    }
                }
            }
            for(auto* Part:SoYard)if(Part)Part->SetRelativeLocation(Cm(YardOrigin-Origin)+FVector(0,0,FOTFleet::RailZ));
        }
        if(ShowYard!=YardVisible){
            for(auto* Part:SoYard)if(Part)Part->SetVisibility(ShowYard);
            YardVisible=ShowYard;
        }
    }
    // Approach on the nearest adjacent road. Use two bogie points per car,
    // including in the run-out behind the starter. Position is a function of
    // the simulation tick, so stopping the clock also stops this train.
    namespace od=ot::game::ebina;
    const int LocalType=EbinaThrough?1:OnSO && Line.fromEbina()?od::stock(ServiceSO.id):-1;
    const double LocalM=od::front(double(S.tick));
    const bool LocalVisible=LocalType>=0 && od::visible(LocalM,HeadM);
    EbinaLocalType=LocalVisible?LocalType:-1;
    EbinaFrontM=LocalM;
    EbinaCars=0;
    if(LocalVisible && LoadedEbina!=LocalType && (LoadedEbina!=-2 || Changed)){
        const TCHAR* Family[]={TEXT("Joban"),TEXT("Odakyu"),TEXT("Chiyoda")};
        bool Ready=true;
        for(int r=0;r<4;++r){
            const auto Id=FString::Printf(TEXT("RSO_Oda%s_%s"),Family[LocalType],RolesSO[r]);
            auto* Mesh=FOTFleet::Load(Id);
            if(!Mesh){++Fleet.Missing;Ready=false;continue;}
            auto*& Part=EbinaParts[r];
            if(!Part){
                Part=NewObject<UInstancedStaticMeshComponent>(Scene);
                Part->SetupAttachment(Scene->GetRootComponent());
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetCanEverAffectNavigation(false);
                Part->SetCastShadow(false);
                Part->RegisterComponent();
            }
            Part->ClearInstances();
            Part->SetStaticMesh(Mesh);
            for(int n=0;n<10;++n)if(od::role(n)==r)Part->AddInstance(FTransform::Identity);
        }
        LoadedEbina=Ready?LocalType:-2;
    }
    const bool DrawLocal=LocalVisible && LoadedEbina==LocalType;
    if(DrawLocal){
        int SlotsLocal[4]={};
        auto RunningWay=[&](double m){return Line.point(m,Line.yardTrack(m,0));};
        for(int car=0;car<10;++car){
            const int r=od::role(car);
            const double Centre=LocalM+od::CarLength*(car+.5);
            const auto A=RunningWay(Centre-6.9),B=RunningWay(Centre+6.9);
            const FTransform P(FRotator(0,float((B-A).degrees())+(car==9?0.f:180.f),0),
                Cm((A+B)*.5-Origin)+FVector(0,0,FOTFleet::RailZ+float(Line.height(Centre)*100.)));
            if(EbinaParts[r]->UpdateInstanceTransform(SlotsLocal[r]++,P,false,false,true))++EbinaCars;
        }
        AudibleTrain(LocalM-HeadM,od::Kmh,200.f,LocalType==2?1:2);
    }
    for(auto* Part:EbinaParts)if(Part){
        if(DrawLocal)Part->MarkRenderStateDirty();
        if(Part->IsVisible()!=DrawLocal)Part->SetVisibility(DrawLocal);
    }
    if(SoPrepared){
        bool VisibleSO[9]={};
        const bool TowardCitySO=OnSO && ServiceSO.calls.front().nodeId=="so_yokohama";
        if(OnSO)for(const auto& C:so::Crossings){
            const double M=so::position(ServiceSO,C,S.tick/60.);
            const int N=so::Roster[C.stock].cars;
            if(M>HeadM+850 || M+20*N<HeadM-270 || M>24600 || M+20*N<0)continue;
            const bool West=ServiceSO.calls.front().nodeId=="so_yokohama";
            if(C.stock<5 && (West?M<6900:24600-M-20*N<6900))continue;
            VisibleSO[C.stock]=true;
            RegionalSeen|=1<<C.stock;
            AudibleTrain(M-HeadM,C.kmh,20.f*N,(C.stock==6 || C.stock==7)?1:2);
            // On the reverse bends near Ebina and the wide island at Yamato
            // place each coach from its own bogies. Keep one transform per
            // component on tangent track.
            const double MidTrain=M+10.*N;
            const bool Bend=Line.stationThroat(M).amount>0. || Line.stationThroat(MidTrain).amount>0. ||
                Line.stationThroat(M+20.*N).amount>0. || FMath::Abs(24600.-Line.ebinaM(MidTrain)-2850.)<1170. || Line.ebinaM(MidTrain)<2600. || FMath::Abs(MidTrain-Line.yamatoM())<650.;
            const auto Frame=Line.at(M);
            if(Bend || SoCurved[C.stock]){
                int Slots[6]={};
                const auto BaseSO=Frame.lateral(Line.opposite(M));
                auto LocalSO=[&](double m){
                    const auto Delta=Line.point(m,Line.opposite(m))-BaseSO;
                    return Delta.unrotate(Frame.axis);
                };
                for(int Car=0;Car<N;++Car){
                    const bool Last=Car==N-1;
                    const int Kind=Car==0?0:Last?3:(Car==1 || Car==5)?2:1;
                    const double At=M+10.+20.*Car;
                    const auto A=LocalSO(At-6.9),B=LocalSO(At+6.9);
                    const FTransform Placement(FRotator(float(Line.pitch(At))*(Last?1.f:-1.f),float((B-A).degrees())+(Last?0.f:180.f),0),Cm((A+B)*.5)+FVector(0,0,100.f*float(Line.height(At))));
                    for(int Role=0;Role<6;++Role)if(Role==Kind || (Role>=4 && (Last || Car==0))){
                        if(auto* Part=SoParts[C.stock][Role])Part->UpdateInstanceTransform(Slots[Role]++,Placement,false,false,true);
                    }
                }
                for(auto* Part:SoParts[C.stock])if(Part)Part->MarkRenderStateDirty();
                SoCurved[C.stock]=Bend;
            }
            const FVector Location=Cm(Frame.lateral(Line.opposite(M))-Origin)+FVector(0,0,FOTFleet::RailZ);
            for(auto* Part:SoParts[C.stock])if(Part)
                Part->SetRelativeLocationAndRotation(Location,FRotator(0,float(Frame.axis.degrees()),0));
        }
        for(int i=0;i<9;++i)if(Changed || VisibleSO[i]!=SoVisible[i]){
            for(int Role=0;Role<6;Role++)if(auto* Part=SoParts[i][Role])
                Part->SetVisibility(VisibleSO[i] && (Role<4 || Role==(TowardCitySO?5:4)));
            SoVisible[i]=VisibleSO[i];
        }
    }
}
