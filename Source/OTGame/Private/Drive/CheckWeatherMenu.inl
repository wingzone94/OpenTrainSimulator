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
        Board.pickRoute(EOTWeather::Clear);
        for(int Slot=0;Slot<=ot::game::expansion::Last && Good;++Slot) {
            const int Row=Board.rowFor(Slot);
            auto Target=Board;
            Target.selection=Row;
            for(int Field=0;Field<Target.weatherField();++Field){
                Board.open=Board.hitField(30.f,Board.top(Field)+8.f);
                Board.option=Target.value(Field);
                const float Y=Board.listTop(Field)+(Board.option-Board.firstOption()+.5f)*Board.rowHeight;
                Board.selectOption(Board.hitOption(28.f,Y));
                Good=Good && Board.open==(Field==0?1:-1);
            }
            Good=Good && Board.current().slot==Slot;
            for(int K=0;K<ot::weather::Count && Good;++K) {
                const int Field=Board.weatherField();
                Board.open=Board.hitField(46.f,Board.top(Field)+19.f);
                Board.option=K;
                Board.selectOption(Board.hitOption(64.f,Board.listTop(Field)+(K+.5f)*Board.rowHeight));
                const auto& Entry=Board.current();
                Good=Board.open<0 && Entry.slot==Slot && Board.forecast==ot::weather::Choices[K].kind &&
                    Board.hitField(215.f,Board.startTop+28.f)==Board.fields()-1;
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
    Good=Good && Checked==(ot::game::expansion::Last+1)*ot::weather::Count && Started==(2+ot::game::expansion::UnoChoices)*ot::weather::Count;
    const FString Report=FString::Printf(TEXT("{\"nullrhi\":%d,\"render\":%d,\"pass\":%d,\"checked\":%d,\"sessions\":%d,\"selections\":[%s]}"),
        int(GUsingNullRHI),int(FApp::CanEverRender()),int(Good),Checked,Started,*Records);
    FFileHelper::SaveStringToFile(Report,*FPaths::Combine(Directory,Good?TEXT("weathermenu_report.json"):TEXT("weathermenu_failed_report.json")),
                                   FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    Drive.Reset();FPlatformMisc::RequestExit(false);return;
}
