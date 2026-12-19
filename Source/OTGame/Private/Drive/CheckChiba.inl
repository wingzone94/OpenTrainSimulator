// Replay all sixty simulation ticks of each train second. The wall-clock
// presentation is intentionally paced down for inspection, never for scoring.
if (D.TestMode==TEXT("chiba")) {
    using namespace ot::sim;
    int Series=0,Last=27,FirstPhoto=0,PhotoView=0;
    FParse::Value(FCommandLine::Get(),TEXT("OTTrain="),Series);
    FParse::Value(FCommandLine::Get(),TEXT("OTLast="),Last);
    FParse::Value(FCommandLine::Get(),TEXT("OTFirst="),FirstPhoto);
    FParse::Value(FCommandLine::Get(),TEXT("OTView="),PhotoView);
    const bool DownRun=FParse::Param(FCommandLine::Get(),TEXT("OTDown"));
    const bool NoShots=FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos"));
    if (D.TestTicks==1) {
        if (Last<0 || Last>27 || FirstPhoto<0 || FirstPhoto>Last || Series<0 || Series>2 ||
            PhotoView<0 || PhotoView>2 || !D.Switch((DownRun?ot::game::DownSlot:ot::game::ChibaSlot)+Series) || !D.Run->setAutomatic(true)) {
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
    // Additional, non-scoring photographs are taken only after both trains
    // have been rendered at the selected chainage. The normal run is unchanged.
    const bool MeetsOnly=FParse::Param(FCommandLine::Get(),TEXT("OTMeetsOnly"));
    const bool TrackMeets=MeetsOnly || FParse::Param(FCommandLine::Get(),TEXT("OTMeets"));
    constexpr double At[]={29872.,54300.,55660.,57060.,58920.};
    const int Expected[]={Series==0?-1:Series==1?ot::traffic::Sunrise:ot::traffic::Tokai,
        ot::traffic::Boso209,ot::traffic::Boso233,ot::traffic::Boso131,ot::traffic::NaritaExpress};
    const int Check=FMath::Clamp(DownRun?4-D.PassIndex:D.PassIndex,0,4);
    const double MeetM=TrackMeets && D.PassIndex<5?
        (DownRun?ot::sim::ofuna::DownOrigin-At[Check]:At[Check])-7.75:1.e7;
    const auto Start=S.pathM;
    for (int n=0;n<3850 && int(S.callIndex)<D.CheckIndex && S.pathM<Start+490. && S.pathM<MeetM;++n) {
        if (D.Run->advance(kFixedDt,{})!=1 || S.phase==RunPhase::Failed || S.tick>720000) {
            D.FinishTestAndExit(TEXT("chiba_tick_failed_report.json"));return;
        }
    }
    ot::present::UpdateContext(S.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,Sim,D.Run->pack().get(),D.Generation,PhotoView,-1,D.Angle,D.Radius);
    if(S.pathM>=MeetM) {
        const auto& Opp=D.World.Traffic;
        const int Found=Opp.Current.family;
        const bool Ok=Expected[Check]==Found && !Opp.Missing && !D.World.Fleet.Missing &&
            S.pathM-MeetM<.62 && D.World.Fleet.HeadboardPage==(DownRun?12:11) &&
            (Found<0 || (Opp.Current.direction==1 && Opp.Current.distance>15.f && Opp.Current.distance<19.f));
        if(++D.SettleFrames<6 || (!Ok && D.SettleFrames<50))return;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"meeting\",\"site\":%d,\"down\":%d,\"series\":%d,\"want\":%d,\"found\":%d,\"m\":%.3f,\"tick\":%llu,\"gap\":%.3f,\"length\":%.3f,\"missing\":%d,\"page\":%d,\"valid\":%d}"),
            Check,int(DownRun),Series,Expected[Check],Found,S.pathM,static_cast<unsigned long long>(S.tick),
            Opp.Current.distance,Opp.Current.length,Opp.Missing+D.World.Fleet.Missing,D.World.Fleet.HeadboardPage,int(Ok)));
        if(!Ok){D.FinishTestAndExit(TEXT("chiba_meet_failed_report.json"));return;}
        if(!NoShots)RequestShot(*FString::Printf(TEXT("Meet%02d.png"),Check));
        ++D.PassIndex;D.SettleFrames=0;
        return;
    }
    if (int(S.callIndex)<D.CheckIndex)return;
    bool Capture=!NoShots && !MeetsOnly && D.CheckIndex>=FirstPhoto;
    if (Capture && ++D.SettleFrames<6)return;
    const bool Valid=int(S.callIndex)==D.CheckIndex && FMath::Abs(S.displayPathM-Path.cumulativeM[D.CheckIndex])<.01 &&
        (D.CheckIndex!=(DownRun?24:3) || bool(S.activeDoorCut)) &&
        (!DownRun || (!S.joinPrompt && S.carCount==11)) && (DownRun || D.CheckIndex!=5 || bool(S.joinPrompt)==(Series!=2)) &&
        (D.CheckIndex!=27 || (S.phase==RunPhase::Completed && S.carCount==(DownRun || Series==2?11:15)));
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"station\",\"index\":%d,\"name\":\"%s\",\"tick\":%llu,\"m\":%.4f,\"display_m\":%.3f,\"cars\":%d,\"series\":%d,\"valid\":%d}"),
        D.CheckIndex,UTF8_TO_TCHAR(Path.vertexNodeIds[D.CheckIndex].c_str()),
        static_cast<unsigned long long>(S.tick),S.pathM,S.displayPathM,int(S.carCount),Series,int(Valid)));
    if (!Valid) {D.FinishTestAndExit(TEXT("chiba_stop_failed_report.json"));return;}
    if (Capture) RequestShot(*FString::Printf(TEXT("JO%02d_%s.png"),DownRun?28-D.CheckIndex:D.CheckIndex+1,UTF8_TO_TCHAR(Path.vertexNodeIds[D.CheckIndex].c_str())));
    ++D.CheckIndex;
    D.SettleFrames=0;
    return;
}
