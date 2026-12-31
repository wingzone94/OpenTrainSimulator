        if (D.TestMode==TEXT("maptest") && FParse::Param(FCommandLine::Get(),TEXT("OTChooser"))) {
#include "CheckChooser.inl"
        } else if (D.TestMode==TEXT("maptest") && FParse::Param(FCommandLine::Get(),TEXT("OTAtlas"))) {
            D.ScriptKey=EKeys::Invalid;
            auto Screen=[&](const TCHAR* Name) {
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"area\",\"shot\":\"%s\",\"row\":%d,\"confirm\":%d,\"busy\":%d,\"tick\":%llu,\"paused\":%d,\"slot\":%d}"),
                    Name,D.MapRow,int(D.MapConfirm),int(D.Travel.busy()),
                    static_cast<unsigned long long>(D.Run->state().currentSnapshot().tick),int(D.PauseOpen),D.Index));
                RequestShot(*FString::Printf(TEXT("%s.png"),Name));
            };
            switch(D.TestTicks) {
            case 8:Screen(TEXT("00_title"));break;
            case 9:D.ScriptKey=EKeys::Enter;break;
            case 13:Screen(TEXT("01_route"));break;
            case 14:{
                int MapSlot=ot::game::ChibaSlot;
                FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),MapSlot);
                if(MapSlot<0 || MapSlot>ot::game::expansion::LastTrial){
                    D.FinishTestAndExit(TEXT("area_invalid_slot_report.json"));return;
                }
                D.Home.routesPage();D.Home.pick(MapSlot);D.ScriptKey=EKeys::Enter;break;
            }
            case 18:D.ScriptKey=EKeys::Enter;break;
            case 19:case 20:case 21:D.ScriptKey=EKeys::Up;break;
            case 23:Screen(TEXT("02_pause"));break;
            case 24:D.ScriptKey=EKeys::Enter;break;
            case 25:case 26:D.ScriptKey=EKeys::PageDown;break;
            case 27:D.ScriptKey=EKeys::Left;break;
            case 29:Screen(TEXT("03_overview"));break;
            case 30:D.ScriptKey=EKeys::Enter;break;
            case 32:Screen(TEXT("04_confirm"));break;
            case 34:D.ScriptKey=EKeys::Escape;break;
            case 35:D.ScriptKey=EKeys::End;break;
            case 37:Screen(TEXT("05_chiba"));break;
            case 38:D.ScriptKey=EKeys::Right;break;
            case 39:Screen(TEXT("06_held"));break;
            case 40:D.ScriptKey=EKeys::Home;break;
            case 42:Screen(TEXT("07_origin"));break;
            case 44:D.FinishTestAndExit(TEXT("area_report.json"));return;
            }
        } else if (D.TestMode==TEXT("maptest")) {
            D.ScriptKey=EKeys::Invalid;
            const auto& St=D.Run->state().currentSnapshot();
            auto Event=[&](const TCHAR* Phase) {
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"map\",\"stage\":\"%s\",\"call\":%d,\"tick\":%llu,\"m\":%.4f,\"row\":%d,\"paused\":%d,\"busy\":%d,\"cars\":%d}"),
                    Phase,int(St.callIndex),static_cast<unsigned long long>(St.tick),St.pathM,D.MapRow,
                    int(D.PauseOpen),int(D.Travel.busy()),int(St.carCount)));
            };
            if (D.TestTicks>640 || D.MapError) {
                Event(TEXT("failed"));D.FinishTestAndExit(TEXT("map_failed_report.json"));return;
            }
            if (D.TestTicks==15 && FParse::Param(FCommandLine::Get(),TEXT("OTMapShort"))) {
                D.FinishTestAndExit(TEXT("map_short_report.json"));return;
            }
            if (D.TestTicks<25) {
                switch(D.TestTicks) {
                case 2:D.Home.routesPage();D.Home.pick(ot::game::TokyoSlot);D.ScriptKey=EKeys::Enter;break;
                case 5:D.ScriptKey=EKeys::Enter;break;
                case 6:case 7:case 8:D.ScriptKey=EKeys::Up;break;
                case 10:Event(TEXT("pause"));RequestShot(TEXT("01_pause.png"));break;
                case 11:D.ScriptKey=EKeys::Enter;break;
                case 12:D.ScriptKey=EKeys::PageDown;break;
                case 14:Event(TEXT("open"));RequestShot(TEXT("02_map.png"));break;
                case 15:D.ScriptKey=EKeys::Enter;break;
                case 16:D.ScriptKey=EKeys::Enter;break;
                case 19:Event(TEXT("busy"));D.ScriptKey=EKeys::Escape;break;
                case 20:Event(TEXT("cancel"));D.ScriptKey=EKeys::Gamepad_FaceButton_Bottom;break;
                case 22:RequestShot(TEXT("03_confirm.png"));break;
                case 23:D.ScriptKey=EKeys::Enter;break;
                }
            } else if (!D.Travel.busy()) {
                switch(++D.CheckIndex) {
                case 1:Event(TEXT("arrived"));D.ScriptKey=EKeys::Enter;break;
                case 2:D.ScriptKey=EKeys::M;break;
                case 3:case 4:D.ScriptKey=EKeys::Left;break;
                case 5:Event(TEXT("west"));RequestShot(TEXT("04_return.png"));break;
                case 6:case 7:D.ScriptKey=EKeys::Enter;break;
                case 8:Event(TEXT("rewound"));D.ScriptKey=EKeys::F5;break;
                case 9:D.ScriptKey=EKeys::F9;break;
                case 10:Event(TEXT("restored"));RequestShot(TEXT("05_kosugi.png"));break;
                case 11:D.FinishTestAndExit(TEXT("map_report.json"));return;
                }
            }
        }
