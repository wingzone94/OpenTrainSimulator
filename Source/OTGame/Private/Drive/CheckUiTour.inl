// A walk through every screen of the drive, by key edges, for pictures only.
if(D.TestMode==TEXT("uitour")){
    const int Frame=D.TestTicks;
    D.ScriptKey=EKeys::Invalid;
    if(Frame==1){
        int Slot=0;
        FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),Slot);
        if(!D.Switch(Slot) || !D.Run->setAutomatic(true)){D.FinishTestAndExit(TEXT("uitour_failed_report.json"));return;}
        D.World.Quiet=true;D.View=0;
    }
    static bool Good=true;
    const auto Must=[&](bool Yes,const TCHAR* What){
        if(!Yes){Good=false;D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"uitour\",\"wrong\":\"%s\"}"),What));}
    };
    switch(Frame){
    case 10:RequestShot(TEXT("01_drive.png"));break;
    case 12:D.ScriptKey=EKeys::H;break;
    case 15:Must(D.ShowHelp && D.HelpPage==0,TEXT("help"));RequestShot(TEXT("02_keyboard.png"));break;
    case 17:D.ScriptKey=EKeys::Right;break;
    case 20:Must(D.HelpPage==1,TEXT("pad"));D.HelpPad=0;break;
    case 22:RequestShot(TEXT("03_pad.png"));break;
    case 24:D.HelpPad=1;break;
    case 26:RequestShot(TEXT("04_pad_switch.png"));break;
    case 28:D.HelpPad=-1;D.ScriptKey=EKeys::Escape;break;
    case 31:Must(!D.ShowHelp && !D.PauseOpen,TEXT("help closed"));D.ScriptKey=EKeys::O;break;
    case 34:Must(D.SettingsOpen,TEXT("settings"));RequestShot(TEXT("05_settings_1.png"));break;
    case 36:case 41:case 46:D.ScriptKey=EKeys::E;break;
    case 39:RequestShot(TEXT("06_settings_2.png"));break;
    case 44:RequestShot(TEXT("07_settings_3.png"));break;
    case 49:RequestShot(TEXT("08_settings_4.png"));break;
    case 51:D.ScriptKey=EKeys::Escape;break;
    case 54:Must(!D.SettingsOpen,TEXT("settings closed"));D.ScriptKey=EKeys::F1;break;
    case 57:Must(D.TimetablePage>=0,TEXT("timetable"));RequestShot(TEXT("09_timetable.png"));break;
    case 59:D.ScriptKey=EKeys::Escape;break;
    case 62:D.ScriptKey=EKeys::Enter;break;
    case 65:Must(D.PauseOpen,TEXT("pause"));RequestShot(TEXT("10_pause.png"));break;
    case 67:D.ScriptKey=EKeys::Escape;break;
    case 70:Must(!D.PauseOpen,TEXT("pause closed"));RequestShot(TEXT("11_back.png"));break;
    case 74:D.FinishTestAndExit(Good?TEXT("uitour_report.json"):TEXT("uitour_failed_report.json"));return;
    }
}
