// Accelerate the actual fixed-step service, stopping the clock for photography.
// No teleports and no injected appearances. The renderer must see each encounter.
if(D.TestMode==TEXT("regional")){
    namespace soCheck=ot::game::sotetsu;
    namespace hpCheck=ot::game::hapi;
    int TripCheck=hpCheck::Rapid;
    FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),TripCheck);
    const bool PhotosCheck=!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos"));
    const bool HPCheck=TripCheck==hpCheck::First || TripCheck==hpCheck::Rapid;
    const bool RapidCheck=TripCheck==hpCheck::Rapid;
    const bool WestCheck=!HPCheck && soCheck::direction(TripCheck)==1;
    int LastCheck=HPCheck?(RapidCheck?7:11):9;
    FParse::Value(FCommandLine::Get(),TEXT("OTLast="),LastCheck);
    const int NCheck=HPCheck?(RapidCheck?7:11):9;
    if(D.TestTicks==1){
        if(TripCheck<soCheck::First || TripCheck>soCheck::ThroughLast || LastCheck<0 || LastCheck>NCheck ||
           !D.Switch(TripCheck) || !D.Run->setAutomatic(true)){
            D.FinishTestAndExit(TEXT("regional_start_failed_report.json"));return;
        }
        D.World.Quiet=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        D.HideHud=true;
        D.World.ApplyEnvironment(EOTTimeOfDay::Day,EOTWeather::Clear);
    }
    const auto& SimCheck=D.Run->state();
    const auto& SnapCheck=SimCheck.currentSnapshot();
    const auto& ServiceCheck=SimCheck.service();
    auto RenderCheck=[&](int ViewCheck,float GapCheck){
        D.World.MeetCameraM=GapCheck;
        D.World.Cab.yaw=0.f;
        ot::present::UpdateContext(SnapCheck.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
        D.World.Update(Camera,SimCheck,D.Run->pack().get(),D.Generation,ViewCheck,-1,D.Angle,D.Radius);
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("OTEbinaLocal"))){
        // Exercise the actual departure on three timetable variants, including
        // a change of stock without restarting the renderer.
        const int Family=D.CheckIndex/3;
        if(Family>=3){
            D.FinishTestAndExit(!D.World.Fleet.Missing?TEXT("ebina_report.json"):TEXT("ebina_failed_report.json"));return;
        }
        if(D.Index!=soCheck::ThroughFirst+Family){
            if(!D.Switch(soCheck::ThroughFirst+Family) || !D.Run->setAutomatic(true)){
                D.FinishTestAndExit(TEXT("ebina_switch_failed_report.json"));return;
            }
            D.SettleFrames=0;return;
        }
        const int Sequence=D.CheckIndex%3;
        const int Mark[]={0,37,69};
        for(int n=0;n<180 && SnapCheck.pathM<Mark[Sequence];++n){
            if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || D.TestTicks>500){
                D.FinishTestAndExit(TEXT("ebina_tick_failed_report.json"));return;
            }
        }
        D.HideHud=true;
        RenderCheck(0,-1.f);
        if(SnapCheck.pathM<Mark[Sequence] || ++D.SettleFrames<7)return;
        const bool Ok=D.World.EbinaCars==10 && D.World.EbinaLocalType==Family;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"ebina_local\",\"variant\":%d,\"cars\":%d,\"front_m\":%.2f,\"player_m\":%.2f,\"valid\":%d}"),
            D.World.EbinaLocalType,D.World.EbinaCars,D.World.EbinaFrontM,SnapCheck.pathM,int(Ok)));
        if(!Ok){D.FinishTestAndExit(TEXT("ebina_stock_failed_report.json"));return;}
        if(PhotosCheck)RequestShot(*FString::Printf(TEXT("Local_%d_%d.png"),Family,Sequence));
        D.SettleFrames=0;++D.CheckIndex;return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("OTScenery"))){
        // Advance the real fixed-step session and photograph geographical
        // checkpoints, separately from the passing-stock inspection.
        constexpr int NorthViews[]={0,125,282,369,490,872,963,1070,1400,1800,2025,2250,8100,10550,15880,15948,16000,16440,16599,16660,17600,20250,23500,25100,26275,31200,32200,35060,38400,40270,41000,45100,51750,52975,53118,53185,53360,53520,53800,53955};
        constexpr int EastViews[]={0,26,65,107,147,196,249,319,470,790,1240,2540,2860,5730,6210,6850,7199,7750,11455,14600,20680,21300,22200,22900};
        const int NumViews=HPCheck?int(sizeof(NorthViews)/sizeof(int)):int(sizeof(EastViews)/sizeof(int));
        if(D.CheckIndex>=NumViews){
            D.FinishTestAndExit(!D.World.Fleet.Missing?TEXT("scenery_report.json"):TEXT("scenery_failed_report.json"));return;
        }
        const int Mark=HPCheck?NorthViews[D.CheckIndex]:EastViews[D.CheckIndex];
        const double AtM=SnapCheck.pathM;
        const auto StartViewTick=SnapCheck.tick;
        const double WorkStart=FPlatformTime::Seconds();
        if(FParse::Param(FCommandLine::Get(),TEXT("OTMapStyles")) && AtM>=Mark)
            D.MapStyle=D.CheckIndex%3;
        for(int n=0;n<1200 && SnapCheck.pathM<Mark && SnapCheck.pathM<AtM+325.;++n){
            // Keep map decoding, streaming and scene updates responsive during
            // the accelerated photographer. The host watchdog is independent.
            if(n && n%48==0 && FPlatformTime::Seconds()-WorkStart>.008)break;
            if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || D.TestTicks>1800){
                D.FinishTestAndExit(TEXT("scenery_tick_failed_report.json"));return;
            }
        }
        D.Timing.observe(AtM,StartViewTick,SnapCheck.pathM,SnapCheck.tick);
        D.HideHud=false;
        D.ShowNavigation=true;
        RenderCheck(0,-1.f);
        if(SnapCheck.pathM<Mark || ++D.SettleFrames<8)return;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"scene\",\"marker\":%d,\"m\":%.2f,\"seconds\":%.3f,\"kmh\":%.3f,\"cap\":%.1f}"),
            Mark,SnapCheck.pathM,SnapCheck.tick/60.,SnapCheck.speedMps*3.6,SnapCheck.limitMps.value_or(0.)*3.6));
        if(PhotosCheck)RequestShot(*FString::Printf(TEXT("View_%05d.png"),Mark));
        ++D.CheckIndex;
        D.SettleFrames=0;
        return;
    }
    if(D.CheckIndex<3){
        constexpr int ViewsCheck[]={1,0,2};
        const TCHAR* NamesCheck[]={TEXT("Exterior.png"),TEXT("Cab.png"),TEXT("Saloon.png")};
        RenderCheck(ViewsCheck[D.CheckIndex],-1.f);
        if(++D.SettleFrames<(PhotosCheck?12:2))return;
        if(PhotosCheck)RequestShot(NamesCheck[D.CheckIndex]);
        ++D.CheckIndex;D.SettleFrames=0;
        return;
    }
    const bool AllCheck=D.PassIndex>=NCheck;
    if((D.PassIndex>=LastCheck && LastCheck<NCheck) ||
       (AllCheck && SnapCheck.phase==ot::sim::RunPhase::Completed)){
        const bool GoodCheck=!D.World.Fleet.Missing && !D.World.Audio.Missing &&
            (LastCheck<NCheck || (SimCheck.stopRecords().size()+1==ServiceCheck.calls.size() &&
             FMath::Abs(SnapCheck.displayPathM-SimCheck.resolvedPath().totalLengthM)<.01));
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"service\",\"id\":\"%s\",\"met\":%d,\"stops\":%d,\"m\":%.2f,\"end\":%d,\"valid\":%d}"),
            UTF8_TO_TCHAR(ServiceCheck.id.c_str()),D.PassIndex,int(SimCheck.stopRecords().size()),SnapCheck.displayPathM,
            int(SnapCheck.phase==ot::sim::RunPhase::Completed),int(GoodCheck)));
        D.FinishTestAndExit(GoodCheck?TEXT("regional_report.json"):TEXT("regional_end_failed_report.json"));return;
    }
    const int IndexCheck=AllCheck?0:(HPCheck || WestCheck)?D.PassIndex:8-D.PassIndex;
    const auto& TrainCheck=hpCheck::Meets[HPCheck?IndexCheck:0];
    const auto& CrossCheck=soCheck::Crossings[HPCheck?0:IndexCheck];
    const int StyleCheck=HPCheck?TrainCheck.style:CrossCheck.stock;
    const char* TypesCheck[]={"JR521","HF521","IR521","JR681","JR683","F510"};
    const char* NameCheck=HPCheck?TypesCheck[StyleCheck]:soCheck::Roster[StyleCheck].mesh;
    auto DistanceCheck=[&]()->double {
        const double SecondsCheck=SnapCheck.tick/60.;
        return AllCheck?1.e9:(HPCheck?hpCheck::front(TrainCheck,SecondsCheck,RapidCheck):
               soCheck::position(ServiceCheck,CrossCheck,SecondsCheck))-SnapCheck.pathM;
    };
    const double StartCheck=SnapCheck.pathM;
    for(int n=0;n<3800 && SnapCheck.phase!=ot::sim::RunPhase::Completed && SnapCheck.pathM<StartCheck+430. && DistanceCheck()>12.4;++n){
        if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || SnapCheck.phase==ot::sim::RunPhase::Failed || D.TestTicks>1800){
            D.FinishTestAndExit(TEXT("regional_tick_failed_report.json"));return;
        }
    }
    const double GapCheck=DistanceCheck();
    const bool CrossNow=GapCheck<=12.4;
    RenderCheck(0,CrossNow?float(GapCheck):-1.f);
    if(!CrossNow && SnapCheck.phase==ot::sim::RunPhase::Completed && !AllCheck){
        D.FinishTestAndExit(TEXT("regional_early_end_failed_report.json"));return;
    }
    if(!CrossNow)return;
    const bool SeenCheck=(D.World.RegionalSeen & (1<<StyleCheck))!=0;
    if(++D.SettleFrames<(PhotosCheck?12:2) || (!SeenCheck && D.SettleFrames<65))return;
    const bool ValidCheck=SeenCheck && GapCheck>11. && !D.World.Fleet.Missing && D.World.Audio.PassGain>0.f;
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"passingAudio\",\"gain\":%.5f,\"channels\":%d}"),
        D.World.Audio.PassGain,D.World.Audio.Playing()));
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"regional\",\"id\":\"%s\",\"series\":\"%s\",\"tick\":%llu,\"m\":%.2f,\"gap\":%.2f,\"seen\":%d,\"valid\":%d}"),
        UTF8_TO_TCHAR(ServiceCheck.id.c_str()),UTF8_TO_TCHAR(NameCheck),static_cast<unsigned long long>(SnapCheck.tick),
        SnapCheck.pathM,GapCheck,int(SeenCheck),int(ValidCheck)));
    if(!ValidCheck){D.FinishTestAndExit(TEXT("regional_meet_failed_report.json"));return;}
    if(PhotosCheck)RequestShot(*FString::Printf(TEXT("%02d_%s.png"),D.PassIndex,UTF8_TO_TCHAR(NameCheck)));
    ++D.PassIndex;D.SettleFrames=0;
    return;
}
