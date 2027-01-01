// One compact instance pool, one loaded route. Only visible encounters
// update transforms. All vehicle assets for this route are requested together
// before reaching the first loop, never by a blocking load during a crossing.
{
    namespace B3=ot::game::expansion;
    static_assert(UE_ARRAY_COUNT(BranchParts)==int(B3::Passing::Pieces),"passing component count");
    const bool PriorB3=Fleet.PriorContentProbe;
    const int ActiveRoute=bGallery || Link?0:int(Line.Branch.kind());
    auto ReferenceB3=[PriorB3](const B3::Passing& Entry,int PartIndex) {
        const char* const Parts[]={Entry.powered321Cab(PriorB3)?"EndPan":"End","Mid","Pan","Rear",Entry.doubleDeckRole(),"Leaf",Entry.board(PriorB3),"Green4","Green5","GreenDoor","Idle",Entry.extraPowerRole()};
        static_assert(UE_ARRAY_COUNT(Parts)==int(B3::Passing::Pieces),"passing mesh names");
        const char* const MeshB3=PartIndex==5 && B3::visitor(Entry.model)?B3::visitor(Entry.model)->leaf:Entry.mesh(PartIndex);
        const bool PairB3=PartIndex>=int(B3::Passing::Green4) && PartIndex<=int(B3::Passing::GreenDoor);
        const FString AssetName=PairB3?FString::Printf(TEXT("R113_%s%s"),UTF8_TO_TCHAR(Entry.mesh()),UTF8_TO_TCHAR(Parts[PartIndex])):FString::Printf(TEXT("%s%s_%s"),UTF8_TO_TCHAR(Entry.maker()),UTF8_TO_TCHAR(MeshB3),UTF8_TO_TCHAR(Parts[PartIndex]));
        return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Fleet/SM_OT_%s.SM_OT_%s"),*AssetName,*AssetName));
    };
    // Runtime pieces have no /Game package. Hold their components on the
    // scene from route selection so an encounter causes no synchronous I/O.
    const auto RuntimeB3=[](const B3::Passing& Entry){
        return Entry.model>=0 && Entry.model<B3::StockCount && FOTFleet::RuntimeBody(Entry.mesh());
    };
    // KE5 has cooked bodies but shares the loose sign pipeline. Load
    // these at route selection too, not when a train enters the scene.
    const auto RuntimePieceB3=[&](const B3::Passing& Entry,int K){
        return RuntimeB3(Entry) || (K==6 && !PriorB3 && *Entry.coastalBoard());
    };
    const auto JR521B3=[](const B3::Passing& Entry){
        return Entry.model==B3::stock(ot::data::TrainSeries::Series521_Hokuriku);
    };
    const auto RegionalPieceB3=[&](const B3::Passing& Entry,int K){
        if(K==6 && !PriorB3 && *Entry.coastalBoard())
            return Fleet.PrepareTrainPiece(FString::Printf(TEXT("OTLED_%s_%s"),
                UTF8_TO_TCHAR(Entry.coastalBadge()),UTF8_TO_TCHAR(Entry.coastalBoard())));
        // The two-car 521 uses the native body, band, leaves and head/tail
        // lamps. The green-car slots are free for this model.
        if(JR521B3(Entry)){
            const TCHAR* Parts521[]={TEXT("R521_M"),nullptr,nullptr,TEXT("R521_T"),nullptr,
                TEXT("R521_Door"),TEXT("JR521_Band"),TEXT("JR521_Leaf"),TEXT("HF_Head"),TEXT("HF_Tail"),nullptr,nullptr};
            static_assert(UE_ARRAY_COUNT(Parts521)==int(B3::Passing::Pieces),"521 passing slots");
            return Parts521[K]?Fleet.PrepareTrainPiece(Parts521[K]):nullptr;
        }
        const TCHAR* Roles[]={TEXT("End"),TEXT("Mid"),TEXT("Pan"),TEXT("Rear"),TEXT("Upper"),
            TEXT("Leaf"),TEXT("Board"),TEXT("Green4"),TEXT("Green5"),TEXT("GreenDoor"),TEXT("Idle"),TEXT("PanSpare")};
        static_assert(UE_ARRAY_COUNT(Roles)==int(B3::Passing::Pieces),"regional passing slots");
        const TCHAR* Name=Roles[K];
        if(Entry.model==B3::stock(ot::data::TrainSeries::SeriesE127_100) && K==3)Name=TEXT("RearPan");
        if(Entry.model==B3::stock(ot::data::TrainSeries::SeriesKiHa120) &&
           Entry.route>=B3::Route::PilotZE && Entry.route<=B3::Route::PilotZR)
            return Fleet.PrepareTrainPiece(FString::Printf(TEXT("RSO_B3OT120_Kameyama%s"),Name));
        return Fleet.PrepareTrainPiece(FString::Printf(TEXT("RSO_B3%s_%s"),UTF8_TO_TCHAR(Entry.mesh()),Name));
    };
    const auto JointB3=[](const B3::Passing& Entry,int K){
        if(!B3::hakutaka(Entry.model))return 0;
        const int Split=Entry.route==B3::Route::PilotQ4?3:6;
        return K==Split-1?-1:K==Split?1:0;
    };
    auto NeedsB3=[PriorB3,&JR521B3](const B3::Passing& Entry,int Piece) {
        if(JR521B3(Entry))return Piece==0 || Piece==3 || (Piece>=5 && Piece<=9);
        if(Piece==int(B3::Passing::Idle) && B3::hakutaka(Entry.model))return true;
        if(Piece==5)return Entry.model<B3::StockCount || B3::visitor(Entry.model);
        if(Piece==6)return Entry.board(PriorB3)[0]!='\0';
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
                for(int K=0;K<int(B3::Passing::Pieces);++K)if(NeedsB3(Entry,K)){
                    if(RuntimePieceB3(Entry,K))RegionalPieceB3(Entry,K);
                    else RequestedB3.AddUnique(ReferenceB3(Entry,K));
                }
            }
            if(RequestedB3.Num()>0){
                BranchLoad=UAssetManager::GetStreamableManager().RequestAsyncLoad(RequestedB3);
                if(!BranchLoad.IsValid())++Fleet.Missing;
            }
        }
    }
    if(ActiveRoute && (BranchLoad.IsValid()?BranchLoad->HasLoadCompleted():B3::pilot(Line.Branch.kind()))){
        const auto Hit=B3::encounter(Line.Branch,Sim.resolvedPath(),Sim.service(),HeadM,S.tick);
        const int NewStyle=Hit.train?Hit.train->model:-1;
        if(BranchStyle!=NewStyle){
            BranchStyle=NewStyle;
            for(int K=0;K<int(B3::Passing::Pieces);++K){
                auto*& Part=BranchParts[K];
                if(Part){Part->ClearInstances();Part->SetVisibility(false);}
                if(!Hit.train || !NeedsB3(*Hit.train,K))continue;
                const auto Reference=ReferenceB3(*Hit.train,K);
                auto* MeshB3=RuntimePieceB3(*Hit.train,K)?RegionalPieceB3(*Hit.train,K):Cast<UStaticMesh>(Reference.ResolveObject());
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
                if(K!=6)for(int SlotIndex=RuntimeB3(*Hit.train)?1:0;SlotIndex<2 && SlotIndex<Part->GetNumMaterials();++SlotIndex){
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
                for(int Index=RuntimeB3(Entry)?1:0;Index<2 && Index<Part->GetNumMaterials();++Index){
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
            const bool SleeperB3=Entry.model==B3::stock(ot::data::TrainSeries::SeriesEF81_24);
            const bool GeneratedB3=RuntimeB3(Entry);
            double Cursor=Hit.front;
            for(int K=0;K<Entry.cars();++K){
                const bool IsRear=K+1==Entry.cars();
                const int DatumIndex=K==0 || (IsRear && !SleeperB3)?0:1;
                const auto* RegionalDatum=GeneratedB3?&ot::game::BranchGeometry[Entry.model][DatumIndex]:nullptr;
                const double PitchM=SleeperB3 && RegionalDatum?RegionalDatum->pitch:Entry.pitch(K);
                const double HalfB3=RegionalDatum?.5*RegionalDatum->bogieCentres:6.9;
                const double Along=Cursor+.5*PitchM;
                Cursor+=PitchM;
                const auto A=Line.point(Along-HalfB3,Line.Branch.returnRoad(Along-HalfB3));
                const auto B=Line.point(Along+HalfB3,Line.Branch.returnRoad(Along+HalfB3));
                const auto Pos=Cm((A+B)*.5-Origin)+FVector(0,0,float((Line.carHeight(Along,HalfB3)+Line.Branch.upperRail(Along))*100.)+FOTFleet::RailZ);
                const FTransform TrackFrame(FRotator(float(Line.carPitch(Along,HalfB3)+std::atan2(Line.Branch.upperRail(Along+HalfB3)-Line.Branch.upperRail(Along-HalfB3),2.*HalfB3)/ot::rail::Rad),float((B-A).degrees()),0),Pos);
                const bool FlipPower=(Entry.model==B3::RSE && K==5) || (Entry.model==B3::MSE && K==4);
                const bool FlipJoint=!PriorB3 && Entry.m600() && Entry.opposingM600(K).joint && Entry.opposingM600(K).reverse;
                const int JointEnd=JointB3(Entry,K);
                const bool RearPose=IsRear && (!RuntimeB3(Entry) || K!=0);
                const bool FlipCoach=Entry.reverseSleeperCoach(K,PriorB3);
                const FTransform Facing(FRotator(0,RearPose || FlipPower || FlipJoint || FlipCoach || JointEnd<0?0.f:180.f,0),FVector::ZeroVector);
                const auto BodyPose=Facing*TrackFrame;
                auto ShellPose=BodyPose;
                if(Entry.model==B3::stock(ot::data::TrainSeries::Series285))
                    ShellPose.SetScale3D(FVector(float(PitchM/20.),1.f,1.f));
                SetPiece(int(JointEnd?B3::Passing::Idle:Entry.part(K,PriorB3)),ShellPose);
                if(JR521B3(Entry)){
                    SetPiece(6,BodyPose);
                    SetPiece(K==0?8:9,BodyPose);
                }else if((K==0 || IsRear) && Entry.board(PriorB3)[0]){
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
                    auto Datum=ot::game::BranchGeometry[Guest?0:Entry.model][DatumIndex];
                    if(JR521B3(Entry))Datum.halfWidth=1.44f;
                    if(Guest){
                        ot::data::PhysicalCar Coach{};
                        Coach.series=Guest->series;Coach.unitNumber=K==0?1:IsRear?Guest->cars:2;
                        Datum=ot::game::carLayout(Coach).geometry();
                        if(Guest->half>0.)Datum.halfWidth=float(Guest->half);
                    }
                    for(int D=0;D<Datum.portals;++D)for(int Side:{-1,1})for(int Half:{-1,1}){
                        if((Entry.m600() || ot::game::singleLeaf(Datum)) && Half<0)continue; // one full-width leaf per side
                        const float X=ot::game::leafCenter(Datum,D,Half,0);
                        const FTransform Leaf(FRotator(0,Side>0?180.f:0.f,0),FVector(X*100.f,100.f*Side*Datum.halfWidth,0),ShellPose.GetScale3D());
                        SetPiece(5,Leaf*BodyPose);
                        if(JR521B3(Entry))SetPiece(7,Leaf*BodyPose);
                    }
                }
            }
            for(int K=0;K<int(B3::Passing::Pieces);++K)if(InstanceCounts[K])BranchParts[K]->MarkRenderStateDirty();
            if(Hit.speedKmh>1.)AudibleTrain(Hit.front-HeadM,Hit.speedKmh,float(Entry.length()),Entry.model==B3::MSE || Entry.model==B3::RSE?3:1);
        }
    }
}
