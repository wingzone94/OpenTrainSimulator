    // Fixed, reproducible sight lines. The capture runs never contribute a score.
    if (D.TestMode==TEXT("landmarks")) {
        using namespace ot::sim;
        struct FMark { double M; const TCHAR* Label; };
        static constexpr FMark Places[]={
            {0.,TEXT("kurihama")},{6610.,TEXT("taura_portal")},{6999.,TEXT("taura")},
            {11935.,TEXT("zushi")},{25420.,TEXT("yokohama")},{25860.,TEXT("yokohama_exit")},
            {31070.,TEXT("river")},{36390.,TEXT("approach")},{38100.,TEXT("underground")},
            {38499.,TEXT("tokyo")},{59900.,TEXT("chiba")}
        };
        int First=0,Last=int(UE_ARRAY_COUNT(Places))-1;
        FParse::Value(FCommandLine::Get(),TEXT("OTFirst="),First);
        FParse::Value(FCommandLine::Get(),TEXT("OTLast="),Last);
        if (D.TestTicks==1) {
            if (First<0 || First>Last || Last>=int(UE_ARRAY_COUNT(Places))) {
                D.FinishTestAndExit(TEXT("range_failed_report.json"));return;
            }
            D.CheckIndex=First;
            D.World.Quiet=true;
            if(!D.Switch(3) || !D.Run->setAutomatic(true)) {
                D.FinishTestAndExit(TEXT("switch_failed_report.json"));return;
            }
            int T=1,W=0;
            FParse::Value(FCommandLine::Get(),TEXT("OTTime="),T);
            FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),W);
            D.TimeOfDay=EOTTimeOfDay(FMath::Clamp(T,0,3));
            D.Weather=EOTWeather(FMath::Clamp(W,0,2));
            D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
        }
        if (D.CheckIndex>Last) {
            D.FinishTestAndExit(TEXT("landmarks_report.json"));return;
        }
        const auto& Place=Places[D.CheckIndex];
        const auto& Snap=D.Run->state().currentSnapshot();
        for (int n=0;n<4100 && Snap.pathM<Place.M;++n) {
            if (D.Run->advance(kFixedDt,{})!=1 || Snap.phase==RunPhase::Failed || Snap.tick>800000) {
                D.FinishTestAndExit(TEXT("landmarks_failed_report.json"));return;
            }
        }
        if (Snap.pathM<Place.M)return;
        ot::present::UpdateContext(Snap.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
        D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius);
        if (++D.SettleFrames<8)return;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"mark\",\"scene\":\"%s\",\"m\":%.5f,\"tick\":%llu,\"view\":0}"),
            Place.Label,Snap.pathM,static_cast<unsigned long long>(Snap.tick)));
        RequestShot(*FString::Printf(TEXT("%s.png"),Place.Label));
        D.SettleFrames=0;
        ++D.CheckIndex;
        return;
    }
