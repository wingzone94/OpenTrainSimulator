        if (D.TestMode==TEXT("front")) {
            // Emit one simulated key edge through the SAME menu code used in
            // play. No writes to the user's graphics file in this mode.
            D.ScriptKey=EKeys::Invalid;
            using namespace ot::game;
            auto Screen=[&](const TCHAR* Name) {
                RequestShot(*FString::Printf(TEXT("%s.png"),Name));
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"navigation\",\"shot\":\"%s\",\"home\":%d,\"routes\":%d,\"selection\":%d,\"options\":%d,\"pause\":%d,\"index\":%d,\"tick\":%llu,\"hud\":%d,\"series\":%d,\"panel\":%d}"),
                    Name,int(D.Home.active()),int(D.Home.routes()),D.Home.selection,int(D.SettingsOpen),int(D.PauseOpen),D.Index,
                    static_cast<unsigned long long>(D.Run->state().currentSnapshot().tick),int(D.HudPref.active),D.World.Fleet.Series,D.World.Fleet.HeadboardPage));
            };
            switch (D.TestTicks) {
            case 28: Screen(TEXT("01_title"));break;
            case 32: case 33: D.ScriptKey=EKeys::Down;break;
            case 35: D.ScriptKey=EKeys::Enter;break;
            case 48: Screen(TEXT("02_settings"));break;
            case 51: D.ScriptKey=EKeys::Right;break;
            case 54: D.ScriptKey=EKeys::Gamepad_FaceButton_Right;break;
            case 62: Screen(TEXT("03_cancel"));break;
            case 64: case 65: D.ScriptKey=EKeys::Gamepad_DPad_Up;break;
            case 66: D.ScriptKey=EKeys::Gamepad_FaceButton_Bottom;break;
            case 84: Screen(TEXT("04_ofuna"));break;
            case 85: D.ScriptKey=EKeys::Down;break;
            case 86: D.ScriptKey=EKeys::Enter;break;
            case 87: D.ScriptKey=EKeys::Gamepad_DPad_Down;break;
            case 88: D.ScriptKey=EKeys::Enter;break;
            case 104: Screen(TEXT("05_airport"));break;
            case 105: D.ScriptKey=EKeys::Enter;break;
            case 106: D.ScriptKey=EKeys::Down;break;
            case 107: D.ScriptKey=EKeys::Enter;break;
            case 120: Screen(TEXT("06_kashima"));break;
            case 123: D.SettingsOpen=true;D.DraftGraphics=D.Graphics;D.OpenPreferences();D.SettingsRow=0;D.HudPref.open();break;
            case 126: D.ScriptKey=EKeys::Right;break;
            case 130: D.ScriptKey=EKeys::Enter;break;
            case 148: Screen(TEXT("07_apply"));break;
            case 151: D.ScriptKey=EKeys::Escape;break;
            case 156: D.ScriptKey=EKeys::Enter;break;
            case 160: D.Home.selection=D.Home.rowFor(8);D.Home.open=-1;break;
            case 163: D.Home.field=D.Home.fields()-1;break;
            case 169: D.ScriptKey=EKeys::Enter;break;
            case 195: Screen(TEXT("08_drive"));break;
            case 196:
                // The previous frame wrote a full-size PNG synchronously.
                // Deliver Enter on this frame, before the photo's IO time can
                // trigger a simulation timing pause and reverse the command.
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"afterDrivePhoto\",\"delayMs\":%.3f,\"alreadyPaused\":%d}"),
                    1000.*Elapsed,int(D.PauseOpen)));
                D.ScriptKey=EKeys::Enter;break;
            case 200: case 203: D.ScriptKey=EKeys::Up;break;
            case 211: Screen(TEXT("09_pause"));break;
            case 215: D.ScriptKey=EKeys::Enter;break;
            case 233: Screen(TEXT("10_back"));break;
            case 236: D.ScriptKey=EKeys::Enter;break;
            case 258: Screen(TEXT("11_resume"));break;
            case 266: D.FinishTestAndExit(TEXT("front_report.json"));return;
            default: break;
            }
        }
