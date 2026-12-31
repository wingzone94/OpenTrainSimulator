// Fixed-step vehicle footage. No frame interpolation, state injection or
// benchmark mode. Pre-roll every edit point before requesting GPU frames.
if(D.TestMode==TEXT("sequence")){
    constexpr int FramesPerCut=96;
    if(D.TestTicks==1){
        int SlotFilm=ot::game::TokyoSlot,HourFilm=1,WeatherFilm=0;
        FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),SlotFilm);
        FParse::Value(FCommandLine::Get(),TEXT("OTTime="),HourFilm);
        FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),WeatherFilm);
        if(SlotFilm<0 || SlotFilm>ot::game::expansion::LastTrial || !D.Switch(SlotFilm) || !D.Run->setAutomatic(true)){
            D.FinishTestAndExit(TEXT("sequence_route_failed_report.json"));return;
        }
        FString StartsFilm(TEXT("18747+18819+19091+19483+19946"));
        FString CustomFilm;
        if(FParse::Value(FCommandLine::Get(),TEXT("OTFocusList="),CustomFilm,false))StartsFilm=CustomFilm;
        TArray<FString> CutsFilm;
        StartsFilm.ParseIntoArray(CutsFilm,TEXT("+"),false);
        for(auto& Entry:CutsFilm){
            int CutM=0;
            if(!LexTryParseString(CutM,*Entry) || CutM<0 || CutM+90.>D.Run->state().resolvedPath().totalLengthM ||
               (D.ProbeStops.Num() && CutM<D.ProbeStops.Last()+60) || D.ProbeStops.Num()>=6){
                D.FinishTestAndExit(TEXT("sequence_cuts_failed_report.json"));return;
            }
            D.ProbeStops.Add(CutM);
        }
        int ViewFilm=0;
        FParse::Value(FCommandLine::Get(),TEXT("OTFilmView="),ViewFilm);
        if(ViewFilm<0 || ViewFilm>2){
            D.FinishTestAndExit(TEXT("sequence_view_failed_report.json"));return;
        }
        D.View=ViewFilm;D.World.Cab.yaw=0.f;D.HideHud=!FParse::Param(FCommandLine::Get(),TEXT("OTFilmHud"));
        D.ShowNavigation=!D.HideHud;D.ShowTelemetry=false;D.World.Quiet=true;
        D.TimeOfDay=EOTTimeOfDay(FMath::Clamp(HourFilm,0,3));
        D.Weather=ot::weather::fromId(WeatherFilm);
        D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
        D.CheckIndex=0;D.SettleFrames=0;
    }
    if(!D.ProbeStops.IsValidIndex(D.CheckIndex)){
        const bool Valid=D.ProbeStops.Num()>0 && D.World.Fleet.Missing==0 && D.World.FastLine.Missing==0 &&
            D.World.CityLine.Missing==0 && D.World.CrossLine.Missing==0;
        D.FinishTestAndExit(Valid?TEXT("sequence_report.json"):TEXT("sequence_assets_failed_report.json"));return;
    }
    const auto& FilmState=D.Run->state().currentSnapshot();
    const double CutAt=D.ProbeStops[D.CheckIndex],StartFilm=FilmState.pathM;
    const double BeganFilm=FPlatformTime::Seconds();
    const bool InCut=D.SettleFrames>0;
    int Advanced=0;
    while(InCut?Advanced<2:FilmState.pathM<CutAt){
        if(D.TestTicks>2850 || D.Run->advance(ot::sim::kFixedDt,{})!=1 ||
            FilmState.phase==ot::sim::RunPhase::Completed || FilmState.phase==ot::sim::RunPhase::Failed){
            D.FinishTestAndExit(TEXT("sequence_tick_failed_report.json"));return;
        }
        ++Advanced;
        if(!InCut && (FilmState.pathM>=StartFilm+320. || Advanced>=2400 ||
            (Advanced%64==0 && FPlatformTime::Seconds()-BeganFilm>.01)))break;
    }
    ot::present::UpdateContext(FilmState.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,-1,D.Angle,D.Radius,
        float(D.Run->controls().throttle),float(D.Run->controls().brake));
    if(FilmState.pathM<CutAt)return;
    if(++D.SettleFrames<=14)return;
    const int FrameFilm=D.SettleFrames-15;
    const int NumberFilm=FramesPerCut*D.CheckIndex+FrameFilm;
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"film\",\"frame\":%d,\"shot\":%d,\"start\":%.0f,\"tick\":%llu,\"m\":%.5f,\"kmh\":%.3f,\"fast\":%d,\"local\":%d,\"cross\":%d,\"view\":%d}"),
        NumberFilm,D.CheckIndex,CutAt,static_cast<unsigned long long>(FilmState.tick),FilmState.pathM,
        FilmState.speedMps*3.6,D.World.FastLine.Current.family,D.World.CityLine.Current.family,D.World.CrossLine.Current.family,D.View));
    RequestShot(*FString::Printf(TEXT("frame_%04d.png"),NumberFilm));
    if(FrameFilm+1==FramesPerCut){
        ++D.CheckIndex;D.SettleFrames=0;
        if(D.ProbeStops.IsValidIndex(D.CheckIndex) && D.ProbeStops[D.CheckIndex]<FilmState.pathM){
            D.FinishTestAndExit(TEXT("sequence_overlap_failed_report.json"));return;
        }
    }
    return;
}
