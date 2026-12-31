// One compact instance pool, one loaded route. Only visible encounters
// update transforms. All vehicle assets for this route are requested together
// before reaching the first loop, never by a blocking load during a crossing.
{
    namespace B3=ot::game::expansion;
    static_assert(UE_ARRAY_COUNT(BranchParts)==int(B3::Passing::Pieces),"passing component count");
    const bool PriorB3=Fleet.PriorContentProbe;
    const int ActiveRoute=bGallery || Link?0:int(Line.Branch.kind());
    auto ReferenceB3=[](const B3::Passing& Entry,int PartIndex) {
        const char* const Parts[]={"End","Mid","Pan","Rear","Upper","Leaf",Entry.board(),"Green4","Green5","GreenDoor","Idle"};
        static_assert(UE_ARRAY_COUNT(Parts)==int(B3::Passing::Pieces),"passing mesh names");
        const char* const MeshB3=PartIndex==5 && B3::visitor(Entry.model)?B3::visitor(Entry.model)->leaf:Entry.mesh(PartIndex);
        const bool PairB3=PartIndex>=int(B3::Passing::Green4) && PartIndex<=int(B3::Passing::GreenDoor);
        const FString AssetName=PairB3?FString::Printf(TEXT("R113_%s%s"),UTF8_TO_TCHAR(Entry.mesh()),UTF8_TO_TCHAR(Parts[PartIndex])):FString::Printf(TEXT("%s%s_%s"),UTF8_TO_TCHAR(Entry.maker()),UTF8_TO_TCHAR(MeshB3),UTF8_TO_TCHAR(Parts[PartIndex]));
        return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/SM_OT_%s.SM_OT_%s"),*AssetName,*AssetName));
    };
    auto NeedsB3=[PriorB3](const B3::Passing& Entry,int Piece) {
        if(Piece==5)return Entry.model<B3::StockCount || B3::visitor(Entry.model);
        if(Piece==6)return Entry.board()[0]!='\0';
        if(Piece==int(B3::Passing::GreenDoor))return ot::game::tokaidoGreen(Entry.model);
        for(int K=0;K<Entry.cars();++K)if(int(Entry.part(K,PriorB3))==Piece)return true;
        return false;
    };
    if(LoadedBranch!=ActiveRoute){
        if(BranchLoad.IsValid() && !BranchLoad->HasLoadCompleted())BranchLoad->CancelHandle();
        BranchLoad.Reset();
        for(auto* Piece:BranchParts)if(Piece){
            Piece->ClearInstances();Piece->SetVisibility(false);Piece->SetStaticMesh(nullptr);
        }
        LoadedBranch=ActiveRoute;BranchStyle=-1;
        if(ActiveRoute){
            TArray<FSoftObjectPath> RequestedB3;
            for(const auto& Entry:B3::Traffic)if(ActiveRoute==int(Entry.route)){
                for(int K=0;K<int(B3::Passing::Pieces);++K)if(NeedsB3(Entry,K))RequestedB3.AddUnique(ReferenceB3(Entry,K));
            }
            if(RequestedB3.Num()>0){
                BranchLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(RequestedB3);
                if(!BranchLoad.IsValid())++Fleet.Missing;
            }
        }
    }
    if(ActiveRoute && BranchLoad.IsValid() && BranchLoad->HasLoadCompleted()){
        const auto Hit=B3::encounter(Line.Branch,Sim.resolvedPath(),Sim.service(),HeadM,S.tick);
        const int NewStyle=Hit.train?Hit.train->model:-1;
        if(BranchStyle!=NewStyle){
            BranchStyle=NewStyle;
            for(int K=0;K<int(B3::Passing::Pieces);++K){
                auto*& Part=BranchParts[K];
                if(Part){Part->ClearInstances();Part->SetVisibility(false);}
                if(!Hit.train || !NeedsB3(*Hit.train,K))continue;
                const auto Reference=ReferenceB3(*Hit.train,K);
                auto* MeshB3=Cast<UStaticMesh>(Reference.ResolveObject());
                if(Hit.train->model==B3::stock(ot::data::TrainSeries::Odakyu3000) && (K<4 || K==5)){
                    const TCHAR* Parts3268[]={TEXT("O3_End"),TEXT("O3_Mid"),TEXT("O3_Pan"),TEXT("O3_Rear"),TEXT(""),TEXT("O3_Leaf")};
                    MeshB3=FOTFleet::Load(Parts3268[K]);
                }
                if(!MeshB3){
                    ++Fleet.Missing;
                    UE_LOG(LogTemp,Error,TEXT("Missing passing vehicle %s"),*Reference.ToString());
                    continue;
                }
                if(!Part){
                    Part=NewObject<UInstancedStaticMeshComponent>(Scene);
                    Part->SetupAttachment(Scene->GetRootComponent());
                    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Part->SetCanEverAffectNavigation(false);
                    Part->SetCastShadow(false);
                    Part->RegisterComponent();
                }
                Part->EmptyOverrideMaterials();
                Part->SetStaticMesh(MeshB3);Part->SetVisibility(true);
                if(K!=6)for(int SlotIndex=0;SlotIndex<2 && SlotIndex<Part->GetNumMaterials();++SlotIndex){
                    FLinearColor Day;
                    auto* Surface=MeshB3->GetMaterial(SlotIndex);
                    if(Surface && Surface->GetVectorParameterValue(FMaterialParameterInfo(TEXT("ProbeLight")),Day))
                        Part->CreateDynamicMaterialInstance(SlotIndex);
                }
            }
        }
        if(Hit.train){
            const auto& Entry=*Hit.train;
            const float SkyFactor=1.f-.96f*float(Line.coverDepth(Hit.front));
            for(int K=0;K<int(B3::Passing::Pieces);++K){
                auto* Part=BranchParts[K];
                if(!Part || !Part->IsVisible() || K==6)continue;
                for(int Index=0;Index<2 && Index<Part->GetNumMaterials();++Index){
                    auto* Mid=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Index));
                    auto* Source=Part->GetStaticMesh()->GetMaterial(Index);
                    FLinearColor Day;
                    if(Mid && Source && Source->GetVectorParameterValue(FMaterialParameterInfo(TEXT("ProbeLight")),Day))
                        Mid->SetVectorParameterValue(TEXT("ProbeLight"),(Index==1?ProbeLight*FLinearColor(.58f,.64f,.68f):Day)*SkyFactor);
                }
            }
            BranchSeenIndex=int32(Hit.train-B3::Traffic);
            int InstanceCounts[B3::Passing::Pieces]={};
            auto SetPiece=[&](int Piece,const FTransform& WorldPose){
                auto* Component=BranchParts[Piece];
                if(!Component || !Component->IsVisible())return;
                const int Index=InstanceCounts[Piece]++;
                if(Index<Component->GetInstanceCount())Component->UpdateInstanceTransform(Index,WorldPose,false,false,true);
                else Component->AddInstance(WorldPose);
            };
            double Cursor=Hit.front;
            for(int K=0;K<Entry.cars();++K){
                const double PitchM=Entry.pitch(K);
                const double Along=Cursor+.5*PitchM;
                Cursor+=PitchM;
                const auto A=Line.point(Along-6.9,Line.Branch.returnRoad(Along-6.9));
                const auto B=Line.point(Along+6.9,Line.Branch.returnRoad(Along+6.9));
                const auto Pos=Cm((A+B)*.5-Origin)+FVector(0,0,float((Line.carHeight(Along)+Line.Branch.upperRail(Along))*100.)+FOTFleet::RailZ);
                const FTransform TrackFrame(FRotator(float(Line.carPitch(Along)+std::atan2(Line.Branch.upperRail(Along+6.9)-Line.Branch.upperRail(Along-6.9),13.8)/ot::rail::Rad),float((B-A).degrees()),0),Pos);
                const bool IsRear=K+1==Entry.cars();
                const bool FlipPower=(Entry.model==B3::RSE && K==5) || (Entry.model==B3::MSE && K==4);
                const bool FlipJoint=!PriorB3 && Entry.m600() && Entry.opposingM600(K).joint && Entry.opposingM600(K).reverse;
                const FTransform Facing(FRotator(0,IsRear || FlipPower || FlipJoint?0.f:180.f,0),FVector::ZeroVector);
                const auto BodyPose=Facing*TrackFrame;
                SetPiece(int(Entry.part(K,PriorB3)),BodyPose);
                if((K==0 || IsRear) && Entry.board()[0]){
                    if(Entry.model==B3::stock(ot::data::TrainSeries::Odakyu3000))
                        SetPiece(6,FTransform(FRotator::ZeroRotator,FVector(769.7f,22.91f,1.07f),FVector(.22f,.67f,.96f))*BodyPose);
                    else SetPiece(6,BodyPose);
                }
                if(Entry.greens(K)){
                    const auto& Datum=ot::game::TokaidoGreen;
                    for(int D=0;D<Datum.portals;++D)for(int Side:{-1,1})
                        SetPiece(int(B3::Passing::GreenDoor),FTransform(FRotator(0,Side>0?0.f:180.f,0),
                            FVector(100.f*Datum.doors[D],100.f*Side*(Datum.halfWidth-.013f),0))*BodyPose);
                    continue;
                }
                const auto* Guest=B3::visitor(Entry.model);
                if(Entry.model<B3::StockCount || Guest){
                    auto Datum=ot::game::BranchGeometry[Guest?0:Entry.model][K==0 || IsRear?0:1];
                    if(Guest){
                        ot::data::PhysicalCar Coach{};
                        Coach.series=Guest->series;Coach.unitNumber=K==0?1:IsRear?Guest->cars:2;
                        Datum=ot::game::carLayout(Coach).geometry();
                        if(Guest->half>0.)Datum.halfWidth=float(Guest->half);
                    }
                    for(int D=0;D<Datum.portals;++D)for(int Side:{-1,1})for(int Half:{-1,1}){
                        if(Entry.m600() && Half<0)continue; // one full-width leaf per side
                        const float X=ot::game::leafCenter(Datum,D,Half,0);
                        const FTransform Leaf(FRotator(0,Side>0?180.f:0.f,0),FVector(X*100.f,100.f*Side*Datum.halfWidth,0));
                        SetPiece(5,Leaf*BodyPose);
                    }
                }
            }
            for(int K=0;K<int(B3::Passing::Pieces);++K)if(InstanceCounts[K])BranchParts[K]->MarkRenderStateDirty();
            if(Hit.speedKmh>1.)AudibleTrain(Hit.front-HeadM,Hit.speedKmh,float(Entry.length()),Entry.model==B3::MSE || Entry.model==B3::RSE?3:1);
        }
    }
}
