// Unscored pictures of the route navigator: colours, names, passing notes,
// settings and the coupling exercise after an automatic arrival at Yokokawa.
if(D.TestMode==TEXT("navlook")){
    struct Look{int slot;double m;int theme,english;const TCHAR* name;};
    static constexpr Look Looks[]={
        {52,500.,0,0,TEXT("01_gotemba_line")},{52,2646.,0,0,TEXT("02_kozu_yard")},{52,2720.,0,0,TEXT("03_after_yard")},
        {52,19351.,1,0,TEXT("04_tomei_vice")},{52,20514.,1,1,TEXT("05_tomei_english")},
        {73,700.,0,0,TEXT("06_takasaki_line")},{73,104000.,0,0,TEXT("07_shinetsu_line")},{73,133031.,0,0,TEXT("08_maruyama")},
        {73,135801.,1,1,TEXT("09_megane_vice")},{73,136600.,0,0,TEXT("10_kumanotaira")},{73,160000.,2,0,TEXT("11_shinano_custom")},
        {73,200000.,1,1,TEXT("12_shinano_english")},{73,262000.,0,0,TEXT("13_echigo")}};
    constexpr int Pictures=UE_ARRAY_COUNT(Looks);
    D.ScriptKey=EKeys::Invalid;
    const auto Stop=[&](bool Good){D.FinishTestAndExit(Good?TEXT("navlook_report.json"):TEXT("navlook_failed_report.json"));};
    if(D.CheckIndex<Pictures+6){
        const int At=D.CheckIndex;
        const Look& Now30=Looks[FMath::Min(At,Pictures-1)];
        if(At<Pictures && (D.TestTicks==1 || D.Index!=Now30.slot)){
            if(!D.Switch(Now30.slot) || !D.Run->setAutomatic(true)){Stop(false);return;}
            D.World.Quiet=true;D.View=0;D.HideHud=false;D.ShowNavigation=true;D.ShowTelemetry=false;
        }
        const auto& State=D.Run->state().currentSnapshot();
        if(At<Pictures){
            D.NavTheme.kind=Now30.theme;D.NavTheme.hue=140;D.NavEnglish=Now30.english;
            const double Until=FPlatformTime::Seconds()+.05;
            while(State.pathM<Now30.m && FPlatformTime::Seconds()<Until)for(int i=0;i<600 && State.pathM<Now30.m;++i){
                const double From=State.pathM;const auto Tick=State.tick;
                if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || State.phase==ot::sim::RunPhase::Failed){Stop(false);return;}
                D.Timing.observe(From,Tick,State.pathM,State.tick);
            }
            if(State.pathM<Now30.m)return;
            // One picture must fall in the English turn.
            if(At==11)for(int i=0;i<480 && !ot::nav::englishTurn(true,State.tick+20);++i)if(D.Run->advance(ot::sim::kFixedDt,{})!=1){Stop(false);return;}
        }else if(!D.SettleFrames){
            if(D.SettingsOpen)D.SettingsOpen=false;
            D.OpenPreferences();D.SettingsOpen=true;D.DraftGraphics=D.Graphics;
            constexpr int Rows[]={21,22,27,1,15,2};
            D.SettingsRow=Rows[At-Pictures];
            if(At-Pictures==2)ot::settings::aim(D.DraftGraphics,3);
            if(At-Pictures==5){ot::settings::aim(D.DraftGraphics,4);D.DraftGraphics.Resolution=2;}
            D.DraftNavEnglish=1;
            D.DraftNavTheme.kind=At==Pictures+1?ot::nav::Theme::Custom:ot::nav::Theme::Vice;
        }
        D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius,0.f,0.f);
        ++D.SettleFrames;
        if(D.SettleFrames==9)RequestShot(*FString::Printf(TEXT("%s.png"),At<Pictures?Now30.name:*FString::Printf(TEXT("%d_settings"),20+At-Pictures)));
        if(D.SettleFrames>=12){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"look\",\"index\":%d,\"m\":%.1f,\"kmh\":%.1f}"),At,State.pathM,State.speedMps*3.6));
            D.SettleFrames=0;++D.CheckIndex;
            D.SettingsOpen=false;
        }
        return;
    }
    // The express passes stations without a stop, so its call number differs
    // from the station number. From here the ordinary menu code takes over.
    const auto& State=D.Run->state().currentSnapshot();
    if(D.CheckIndex==Pictures+2){
        if(!D.Switch(73) || !D.Run->setAutomatic(true)){Stop(false);return;}
        D.NavTheme.kind=0;D.NavEnglish=0;D.PassIndex=0;++D.CheckIndex;return;
    }
    if(D.CheckIndex==Pictures+3){
        const double Until=FPlatformTime::Seconds()+.05;
        const auto There=[&]{return D.Run->state().currentSnapshot().phase==ot::sim::RunPhase::Stopped && D.StationTask()>=0;};
        while(!There() && FPlatformTime::Seconds()<Until)for(int i=0;i<600 && !There();++i)
            if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || D.Run->state().currentSnapshot().pathM>140000.){Stop(false);return;}
        if(!There())return;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"yokokawa\",\"call\":%d,\"m\":%.1f,\"auto\":%d}"),int(State.callIndex),State.pathM,int(D.Run->automatic())));
        ++D.CheckIndex;D.CheckHoldFrom=Now;return;
    }
    // Real seconds: the exercise must open by itself about 2 s after the stop.
    if(D.CheckIndex==Pictures+4){
        if(D.Link.active()){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"coupling_opened\",\"after_s\":%.2f}"),Now-D.CheckHoldFrom));
            ++D.CheckIndex;D.PassIndex=0;
        }else if(Now-D.CheckHoldFrom>12.){Stop(false);return;}
    }else{
        ++D.PassIndex;
        if(D.PassIndex==20)RequestShot(TEXT("30_coupling_opened.png"));
        if(D.PassIndex==24)D.ScriptKey=EKeys::Escape;
        if(D.PassIndex==40)RequestShot(TEXT("31_back_in_cab.png"));
        if(D.PassIndex>=44){Stop(!D.Link.active());return;}
    }
}
