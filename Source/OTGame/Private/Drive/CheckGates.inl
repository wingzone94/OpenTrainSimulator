// Explicit non-scoring readbacks. No physics shortcuts or injected stops.
if(D.TestMode==TEXT("gates")) {
    using namespace ot::sim;
    const bool Airport=FParse::Param(FCommandLine::Get(),TEXT("OTAirport"));
    const bool DownRun=FParse::Param(FCommandLine::Get(),TEXT("OTDown"));
    int Series=2;
    FParse::Value(FCommandLine::Get(),TEXT("OTTrain="),Series);
    if(D.TestTicks==1) {
        D.World.Quiet=true;
        if((Airport && DownRun) || Series<0 || Series>2 ||
           !D.Switch(Airport?1:(DownRun?ot::game::DownSlot:ot::game::ChibaSlot)+Series) ||
           !D.Run->setAutomatic(true)) {
            D.FinishTestAndExit(TEXT("gates_start_failed_report.json"));return;
        }
        D.CheckIndex=0;
        D.HideHud=true;
        D.World.ApplyEnvironment(EOTTimeOfDay::Day,EOTWeather::Clear);
    }
    const int N=D.CheckIndex;
    if(N>(Airport?3:5)) {D.FinishTestAndExit(TEXT("gates_report.json"));return;}
    const auto& Sim=D.Run->state();
    const auto& Snap=Sim.currentSnapshot();
    if(!D.SettleFrames && !Airport && (N==2 || (N==3 && Snap.phase==RunPhase::Paused))) {
        Command Toggle;Toggle.pauseToggle=true;
        D.Run->advance(0.,Toggle);
    }
    auto Ready=[&](){
        if(Airport) {
            if(N==3)return Snap.phase==RunPhase::Completed;
            return Snap.pathM>=(N==0?44982.:N==1?77640.:78450.);
        }
        const double Mark=DownRun?14985.:45015.;
        if(!N)return Snap.pathM>=Mark-15.;
        if(N==1)return Snap.phase==RunPhase::Stopped && Snap.displayPathM==Mark;
        if(N==2)return Snap.phase==RunPhase::Paused;
        if(N==3 || N==4)return D.World.Fleet.DoorOpen>=.9999f;
        return Snap.phase==RunPhase::Running && Snap.pathM>=Mark+.8 && D.World.Fleet.DoorOpen<.0001f;
    };
    // Keep each animation frame below the visual integration cap. The
    // approach, partial opening, pause, release and departure are distinct.
    const int Steps=(!Airport && (N==3 || (N==5 && Snap.phase==RunPhase::Running)))?12:3950;
    for(int K=0;K<Steps && !Ready();++K) {
        if(!Airport && N==5 && K && Snap.phase==RunPhase::Running)break;
        if(D.Run->advance(kFixedDt,{})!=1 || Snap.phase==RunPhase::Failed || Snap.tick>760000) {
            D.FinishTestAndExit(TEXT("gates_tick_failed_report.json"));return;
        }
    }
    const bool Reached=Ready();
    if(!Reached && (Airport || (N!=3 && N!=5)))return;
    D.World.GateCamera=Airport?(N==3?0:-1):N==0?-1:N==4?1:N==3?0:2;
    D.World.Update(Camera,Sim,D.Run->pack().get(),D.Generation,D.World.GateCamera<0?0:1,-1,D.Angle,D.Radius);
    if(!Reached || ++D.SettleFrames<6)return;
    const auto& G=D.World.Platforms;
    using GateKind=ot::rail::GateSite;
    const int Expected=!Airport || N==0?GateKind::SlidingIsland:N==1?GateKind::RopeSide:GateKind::RopeIsland;
    const int Active=Airport?(N<2?0:int(Snap.carCount)):Series==2?31:DownRun?40:56;
    const int Fixed=!Airport && Series==2?9:0;
    int32 Moved=0;
    const bool Full=N==3 || N==4;
    const bool Partial=!Airport && (N==1 || N==2);
    const bool Valid=G.Kind==Expected && G.Slots==(Expected==GateKind::SlidingIsland?56:15) &&
        G.Active==Active && G.Fixed==Fixed && G.Inspect(Moved) && !D.World.Fleet.Missing &&
        (Full?G.Fraction>.9999f:Partial?(G.Fraction>.001f && G.Fraction<.95f):G.Fraction<.001f);
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"gate\",\"step\":%d,\"kind\":%d,\"slots\":%d,\"active\":%d,\"fixed\":%d,\"moved\":%d,\"fraction\":%.6f,\"train\":%d,\"down\":%d,\"paused\":%d,\"m\":%.3f,\"tick\":%llu,\"valid\":%d}"),
        N,G.Kind,G.Slots,G.Active,G.Fixed,Moved,G.Fraction,D.World.Fleet.Series,int(DownRun),
        int(Snap.phase==RunPhase::Paused),Snap.pathM,static_cast<unsigned long long>(Snap.tick),int(Valid)));
    if(!Valid) {D.FinishTestAndExit(TEXT("gates_visual_failed_report.json"));return;}
    if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))
        RequestShot(*FString::Printf(TEXT("Gate%02d.png"),N));
    D.SettleFrames=0;++D.CheckIndex;
    return;
}
