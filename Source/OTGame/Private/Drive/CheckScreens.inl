// Switches between window and full screen as the menu does, and writes down
// every size on the way. Pictures are taken from outside by the runner.
if(D.TestMode==TEXT("screens")){
    static double Begin=0.,Turn=0.;
    static int Turns=0;
    static FString Before;
    static bool Shot=true;
    if(Begin<=0.){Begin=Turn=Now;D.PlainSwitch=FParse::Param(FCommandLine::Get(),TEXT("OTPlainSwitch"));}
    if(const auto Pane=GetWorld()->GetGameViewport()->GetWindow()){
        const auto Client=Pane->GetClientSizeInScreen(),View=Pane->GetViewportSize();
        const auto Scene=GetWorld()->GetGameViewport()->GetGameViewport()->GetSizeXY();
        const FString Line=FString::Printf(TEXT("\"mode\":%d,\"client\":\"%.0fx%.0f\",\"view\":\"%.0fx%.0f\",\"scene\":\"%dx%d\",\"wanted\":\"%dx%d\",\"drawable\":\"%dx%d\",\"held\":%d"),
            int(Pane->GetWindowMode()),Client.X,Client.Y,View.X,View.Y,Scene.X,Scene.Y,D.WantedOutput.X,D.WantedOutput.Y,D.DrawnPx.X,D.DrawnPx.Y,D.PauseOpen?1:0);
        if(Line!=Before){Before=Line;D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"screen\",\"s\":%.2f,\"turn\":%d,%s}"),Now-Begin,Turns,*Line));
            UE_LOG(LogTemp,Display,TEXT("OTSCREEN %.2f turn %d %s"),Now-Begin,Turns,*Line);}
    }
    if(!Shot && Now-Turn>5.){Shot=true;FScreenshotRequest::RequestScreenshot(FPaths::Combine(D.TestOutDir,FString::Printf(TEXT("turn%d.png"),Turns)),true,false);}
    if(Turns<4 && Now-Turn>8.){
        ++Turns;Turn=Now;Shot=false;
        D.Graphics.FullScreen=!D.Graphics.FullScreen;
        D.ApplyResolution();
    }else if(Turns==4 && Now-Turn>8.){D.FinishTestAndExit(TEXT("screens_report.json"));return;}
}
