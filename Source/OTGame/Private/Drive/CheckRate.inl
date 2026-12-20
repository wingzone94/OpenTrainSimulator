// Keyboard and pause menu use the same rate state as the fixed-step run.
// The test clock supplies 1/30 s per active input frame. Photos are unscored.
if(D.TestMode==TEXT("rate")){
    const int Frame=D.TestTicks;
    D.ScriptKey=EKeys::Invalid;
    if(Frame==1){
        if(!D.Switch(ot::game::hapi::Rapid) || !D.Run->setAutomatic(true)){
            D.FinishTestAndExit(TEXT("rate_start_failed_report.json"));return;
        }
        D.World.Quiet=true;
        D.View=0;
        D.MapStyle=0;D.DistanceUnit=0;D.AnnouncementMode=0;
    }
    auto CheckRate=[&](int Expected,int Tick,bool Paused,const TCHAR* Shot){
        const auto& FrameInfo=D.Run->state().currentSnapshot();
        const bool Valid=D.Rate.factor==Expected && D.PauseOpen==Paused && int(FrameInfo.tick)==Tick;
        D.EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"rate\",\"frame\":%d,\"tick\":%d,\"factor\":%d,\"pause\":%d,\"valid\":%d}"),
            Frame,int(FrameInfo.tick),D.Rate.factor,int(D.PauseOpen),int(Valid)));
        if(!Valid)++D.CheckIndex;
        if(Shot && !FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))RequestShot(Shot);
    };
    switch(Frame){
    case 7:case 13:case 32:case 35:D.ScriptKey=EKeys::F7;break;
    case 6:CheckRate(1,10,false,nullptr);break;
    case 11:CheckRate(2,28,false,TEXT("01_double.png"));break;
    case 17:CheckRate(4,68,false,TEXT("02_quad.png"));break;
    case 19:D.ScriptKey=EKeys::Enter;break;
    case 20:case 21:case 22:case 23:case 24:case 25:D.ScriptKey=EKeys::Down;break;
    case 26:CheckRate(4,84,true,nullptr);D.ScriptKey=EKeys::Left;break;
    case 27:CheckRate(2,84,true,TEXT("03_pause.png"));break;
    case 28:D.ScriptKey=EKeys::Escape;break;
    case 31:CheckRate(2,92,false,nullptr);break;
    case 34:CheckRate(4,112,false,nullptr);break;
    case 39:CheckRate(1,128,false,TEXT("04_normal.png"));break;
    case 43:case 57:D.ScriptKey=EKeys::O;break;
    case 44:case 45:case 46:case 47:case 58:case 59:case 60:case 61:D.ScriptKey=EKeys::Up;break;
    case 48:case 50:case 52:case 62:case 64:case 66:D.ScriptKey=EKeys::Right;break;
    case 49:case 51:case 63:case 65:D.ScriptKey=EKeys::Down;break;
    case 53:
        if(!D.SettingsOpen || D.SettingsRow!=15 || D.DraftMapStyle!=1 ||
           D.DraftDistanceUnit!=1 || D.DraftAnnouncementMode!=1)++D.CheckIndex;
        if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))RequestShot(TEXT("05_map_menu.png"));
        break;
    case 54:D.ScriptKey=EKeys::Escape;break;
    case 55:if(D.MapStyle || D.DistanceUnit || D.AnnouncementMode || D.SettingsOpen)++D.CheckIndex;break;
    case 67:D.ScriptKey=EKeys::Enter;break;
    case 69:{
        const bool Applied=D.MapStyle==1 && D.DistanceUnit==1 && D.AnnouncementMode==1 && !D.SettingsOpen;
        D.MapStyle=D.DistanceUnit=D.AnnouncementMode=0;
        const bool Stored=D.LoadGraphicsSettings() && Applied && D.MapStyle==1 && D.DistanceUnit==1 && D.AnnouncementMode==1;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"map_settings\",\"style\":%d,\"reloaded\":%d}"),D.MapStyle,int(Stored)));
        if(!Stored)++D.CheckIndex;
        break;
    }
    case 72:D.ScriptKey=EKeys::H;break;
    case 74:
        if(!D.ShowHelp)++D.CheckIndex;
        if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))RequestShot(TEXT("06_help.png"));
        break;
    case 76:D.ScriptKey=EKeys::H;break;
    case 80:
        if(D.ShowHelp || !D.ShowNavigation)++D.CheckIndex;
        if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))RequestShot(TEXT("07_navigation.png"));
        break;
    case 84:D.FinishTestAndExit(D.CheckIndex==0?TEXT("rate_report.json"):TEXT("rate_failed_report.json"));return;
    }
}
