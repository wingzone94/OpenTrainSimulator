// Offline film of an automatic run. Every picture is exactly 1/30 s of the
// simulation, however long it takes to draw, so this never measures speed.
// Pictures go to a pipe and the game's own mix (never a microphone) to a file.
if(D.TestMode==TEXT("film")){
    auto& Film=D.Film;
    const auto Fail=[&](const TCHAR* Why){
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"filmFailed\",\"why\":\"%s\"}"),Why));
        Film.close();
        D.FinishTestAndExit(TEXT("film_failed_report.json"));
    };
    FAudioDevice* Mix=GEngine?GEngine->GetMainAudioDeviceRaw():nullptr;
    if(D.TestTicks==1){
        int Slot=0,Call=0;
        float From=0.f,For=0.f;
        FString Pipe;
        FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),Slot);
        FParse::Value(FCommandLine::Get(),TEXT("OTFrom="),Call);
        FParse::Value(FCommandLine::Get(),TEXT("OTFilmFrom="),From);
        FParse::Value(FCommandLine::Get(),TEXT("OTFilmFor="),For);
        FParse::Value(FCommandLine::Get(),TEXT("OTFilmRest="),Film.rest);
        if(!FParse::Value(FCommandLine::Get(),TEXT("OTFilmPipe="),Pipe) || For<=0.f){Fail(TEXT("arguments"));return;}
        if(!Mix || !Mix->IsNonRealtime()){Fail(TEXT("audio device"));return;}
        if(Slot<0 || Slot>ot::game::expansion::LastTrial || !D.Switch(Slot)){Fail(TEXT("service"));return;}
        if(Call>0){
            using Travel=ot::game::StationTravel;
            Travel Seek;
            auto Result=Seek.start(*D.Run,Call)?Travel::Step::Busy:Travel::Step::Failed;
            const double Until=FPlatformTime::Seconds()+1.;
            while(Result==Travel::Step::Busy && FPlatformTime::Seconds()<Until)Result=Seek.step(600);
            // A long journey takes several frames, so the guard sees progress.
            while(Result==Travel::Step::Busy){D.MarkFrame(FPlatformTime::Seconds());++D.TestTicks;Result=Seek.step(20000);}
            auto Arrived=Result==Travel::Step::Arrived?Seek.take():nullptr;
            if(!Arrived){Fail(TEXT("station"));return;}
            D.Run=std::move(Arrived);
            D.Rate.reset();
            D.Timing.build(D.Guide,D.Run->state().resolvedPath(),D.Run->state().service());
            ++D.Generation;
        }
        if(!D.Run->setAutomatic(true)){Fail(TEXT("automatic"));return;}
        // Thirty pictures before the first kept one let the scenery settle.
        const int Skip=FMath::Max(0,FMath::RoundToInt(From*60.f)-60);
        for(int i=0;i<Skip;++i)if(D.Run->advance(ot::sim::kFixedDt,{})!=1){Fail(TEXT("skip"));return;}
        D.View=0;D.HideHud=false;D.ShowNavigation=true;D.ShowTelemetry=false;
        D.World.Quiet=false;
        if(!D.World.Audio.OpenOfflineTest(Mix)){Fail(TEXT("sounds"));return;}
        Film.wanted=FMath::RoundToInt(For*30.f);
        Film.warmup=30;
        if(!Film.open(TCHAR_TO_UTF8(*Pipe),TCHAR_TO_UTF8(*FPaths::Combine(D.TestOutDir,TEXT("film.f32"))))){Fail(TEXT("pipe"));return;}
        UGameViewportClient::OnScreenshotCaptured().AddLambda([this](int32 W,int32 H,const TArray<FColor>& Pixels){
            if(Drive)Drive->Film.picture(W,H,Pixels);
        });
    }
    if(Film.failed){Fail(TEXT("picture size or pipe"));return;}
    const auto& Now30=D.Run->state().currentSnapshot();
    if(Film.kept>=Film.wanted){
        Mix->UnregisterSubmixBufferListener(&Film);
        FAudioCommandFence Fence;Fence.BeginFence();Fence.Wait();
        Film.close();
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"film\",\"service\":\"%s\",\"pictures\":%d,\"w\":%d,\"h\":%d,\"samples\":%lld,\"channels\":%d,\"hz\":%d,\"m\":%.2f,\"tick\":%llu,\"call\":%d,\"missing\":%d}"),
            UTF8_TO_TCHAR(D.Run->state().service().id.c_str()),Film.kept,Film.width,Film.height,Film.samples,Film.channels,Film.hz,
            Now30.pathM,static_cast<unsigned long long>(Now30.tick),int(Now30.callIndex),D.World.Audio.Missing));
        D.FinishTestAndExit(TEXT("film_report.json"));return;
    }
    const double BeforeM=Now30.pathM;
    const auto BeforeTick=Now30.tick;
    for(int i=0;i<2;++i)if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || Now30.phase==ot::sim::RunPhase::Failed){Fail(TEXT("run"));return;}
    D.Timing.observe(BeforeM,BeforeTick,Now30.pathM,Now30.tick);
    D.LastThrottle=float(D.Run->controls().throttle);
    D.LastBrake=float(D.Run->controls().brake);
    D.MaxPathRecorded=FMath::Max(D.MaxPathRecorded,Now30.pathM);
    FApp::SetVolumeMultiplier(1.f);
    FApp::SetUnfocusedVolumeMultiplier(1.f);
    ot::present::UpdateContext(Now30.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
    if(Film.warmup>0){
        if(--Film.warmup==0){Film.rolling=true;Mix->RegisterSubmixBufferListener(&Film);}
    }
    if(Film.rolling)FScreenshotRequest::RequestScreenshot(FPaths::Combine(D.TestOutDir,TEXT("film.png")),false,false);
    if(Film.rest>0)FPlatformProcess::Sleep(Film.rest*.001f);
    return;
}
