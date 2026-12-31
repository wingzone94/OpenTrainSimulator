// Read the Shipping timetable and exercise the real selection model while
// running with -nullrhi. Never prepare an actor, audio bank, or player save.
if(Drive->TestMode==TEXT("weathermenu")) {
    const bool Headless=GUsingNullRHI && !FApp::CanEverRender() &&
        FParse::Param(FCommandLine::Get(),TEXT("nullrhi")) &&
        FParse::Param(FCommandLine::Get(),TEXT("nosound"));
    FString Directory;
    if(!FParse::Value(FCommandLine::Get(),TEXT("OTDriveOut="),Directory) || Directory.IsEmpty()){
        Drive.Reset();FPlatformMisc::RequestExit(false);return;
    }
    IFileManager::Get().MakeDirectory(*Directory,true);
    auto& Board=Drive->Home;
    bool Good=Headless && Drive->ReadDepartures() && Board.expanded();
    FString Records;
    int Checked=0,Started=0;
    if(Good){
        using Menu=ot::game::DepartureBoard;
        Board.routesPage(EOTWeather::Clear);
        Board.chooseArea(0);Board.pane=Menu::Pane::Trains;
        // Click the line, the train and the weather where they are drawn.
        for(int Slot=0;Slot<=ot::game::expansion::LastTrial && Good;++Slot) {
            const int Row=Board.rowFor(Slot);
            const auto Want=Menu::routeOf(Board.services[Row]);
            for(int Guard=0;Guard<40 && Board.line()!=Want;++Guard){
                const int Goal=Menu::place(Board.lines(),Want),Shown=FMath::Clamp(Goal-Board.firstLine(),0,Menu::lineRows-1);
                Board.apply(Board.hit(30.f,Menu::listTop+(Shown+.5f)*Menu::lineHeight));
            }
            for(int Guard=0;Guard<40 && Board.selection!=Row;++Guard){
                const int Goal=Menu::place(Board.trains(Want),Row),Shown=FMath::Clamp(Goal-Board.firstTrain(),0,Menu::trainRows-1);
                Board.apply(Board.hit(Menu::trainLeft+40.f,Menu::listTop+(Shown+.5f)*Menu::trainHeight));
            }
            Good=Good && Board.current().slot==Slot;
            for(int K=0;K<ot::weather::Count && Good;++K) {
                Board.apply(Board.cardHit(Menu::weatherX(K,500.f),Menu::weatherY(K),500.f));
                const auto& Entry=Board.current();
                Good=Entry.slot==Slot && Board.forecast==ot::weather::Choices[K].kind &&
                    Board.apply(Board.cardHit(200.f,Menu::startTop+20.f,500.f));
                const bool Launch=Slot==ot::game::hapi::Rapid || Slot==ot::game::expansion::NegishiSlot+2 ||
                                  ot::game::expansion::unoRow(Slot)>=0;
                if(Launch && Good){
                    Good=Drive->BeginSelectedTrip() && Drive->Index==Slot && Drive->Run &&
                        Drive->Run->state().service().id==Entry.serviceId && Drive->Weather==Board.forecast;
                    if(Good)++Started;
                }
                if(!Good)break;
                if(Checked++)Records+=TEXT(",");
                Records+=FString::Printf(TEXT("{\"slot\":%d,\"service\":\"%s\",\"class\":\"%s\",\"destination\":\"%s\",\"end\":\"%s\",\"weather\":\"%s\",\"code\":%d,\"started\":%d}"),
                    Slot,*U(Entry.serviceId),UTF8_TO_TCHAR(Entry.kind()),UTF8_TO_TCHAR(Entry.destination()),*U(Entry.end),
                    UTF8_TO_TCHAR(ot::weather::get(Board.forecast).label),int(Board.forecast),int(Launch));
            }
        }
    }
    Good=Good && Checked==(ot::game::expansion::LastTrial+1)*ot::weather::Count && Started==(2+ot::game::expansion::UnoChoices)*ot::weather::Count;
    const FString Report=FString::Printf(TEXT("{\"nullrhi\":%d,\"render\":%d,\"pass\":%d,\"checked\":%d,\"sessions\":%d,\"selections\":[%s]}"),
        int(GUsingNullRHI),int(FApp::CanEverRender()),int(Good),Checked,Started,*Records);
    FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Directory,Good?TEXT("weathermenu_report.json"):TEXT("weathermenu_failed_report.json")),
                                   FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    Drive.Reset();FPlatformMisc::RequestExit(false);return;
}
