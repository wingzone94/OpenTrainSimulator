// Explicit, isolated review of the five independent, non-driving assets.
if(D.TestMode==TEXT("traffic") && FParse::Param(FCommandLine::Get(),TEXT("OTSceneryReview"))){
    static const TCHAR* Ids[]={TEXT("OTRuralHouseSimple"),TEXT("OTGreeneryCluster"),
        TEXT("OTVineTrellisGreen"),TEXT("OTVineTrellisAutumn"),
        TEXT("OT_Dot_Tsurumi131_Cab_Preview")};
    const int Count=int(UE_ARRAY_COUNT(Ids));
    auto& ReviewFleet=D.World.Fleet;
    if(FParse::Param(FCommandLine::Get(),TEXT("OTFleetReview"))){
        D.EventLogJson.Add(TEXT("{\"failure\":\"conflicting_review_flags\"}"));
        D.FinishTestAndExit(TEXT("scenery_review_failed_report.json"));return;
    }
    if(D.CheckIndex>=Count){
        D.FinishTestAndExit(TEXT("scenery_review_report.json"));return;
    }
    if(D.CheckIndex==0 && D.PassIndex==0 && D.SettleFrames==0){
        bool AllLoaded=true;
        for(const auto* Id:Ids){
            const bool Loaded=FOTFleet::Load(Id)!=nullptr;
            AllLoaded=AllLoaded && Loaded;
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"scenery_asset\",\"id\":\"%s\",\"loaded\":%d}"),Id,int(Loaded)));
        }
        if(!AllLoaded){D.FinishTestAndExit(TEXT("scenery_review_failed_report.json"));return;}
    }
    const TCHAR* Id=Ids[D.CheckIndex];
    if(D.PassIndex==0 && D.SettleFrames==0){
        auto* Mesh=FOTFleet::Load(Id);
        if(!Mesh || Mesh->GetBounds().SphereRadius<=0.f){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"failure\":\"scenery_bounds\",\"id\":\"%s\"}"),Id));
            D.FinishTestAndExit(TEXT("scenery_review_failed_report.json"));return;
        }
        ReviewFleet.ReviewScenery=true;
        ReviewFleet.ReviewRow=1000+D.CheckIndex;
        ReviewFleet.ReviewBody=Id;
        ReviewFleet.ReviewBoard.Empty();ReviewFleet.ReviewBand.Empty();
        ReviewFleet.PreviewStock=-1;ReviewFleet.PreviewSlot=-1;
        ReviewFleet.PreviewCars=nullptr;ReviewFleet.PreviewTrain=-1;
        ReviewFleet.ReviewCenter=Mesh->GetBounds().Origin;
        ReviewFleet.ReviewRadius=Mesh->GetBounds().SphereRadius;
        D.Gallery=2;D.World.TitleCamera=false;D.World.Traffic.Inspect=-1;
        D.HideHud=true;D.View=1;D.Home.leave();
    }
    D.World.BoardCamera=21+D.PassIndex;
    ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,1,D.Gallery,D.Angle,D.Radius);
    if(ReviewFleet.Missing){
        D.EventLogJson.Add(FString::Printf(TEXT("{\"failure\":\"scenery_mesh\",\"id\":\"%s\"}"),Id));
        D.FinishTestAndExit(TEXT("scenery_review_failed_report.json"));return;
    }
    if(++D.SettleFrames==8)
        RequestShot(*FString::Printf(TEXT("scenery_%02d_%d.png"),D.CheckIndex,D.PassIndex));
    if(D.SettleFrames>=10){
        D.SettleFrames=0;
        if(++D.PassIndex==4){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"scenery_review\",\"id\":\"%s\",\"views_requested\":4,\"missing\":%d}"),Id,ReviewFleet.Missing));
            D.PassIndex=0;++D.CheckIndex;
        }
    }
    return;
}
// Photograph cooked meshes using one set of lenses. Only the explicit
// inspection command uses an isolated passing cab in the gallery.
if (D.TestMode==TEXT("traffic") && FParse::Param(FCommandLine::Get(),TEXT("OTFleetReview"))) {
    namespace ReviewServices=ot::game::expansion;
    constexpr int ReviewCount=int(std::size(ot::audio::soundList));
    int FirstReview=0,LastReview=ReviewCount;
    FParse::Value(FCommandLine::Get(),TEXT("OTFirstModel="),FirstReview);
    FParse::Value(FCommandLine::Get(),TEXT("OTLastModel="),LastReview);
    if(FirstReview<0 || LastReview>ReviewCount || FirstReview>=LastReview){
        D.EventLogJson.Add(TEXT("{\"failure\":\"model_range\"}"));
        D.FinishTestAndExit(TEXT("fleet_review_report.json"));return;
    }
    const int ReviewIndex=FirstReview+D.CheckIndex;
    if(ReviewIndex>=LastReview){
        D.FinishTestAndExit(TEXT("fleet_review_report.json"));return;
    }
    auto& ReviewFleet=D.World.Fleet;
    const std::string_view ReviewCode=ot::audio::soundList[ReviewIndex].mesh;
    const FString ReviewId=UTF8_TO_TCHAR(ot::audio::soundList[ReviewIndex].mesh);
    if(D.SettleFrames==0 && D.PassIndex==0){
        ReviewFleet.ReviewRow=ReviewIndex;
        ReviewFleet.ReviewBody.Empty();ReviewFleet.ReviewBoard.Empty();ReviewFleet.ReviewBand.Empty();
        ReviewFleet.PreviewStock=-1;ReviewFleet.PreviewSlot=-1;
        ReviewFleet.ReviewHalfCm=1000.f;
        D.Gallery=ReviewIndex<3?ReviewIndex:2;
        D.World.TitleCamera=false;D.World.Traffic.Inspect=-1;
        D.HideHud=true;D.View=1;D.Home.leave();
        if(ReviewIndex==6 || ReviewIndex==56 || ReviewIndex==57){
            ReviewFleet.PreviewStock=3;
            ReviewFleet.PreviewSlot=ot::game::hapi::Rapid;
            ReviewFleet.ReviewHalfCm=1005.f;
            if(ReviewIndex!=6)ReviewFleet.ReviewBand=ReviewId;
        }else if(ReviewIndex>=3 && ReviewIndex<=11){
            ReviewFleet.PreviewStock=ReviewIndex-3;
            ReviewFleet.PreviewSlot=ReviewIndex<=5?ot::game::sotetsu::First+ReviewIndex-3:
                ot::game::sotetsu::ThroughFirst+ReviewIndex-7;
        }else if(ReviewIndex>=12 && ReviewIndex<=22){
            for(int k=0;k<ReviewServices::Count;++k){
                const int ModelIndex=ReviewServices::Workings[k].model;
                if(ModelIndex<0 || ReviewCode!=ReviewServices::Drivers[ModelIndex].mesh)continue;
                ReviewFleet.PreviewSlot=ReviewServices::First+k;
                ReviewFleet.ReviewHalfCm=float(50.*ReviewServices::Drivers[ModelIndex].pitch);
                break;
            }
            if(ReviewFleet.PreviewSlot<0){
                D.EventLogJson.Add(TEXT("{\"failure\":\"working\"}"));
                D.FinishTestAndExit(TEXT("fleet_review_report.json"));return;
            }
        }else if(ReviewIndex>=23 && ReviewIndex<=49){
            ReviewFleet.ReviewBody=TEXT("Opp")+ReviewId+TEXT("_Front");
            for(int k=0;k<ot::traffic::Count;++k)if(ReviewCode==ot::traffic::Types[k].id){
                ReviewFleet.ReviewHalfCm=float(50.*ot::traffic::carPitchM(k,0));
                if(const auto* Sculpted=ot::traffic::newer(k)){
                    const FString Base=FString(TEXT("RSO_B3"))+UTF8_TO_TCHAR(Sculpted->mesh)+TEXT("_");
                    ReviewFleet.ReviewBody=Base+TEXT("End");
                    if(Sculpted->board[0])ReviewFleet.ReviewBoard=Base+UTF8_TO_TCHAR(Sculpted->board);
                    ReviewFleet.ReviewHalfCm=1000.f;
                }
            }
        }else if(ReviewIndex==50 || ReviewIndex==51){
            ReviewFleet.ReviewBody=TEXT("RSO_B3")+ReviewId+TEXT("_End");
        }else if(ReviewIndex>=52 && ReviewIndex<=55){
            ReviewFleet.ReviewBody=TEXT("Meet")+ReviewId+TEXT("_End");
            ReviewFleet.ReviewBoard=TEXT("Meet")+ReviewId+TEXT("_City");
        }else if(ReviewIndex>=58){
            ReviewFleet.ReviewBody=TEXT("RSO_")+ReviewId+(ReviewIndex<63?TEXT("_End"):TEXT("_Cab"));
        }
    }
    D.World.BoardCamera=21+D.PassIndex;
    ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,1,D.Gallery,D.Angle,D.Radius);
    if(ReviewFleet.Missing){
        D.EventLogJson.Add(FString::Printf(TEXT("{\"failure\":\"model\",\"id\":\"%s\"}"),*ReviewId));
        D.FinishTestAndExit(TEXT("fleet_review_report.json"));return;
    }
    if(++D.SettleFrames==8)
        RequestShot(*FString::Printf(TEXT("%02d_%s_%d.png"),ReviewIndex,*ReviewId,D.PassIndex));
    if(D.SettleFrames>=10){
        D.SettleFrames=0;
        if(++D.PassIndex==4){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"id\":\"%s\",\"row\":%d,\"views\":4,\"missing\":%d}"),
                *ReviewId,ReviewIndex,ReviewFleet.Missing));
            D.PassIndex=0;++D.CheckIndex;
        }
    }
    return;
}
