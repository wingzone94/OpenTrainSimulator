// The choice screen on the real display. -OTRoute= -OTKind= -OTPick= select the
// train, the incident and the row taken. Accelerated steps; not a timing test.
if(D.TestMode==TEXT("incident")){
    using Chaos=ot::game::Disruption;
    int SlotAsk=ot::game::expansion::First,KindAsk=int(Chaos::Kind::Injury),PickAsk=0;
    FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),SlotAsk);
    FParse::Value(FCommandLine::Get(),TEXT("OTKind="),KindAsk);
    FParse::Value(FCommandLine::Get(),TEXT("OTPick="),PickAsk);
    auto EndAsk=[&](const TCHAR* Name){D.FinishTestAndExit(Name);};
    if(D.TestTicks==1){
        if(SlotAsk<0 || SlotAsk>ot::game::expansion::LastTrial || !D.Switch(SlotAsk) || !D.Run->setAutomatic(true)){
            EndAsk(TEXT("incident_start_failed_report.json"));return;
        }
        bool Found=false;
        for(int Seed=0;Seed<4000 && !Found;++Seed){
            D.Incidents.reset(D.Run->state(),uint64_t(Seed),Chaos::Rate::Often,KindAsk>=int(Chaos::Kind::Gale) && KindAsk<=int(Chaos::Kind::Lightning)?Chaos::Sky(true,true,true):Chaos::Sky());
            Found=!D.Incidents.all().empty() && int(D.Incidents.all()[0].kind)==KindAsk;
        }
        if(!Found){EndAsk(TEXT("incident_plan_failed_report.json"));return;}
        D.ShowNavigation=true;D.ShowTelemetry=false;D.CheckIndex=0;D.SettleFrames=0;
        D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
    }
    if(D.TestTicks>9000){EndAsk(TEXT("incident_limit_failed_report.json"));return;}
    // Steps until the question is asked, or until the shortened run is over.
    const bool Seeking=D.CheckIndex==0 || D.CheckIndex==2;
    const double ClockAsk=FPlatformTime::Seconds();
    for(int Iter=0;Seeking && Iter<4000;++Iter){
        if(Iter%64==63 && FPlatformTime::Seconds()-ClockAsk>.013)break;
        const auto Phase=D.Run->state().currentSnapshot().phase;
        if(Phase==ot::sim::RunPhase::Completed || (D.CheckIndex==0 && D.Incidents.choosing()))break;
        if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || Phase==ot::sim::RunPhase::Failed){
            EndAsk(TEXT("incident_tick_failed_report.json"));return;
        }
        D.Incidents.update(*D.Run);
        D.ListenIn();
    }
    const auto& SnapAsk=D.Run->state().currentSnapshot();
    const bool DoneAsk=SnapAsk.phase==ot::sim::RunPhase::Completed;
    D.View=0;D.HideHud=false;D.World.Cab.yaw=0.f;
    D.LastThrottle=float(D.Run->controls().throttle);D.LastBrake=float(D.Run->controls().brake);
    ot::present::UpdateContext(SnapAsk.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,-1,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
    D.MaxPathRecorded=FMath::Max(D.MaxPathRecorded,SnapAsk.pathM);
    if(D.CheckIndex==0){
        if(D.Incidents.choosing()){D.CheckIndex=1;D.SettleFrames=0;D.Incidents.cursor=FMath::Clamp(PickAsk,0,int(D.Incidents.options().size())-1);}
        else if(DoneAsk)EndAsk(TEXT("incident_unasked_failed_report.json"));
        return;
    }
    if(D.CheckIndex==2 && !DoneAsk)return;
    if(++D.SettleFrames<12)return;
    if(D.SettleFrames==12){
        RequestShot(D.CheckIndex==1?TEXT("01_choice.png"):D.CheckIndex==2?TEXT("02_end.png"):TEXT("03_beyond.png"));
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"incident\",\"stage\":%d,\"service\":\"%s\",\"kind\":%d,\"options\":%d,\"row\":%d,\"m\":%.1f,\"done\":%d}"),
            D.CheckIndex,*U(D.Run->state().service().id),KindAsk,int(D.Incidents.options().size()),D.Incidents.cursor,SnapAsk.pathM,int(DoneAsk)));
        return;
    }
    if(D.SettleFrames<16)return;
    D.SettleFrames=0;
    if(D.CheckIndex==1){
        if(!D.Incidents.decide(*D.Run,D.Incidents.cursor)){EndAsk(TEXT("incident_decide_failed_report.json"));return;}
        if(D.Run->curtailed())D.Timing.build(D.Guide,D.Run->state().resolvedPath(),D.Run->state().service());
        D.CheckIndex=2;return;
    }
    if(D.CheckIndex==2 && !D.Incidents.change().empty()){
        const std::string BeforeAsk=D.Run->state().service().id;
        D.ContinueBeyond();
        if(D.Run->state().service().id==BeforeAsk){EndAsk(TEXT("incident_beyond_failed_report.json"));return;}
        D.CheckIndex=3;return;
    }
    EndAsk(TEXT("incident_report.json"));return;
}
