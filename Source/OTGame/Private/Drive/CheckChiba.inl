// Replay all sixty simulation ticks of each train second. The wall-clock
// presentation is intentionally paced down for inspection, never for scoring.
if (D.TestMode==TEXT("chiba")) {
    using namespace ot::sim;
    int Series=0,Last=27,FirstPhoto=0,PhotoView=0;
    FParse::Value(FCommandLine::Get(),TEXT("OTTrain="),Series);
    FParse::Value(FCommandLine::Get(),TEXT("OTLast="),Last);
    FParse::Value(FCommandLine::Get(),TEXT("OTFirst="),FirstPhoto);
    FParse::Value(FCommandLine::Get(),TEXT("OTView="),PhotoView);
    const bool NoShots=FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos"));
    if (D.TestTicks==1) {
        if (Last<0 || Last>27 || FirstPhoto<0 || FirstPhoto>Last || Series<0 || Series>2 ||
            PhotoView<0 || PhotoView>2 || !D.Switch(ot::game::ChibaSlot+Series) || !D.Run->setAutomatic(true)) {
            D.FinishTestAndExit(TEXT("chiba_start_failed_report.json"));return;
        }
        D.World.Quiet=true;
        D.CheckIndex=0;
        int T=1,W=0;
        FParse::Value(FCommandLine::Get(),TEXT("OTTime="),T);
        FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),W);
        D.TimeOfDay=EOTTimeOfDay(FMath::Clamp(T,0,3));
        D.Weather=EOTWeather(FMath::Clamp(W,0,2));
        D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
    }
    if (D.CheckIndex>Last) {
        D.FinishTestAndExit(TEXT("chiba_report.json"));return;
    }
    const auto& Sim=D.Run->state();
    const auto& S=Sim.currentSnapshot();
    const auto& Path=Sim.resolvedPath();
    if (D.TestTicks>1050 || Path.cumulativeM.size()!=28) {
        D.FinishTestAndExit(TEXT("chiba_path_failed_report.json"));return;
    }
    const auto Start=S.pathM;
    for (int n=0;n<3850 && int(S.callIndex)<D.CheckIndex && S.pathM<Start+490.;++n) {
        if (D.Run->advance(kFixedDt,{})!=1 || S.phase==RunPhase::Failed || S.tick>720000) {
            D.FinishTestAndExit(TEXT("chiba_tick_failed_report.json"));return;
        }
    }
    ot::present::UpdateContext(S.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,Sim,D.Run->pack().get(),D.Generation,PhotoView,-1,D.Angle,D.Radius);
    if (int(S.callIndex)<D.CheckIndex)return;
    bool Capture=!NoShots && D.CheckIndex>=FirstPhoto;
    if (Capture && ++D.SettleFrames<6)return;
    const bool Valid=int(S.callIndex)==D.CheckIndex && FMath::Abs(S.displayPathM-Path.cumulativeM[D.CheckIndex])<.01 &&
        (D.CheckIndex!=3 || bool(S.activeDoorCut)) && (D.CheckIndex!=5 || bool(S.joinPrompt)==(Series!=2)) &&
        (D.CheckIndex!=27 || (S.phase==RunPhase::Completed && S.carCount==(Series==2?11:15)));
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"station\",\"index\":%d,\"name\":\"%s\",\"tick\":%llu,\"m\":%.4f,\"display_m\":%.3f,\"cars\":%d,\"series\":%d,\"valid\":%d}"),
        D.CheckIndex,UTF8_TO_TCHAR(Path.vertexNodeIds[D.CheckIndex].c_str()),
        static_cast<unsigned long long>(S.tick),S.pathM,S.displayPathM,int(S.carCount),Series,int(Valid)));
    if (!Valid) {D.FinishTestAndExit(TEXT("chiba_stop_failed_report.json"));return;}
    if (Capture) RequestShot(*FString::Printf(TEXT("JO%02d_%s.png"),D.CheckIndex+1,UTF8_TO_TCHAR(Path.vertexNodeIds[D.CheckIndex].c_str())));
    ++D.CheckIndex;
    D.SettleFrames=0;
    return;
}
