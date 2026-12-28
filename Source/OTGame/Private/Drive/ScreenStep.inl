    // The display under the window, the size of the drawable and the inner size.
    {
        auto Seen=ot::hdr::Screen(PaneHandle,Now<D.WatchOutputUntil);
        int32 Pretend=0;
        // Pretend that a cable was pulled, for the isolated picture test only.
        if(!D.TestMode.IsEmpty() && FParse::Value(FCommandLine::Get(),TEXT("OTOtherDisplay="),Pretend) && D.TestTicks>=Pretend) {
            Seen={77,1920,1080,1920,1000,200,120,2};
        }
        D.DrawnPx=FIntPoint(Seen.drawW,Seen.drawH);
        const auto Change=D.Display.look(Seen,Now);
        using Event=ot::settings::DisplayWatch::Event;
        if(Change==Event::Changed && D.HoldOnDisplay)D.SetHeld();
        if(Change==Event::Settled && D.LiveScreen() && !D.Benchmark.active())D.ApplyResolution();
        if(D.LiveScreen() && D.WantedOutput.X<1 && D.Display.current().known() && !D.OutputSized && !D.Benchmark.active()) {
            D.OutputSized=true;D.ApplyResolution();
        }
        D.KeepOutput(GetWorld()->GetGameViewport(),Now);
        if(!D.PauseOpen)D.PauseNote.Empty();
        // Measurements and recorded pictures keep a fixed inner size.
        const bool Adapt=(D.TestMode.IsEmpty() || FParse::Param(FCommandLine::Get(),TEXT("OTAdapt"))) &&
            D.Graphics.AutoInner && !D.Benchmark.active() && D.Graphics.AntiAliasing==2;
        if(!Adapt) {
            if(D.Adapting) {D.Adapting=false;if(!D.Benchmark.active())D.SetInner(D.Graphics.ScreenPercentage);}
        } else {
            if(!D.Adapting || D.InnerSize.ceiling()!=FMath::Max(50,D.Graphics.ScreenPercentage)) {
                D.Adapting=true;D.InnerSize.reset(D.Graphics.ScreenPercentage);D.SetInner(D.InnerSize.percent());
            }
            if((D.HasFocus || !D.TestMode.IsEmpty()) && D.InnerSize.sample(D.LastGpuMs,Elapsed,D.Graphics.MaxFps))D.SetInner(D.InnerSize.percent());
        }
        if(!D.ProbeSets.IsEmpty() && !D.TestMode.IsEmpty()) {
            TArray<FString> Items;D.ProbeSets.ParseIntoArray(Items,TEXT("+"));
            for(const auto& Item:Items) {
                FString Name,Value;
                if(Item.Split(TEXT(":"),&Name,&Value))if(auto* C=IConsoleManager::Get().FindConsoleVariable(*Name))
                    C->Set(*Value,ECVF_SetByConsole);
            }
            D.ProbeSets.Empty();
        }
    }
