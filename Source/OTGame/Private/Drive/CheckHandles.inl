        if (D.TestMode==TEXT("handles")) {
            D.ScriptKey=EKeys::Invalid;
            if (D.TestTicks==1) {
                int Series=0;
                FParse::Value(FCommandLine::Get(),TEXT("OTTrain="),Series);
                if(Series<0 || Series>2 || !D.Switch(ot::game::ChibaSlot+Series)) {
                    D.FinishTestAndExit(TEXT("handle_start_failed_report.json"));return;
                }
                D.World.Quiet=true;
                D.View=0;
            }
            // Record before accepting the next key. The photo frames never
            // change the selection. All notches use the live input path.
            auto Photo=[&](const TCHAR* Title) {
                if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))
                    RequestShot(*FString::Printf(TEXT("%s.png"),Title));
                const auto H=D.CurrentHandles();
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"indication\",\"shot\":\"%s\",\"series\":%d,\"view\":%d,\"auto\":%d,\"power\":%d,\"brake\":%d,\"powerPct\":%d,\"brakePct\":%d,\"actualPower\":%.7f,\"actualBrake\":%.7f,\"timetable\":%d,\"pause\":%d}"),
                    Title,D.World.Fleet.Series,D.View,int(D.Run->automatic()),H.power.step,H.brake.step,
                    H.power.percent,H.brake.percent,D.Run->controls().throttle,D.Run->controls().brake,
                    D.TimetablePage,int(D.PauseOpen)));
            };
            switch(D.TestTicks) {
            case 6:Photo(TEXT("01_neutral"));break;
            case 8:case 9:case 10:case 13:case 14:D.ScriptKey=EKeys::Up;break;
            case 11:Photo(TEXT("02_power3"));break;
            case 15:Photo(TEXT("03_power5"));break;
            case 16:D.ScriptKey=EKeys::V;break;
            case 18:case 19:case 20:case 21:case 22:
            case 25:case 26:case 27:case 28:case 31:case 32:case 33:case 34:D.ScriptKey=EKeys::Down;break;
            case 23:Photo(TEXT("04_coast"));break;
            case 29:Photo(TEXT("05_brake4"));break;
            case 35:Photo(TEXT("06_brake8"));break;
            case 37:D.ScriptKey=EKeys::F1;break;
            case 39:Photo(TEXT("07_schedule"));break;
            case 41:case 44:D.ScriptKey=EKeys::Right;break;
            case 42:Photo(TEXT("08_schedule"));break;
            case 45:Photo(TEXT("09_schedule"));break;
            case 47:D.ScriptKey=EKeys::Escape;break;
            case 49:D.ScriptKey=EKeys::Enter;break;
            case 51:Photo(TEXT("10_released"));break;
            case 52:D.ScriptKey=EKeys::C;break;
            case 54:D.ScriptKey=EKeys::D;break;
            case 58:Photo(TEXT("11_auto"));break;
            case 59:D.ScriptKey=EKeys::Down;break;
            case 61:Photo(TEXT("12_override"));break;
            case 63:D.FinishTestAndExit(TEXT("handles_report.json"));return;
            }
        }
