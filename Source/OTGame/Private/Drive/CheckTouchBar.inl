#if PLATFORM_MAC
    if (D.TestMode==TEXT("touchbar")) {
        D.ScriptKey=EKeys::Invalid;
        D.World.Quiet=true;
        // Drive the real native control via its AppKit target/action. Only the
        // test waits for AppKit; player taps and display updates are async.
        auto InspectBar=[&](const TCHAR* Name,int Tap=-1) {
            const auto P=D.QualityBar.Probe(BarHost,Tap);
            const auto Size=Client->Viewport->GetSizeXY();
            const auto& S=D.Run->state().currentSnapshot();
            D.EventLogJson.Add(FString::Printf(
                TEXT("{\"event\":\"bar\",\"stage\":\"%s\",\"attached\":%d,\"key\":%d,\"visible\":%d,\"selected\":%d,\"sent\":%d,\"preset\":%d,\"cap\":%d,\"width\":%d,\"height\":%d,\"tick\":%llu,\"paused\":%d}"),
                Name,int(P.Attached),int(P.Key),int(P.Visible),P.Selected,int(P.Sent),int(D.Graphics.Preset),int(GEngine->GetMaxFPS()),
                Size.X,Size.Y,static_cast<unsigned long long>(S.tick),int(D.PauseOpen)));
        };
        switch (D.TestTicks) {
        case 2: InspectBar(TEXT("title")); D.Home.routesPage();D.Home.selection=D.Home.rowFor(ot::game::TokyoSlot);D.Home.field=D.Home.fields()-1;D.ScriptKey=EKeys::Enter;break;
        case 6: D.ScriptKey=EKeys::D;break;
        case 20: InspectBar(TEXT("standard"),1);break;
        case 26: InspectBar(TEXT("ultra"),2);break;
        case 34: InspectBar(TEXT("prime"),0);break;
        case 41: InspectBar(TEXT("back"));D.ScriptKey=EKeys::F4;break;
        case 45: InspectBar(TEXT("keyboard"));D.ScriptKey=EKeys::Enter;break;
        case 48: InspectBar(TEXT("pause"));D.ScriptKey=EKeys::O;break;
        case 50: InspectBar(TEXT("settings"));D.ScriptKey=EKeys::Down;break;
        case 51: D.ScriptKey=EKeys::Left;break;
        case 52: D.ScriptKey=EKeys::Enter;break;
        case 54: D.ScriptKey=EKeys::Enter;break;
        case 60:
            InspectBar(TEXT("resumed"));
            D.GraphicsSaveRestoreOk=D.LoadGraphicsSettings() && D.Graphics.Preset==EOTQualityPreset::Low &&
                D.Graphics.MaxFps==30 && D.Graphics.Resolution==0;
            D.FinishTestAndExit(TEXT("touchbar_report.json"));return;
        default:break;
        }
    }
#endif
