// Cars and buses on the crossing roads. One instance pool per vehicle, loaded
// once in the background; only roads near the train are updated.
{
    namespace Road=ot::road;
    const bool RoadsHere=!bGallery && !Link && (Line.Branch.at(HeadM) || Line.coastal(HeadM));
    if(RoadsHere && !RoadRequested){
        RoadRequested=true;
        TArray<FSoftObjectPath> Wanted;
        for(const char* Name:Road::Names){
            const FString Asset=FString::Printf(TEXT("SM_OT_RSO_RV_%s"),UTF8_TO_TCHAR(Name));
            Wanted.Emplace(FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Asset,*Asset));
        }
        RoadLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(Wanted);
        if(!RoadLoad.IsValid())++Fleet.Missing;
    }
    if(RoadLoad.IsValid() && RoadLoad->HasLoadCompleted() && !RoadReady){
        RoadReady=true;
        for(int K=0;K<Road::VehicleCount;++K){
            const FString Asset=FString::Printf(TEXT("SM_OT_RSO_RV_%s"),UTF8_TO_TCHAR(Road::Names[K]));
            auto* Mesh=Cast<UStaticMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/%s.%s"),*Asset,*Asset)).ResolveObject());
            if(!Mesh){++Fleet.Missing;UE_LOG(LogTemp,Error,TEXT("Missing road vehicle %s"),*Asset);continue;}
            auto*& Part=RoadParts[K];
            Part=NewObject<UInstancedStaticMeshComponent>(Scene);
            Part->SetupAttachment(Scene->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetStaticMesh(Mesh);
            Part->RegisterComponent();
        }
    }
    if(RoadReady){
        // Refresh the list of roads every 100 m, not every frame.
        const int Block=RoadsHere?FMath::FloorToInt(float(HeadM/100.)):MIN_int32;
        if(Block!=RoadBlock || Generation!=RoadGeneration){
            RoadBlock=Block;RoadGeneration=Generation;
            RoadSites.clear();
            if(RoadsHere)RoadSites=Line.Branch.at(HeadM)?
                Road::branchSites(Line.Branch,HeadM-160.,HeadM+760.):Road::coastalSites(Line,HeadM-160.,HeadM+760.);
        }
        int Used[Road::VehicleCount]={};
        for(const auto& Site:RoadSites){
            if(Line.regionalCovered(Site.m))continue;
            const auto P=Line.point(Site.m,Site.centre),Q=Line.point(Site.m+1.,Site.centre);
            const double Turn=(Q-P).degrees()+Site.skew;
            const double C=std::cos(Turn*ot::rail::Rad),N=std::sin(Turn*ot::rail::Rad);
            const float Z=float(Line.height(Site.m))+Site.road;
            Road::visit(Site,S.tick,[&](const Road::Car& Car){
                auto* Part=RoadParts[Car.vehicle];
                if(!Part)return;
                // Along the road is (-sin,cos); traffic keeps to the left.
                const double Side=Car.dir*Car.lane;
                const ot::rail::XY Spot{P.x-N*Car.along+C*Side,P.y+C*Car.along+N*Side};
                // Nose up on the way to the bridge, down after it.
                const float Nose=std::abs(Car.along)>Site.half && Site.ramp>0.f?(Car.along*Car.dir<0.?5.71f:-5.71f):0.f;
                const FTransform Pose(FRotator(Nose,float(Turn)+(Car.dir>0?90.f:-90.f),0),
                    Cm(Spot-Origin)+FVector(0,0,100.f*(Z-float(Site.ramp>0.f?Site.drop(Car.along):0.))));
                const int Index=Used[Car.vehicle]++;
                if(Index<Part->GetInstanceCount())Part->UpdateInstanceTransform(Index,Pose,false,false,true);
                else Part->AddInstance(Pose);
            });
        }
        for(int K=0;K<Road::VehicleCount;++K)if(auto* Part=RoadParts[K]){
            while(Part->GetInstanceCount()>Used[K])Part->RemoveInstance(Part->GetInstanceCount()-1);
            if(Used[K])Part->MarkRenderStateDirty();
        }
    }
}
