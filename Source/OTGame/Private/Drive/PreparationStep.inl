    if(D.Startup.active()) {
        using Prep=ot::startup::Preparation;
        auto& Work=D.Startup;
        Work.observe(Now,FShaderPipelineCache::NumPrecompilesRemaining());
        const bool Testing=D.TestMode==TEXT("startup");
        if(Testing) {
            ++D.TestTicks;
            D.MarkFrame(Now);
        }
        if(!D.Run || (Work.drawing() && Now-Work.entered>6.))Work.interrupt(Now);
        if(Work.fenceNeeded()) {
            // The renderer has now received the previous frame. A fence in
            // the same tick as World.Update would precede that frame's draw.
            D.PrepFence.BeginFence();
            Work.waiting=true;
        }
        Work.advance(Now,D.Monitor.SampleCount.load(std::memory_order_acquire),
                     Work.waiting && D.PrepFence.IsFenceComplete());
        if(Work.drawing() && !Work.submitted) {
            Work.submit(D.Monitor.SampleCount.load(std::memory_order_acquire));
            if(Work.stage==Prep::Fleet || Work.stage==Prep::Title) {
                D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
                D.DisplayTrain(Camera);
            } else {
                D.World.ApplyEnvironment(EOTTimeOfDay::Day,
                    Work.stage==Prep::Rain?EOTWeather::Rain:EOTWeather::Clear);
                D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius);
            }
            if(Testing)FScreenshotRequest::RequestScreenshot(FPaths::Combine(D.TestOutDir,
                FString::Printf(TEXT("%02d_ready.png"),int(Work.stage)+1)),false,false);
        }
        if(!Work.active()) {
            if(Work.interrupted) {
                D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
                D.DisplayTrain(Camera);
                D.Status=TEXT("初回描画の一部を確認できませんでした");
            }
            D.Monitor.Close();
            if (!Testing) D.World.Quiet=false;
            const double Ready=FPlatformTime::Seconds();
            const auto Folder=FPaths::Combine(Testing?D.TestOutDir:FPaths::ProjectSavedDir(),TEXT("Performance"));
            auto& Files=IFileManager::Get();
            Files.MakeDirectory(*Folder,true);
            const auto File=FPaths::Combine(Folder,TEXT("Startup.csv"));
            const bool First=Files.FileSize(*File)<=0;
            FString Row;
            if(First)Row=TEXT("utc,session,requires_cooked,pso_enabled,pso_initial,pso_peak,pso_pending,pso_background,fleet_ms,route_ms,rain_ms,title_ms,cache_wait_ms,begin_play_ms,preparation_ms,engine_to_title_ms,completed_draws,partial,thermal\n");
            Row+=FString::Printf(TEXT("%s,%s,%d,%d,%u,%u,%u,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d\n"),
                *FDateTime::UtcNow().ToIso8601(),First?TEXT("first"):TEXT("restart"),
                int(FPlatformProperties::RequiresCookedData()),int(D.CacheEnabled),Work.initial,Work.peak,Work.queue,
                int(Work.background),1.e3*Work.durations[0],1.e3*Work.durations[1],1.e3*Work.durations[2],
                1.e3*Work.durations[3],1.e3*Work.durations[4],D.LoadMs,(Ready-Work.begin)*1.e3,(Ready-GStartTime)*1.e3,
                Work.completed(),int(Work.interrupted),ot::present::ThermalState());
            D.PrepLogged=FFileHelper::SaveStringToFile(Row,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
                                                        &Files,FILEWRITE_Append);
            if(!D.PrepLogged)D.Status=TEXT("起動時間の記録に失敗しました");
            D.LastTime=FPlatformTime::Seconds();
            D.FrameTimes.Reset();D.FrameIndex=0;
            if(Testing)FScreenshotRequest::RequestScreenshot(FPaths::Combine(D.TestOutDir,TEXT("05_title.png")),false,false);
        }
        return;
    }
