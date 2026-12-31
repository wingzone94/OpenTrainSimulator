// Isolated functional run. Route choice, weather, automatic drive, pause,
// timetable, resume and quit all use the live menu key-edge handlers.
if(D.TestMode==TEXT("playcheck")) {
    D.ScriptKey=EKeys::Invalid;
    int ServiceSlot=ot::game::expansion::GotembaSlot,SkyId=3,MinMetres=530;
    FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),ServiceSlot);
    FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),SkyId);
    FParse::Value(FCommandLine::Get(),TEXT("OTLastM="),MinMetres);
    const auto& State=D.Run->state().currentSnapshot();
    ot::present::UpdateContext(State.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
    auto Checkpoint=[&](const TCHAR* Label,bool Photo=false) {
        D.EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"play\",\"state\":\"%s\",\"stage\":%d,\"frame\":%d,\"tick\":%llu,\"m\":%.3f,\"slot\":%d,\"sky\":%d,\"paused\":%d,\"tab\":%d,\"seconds\":%.4f,\"presented\":%llu}"),
            Label,D.CheckIndex,D.TestTicks,static_cast<unsigned long long>(State.tick),State.pathM,D.Index,
            int(D.Weather),int(D.PauseOpen),D.TimetablePage,Now-D.TestStartSec,
            static_cast<unsigned long long>(ot::present::PresentedCount())));
        if(Photo && FParse::Param(FCommandLine::Get(),TEXT("OTPlayPhotos")))
            RequestShot(*FString::Printf(TEXT("%s.png"),Label));
    };
    auto Failed=[&](const TCHAR* Where) {
        Checkpoint(Where);
        D.FinishTestAndExit(TEXT("playcheck_failed_report.json"));
    };
    if(!D.DeparturesLoaded || ServiceSlot<0 || ServiceSlot>ot::game::expansion::LastTrial ||
       SkyId<0 || SkyId>=ot::weather::Count || MinMetres<=0 || !D.PrepLogged ||
       D.Startup.interrupted || D.Startup.completed()!=ot::startup::Preparation::Steps ||
       State.phase==ot::sim::RunPhase::Failed) {
        Failed(TEXT("prerequisite"));return;
    }
    const auto Sky=ot::weather::fromId(SkyId);
    auto& Board=D.Home;
    auto MenuKey=[&](int Slot){
        using ot::game::MenuStep;
        switch(ot::game::menuStep(D.Home,Slot)){
            case MenuStep::Up:return EKeys::Up;case MenuStep::Down:return EKeys::Down;
            case MenuStep::Left:return EKeys::Left;case MenuStep::Right:return EKeys::Right;
            default:return EKeys::Invalid;
        }
    };
    // Let the native renderer settle before advancing a new screen.
    const int Age=++D.SettleFrames;
    auto Step=[&](FKey Key) { D.ScriptKey=Key;D.SettleFrames=0;++D.CheckIndex; };
    switch(D.CheckIndex) {
    case 0:
        if(!Board.active() || Board.routes()){Failed(TEXT("boot"));return;}
        if(Age==4)Checkpoint(TEXT("01_title"),true);
        if(Age==7)Step(EKeys::Enter);
        break;
    case 1: {
        if(!Board.routes() || Age>130){Failed(TEXT("board"));return;}
        const FKey Next=MenuKey(ServiceSlot);
        if(Next!=EKeys::Invalid)D.ScriptKey=Next;
        else Step(EKeys::Invalid);
        break;
    }
    case 2:
        if(Board.current().slot!=ServiceSlot || Age>40){Failed(TEXT("weather-list"));return;}
        if(Age==3)Checkpoint(TEXT("02_list"),true);
        if(Age>=6){
            if(Board.forecast!=Sky)D.ScriptKey=EKeys::W;
            else Step(EKeys::Invalid);
        }
        break;
    case 3:
        if(!Board.routes() || Board.current().slot!=ServiceSlot || Board.forecast!=Sky){Failed(TEXT("selection"));return;}
        if (FParse::Param(FCommandLine::Get(),TEXT("OTMenuGC"))) {
            if (Age==1) {
                if (!GEngine || !D.World.BeginMenuGCProbe(D.MenuGCProbe)) {Failed(TEXT("materials-before-gc"));return;}
                GEngine->ForceGarbageCollection(true);
            }
            if (Age==7) {
                if (D.MenuGCProbe.Num()<2 || D.MenuGCProbe[0].IsValid()) {Failed(TEXT("gc-not-observed"));return;}
                for (int32 I=1; I<D.MenuGCProbe.Num(); ++I) {
                    if (!D.MenuGCProbe[I].IsValid()) {Failed(TEXT("material-collected"));return;}
                }
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"menuGC\",\"controlCollected\":1,\"materialsRetained\":%d}"),
                    D.MenuGCProbe.Num()-1));
                D.MenuGCProbe.Reset();
            }
        }
        if(Age==5)Checkpoint(TEXT("03_selection"),true);
        if(Age==8)Step(EKeys::Invalid);
        break;
    case 4:
        if(Board.pane!=ot::game::DepartureBoard::Pane::Trains){Failed(TEXT("start"));return;}
        Step(EKeys::Enter);
        break;
    case 5:
        if(Board.active() || D.Index!=ServiceSlot || D.Weather!=Sky){Failed(TEXT("cab"));return;}
        Checkpoint(TEXT("04_cab"));
        Step(D.Run->automatic()?EKeys::Invalid:EKeys::D);
        break;
    case 6: {
        if(!D.Run->automatic() || D.PauseOpen){Failed(TEXT("motion"));return;}
        const auto Which=(ot::weather::row(Sky)+D.PassIndex)%ot::weather::Count;
        if(ot::weather::row(D.Weather)!=Which){Failed(TEXT("weather-cycle"));return;}
        if(Age==12)Checkpoint(UTF8_TO_TCHAR(ot::weather::Choices[Which].key),
                              D.PassIndex<ot::weather::Count);
        const bool Ready=Age>=19 && (D.PassIndex!=0 || State.tick>=11*60);
        if(Ready && D.PassIndex<ot::weather::Count) {
            ++D.PassIndex;D.SettleFrames=0;D.ScriptKey=EKeys::Y;
        } else if(Ready && State.pathM>=FMath::Max(10.,double(MinMetres)-35.)) {
            D.EventLogJson.Add(FString::Printf(
                TEXT("{\"event\":\"navigator\",\"visible\":%d,\"configured\":%d,\"drawn\":%d,\"raster\":%d}"),
                int(D.ShowNavigation),D.MapStyle,D.CabMap.PreviousStyle,int(D.CabMap.Image!=nullptr)));
            Checkpoint(TEXT("05_running"),true);
            if(FParse::Param(FCommandLine::Get(),TEXT("OTManualFrame"))){
                D.CheckIndex=14;D.SettleFrames=0;D.ScriptKey=EKeys::D;break;
            }
            // The screenshot is taken after the key handler. Leave this
            // frame in the cab, then pause only after the frame is drawn.
            Step(EKeys::Invalid);
        }
        break;
    }
    case 7:
        if(D.PauseOpen || !D.Run->automatic()){Failed(TEXT("approach-pause"));return;}
        if(Age==3){
            D.MaxPathRecorded=State.pathM;
            Checkpoint(TEXT("pause_request"));
            Step(EKeys::Enter);
        }
        break;
    case 8:
        if(!D.PauseOpen || State.pathM!=D.MaxPathRecorded){Failed(TEXT("pause"));return;}
        if(Age==4)Checkpoint(TEXT("06_paused"),true);
        if(Age==7)Step(EKeys::F1);
        break;
    case 9:
        if(D.TimetablePage<0 || !D.PauseOpen || State.pathM!=D.MaxPathRecorded){Failed(TEXT("timetable"));return;}
        if(Age==4)Checkpoint(TEXT("07_timetable"),true);
        if(Age==7)Step(EKeys::F1);
        break;
    case 10:
        if(D.TimetablePage>=0 || !D.PauseOpen){Failed(TEXT("dismiss"));return;}
        Step(EKeys::Enter);
        break;
    case 11:
        if(D.PauseOpen){Failed(TEXT("resume"));return;}
        if(State.pathM>=MinMetres && State.pathM>D.MaxPathRecorded+1.) {
            Checkpoint(TEXT("08_resumed"));Step(EKeys::Enter);
        }
        break;
    case 12:
        if(!D.PauseOpen){Failed(TEXT("quit-open"));return;}
        Step(EKeys::Up);
        break;
    case 13:
        if(!D.PauseOpen || D.PauseRow!=8 || D.World.Fleet.Missing || D.World.Audio.Missing ||
           D.World.Audio.VoiceMissing || D.Weather!=Sky || GUsingNullRHI || !FApp::CanEverRender()){
            Failed(TEXT("exit-selection"));return;
        }
        if(Age==4)Checkpoint(TEXT("09_exit"),true);
        if(Age==8) {
            // Write measurements here. The normal Enter handler, not the
            // reporting helper, must request exit on this frame.
            D.FinishTestAndExit(TEXT("playcheck_report.json"),false);
            D.ScriptKey=EKeys::Enter;
        }
        break;
    case 14: {
        // Move the actual controller, with the HUD drawn by the normal game.
        // The initial part of the run uses assistance. Disable it before the
        // wheel check, without editing a snapshot, the camera or the HUD.
        if(D.Run->automatic() || D.PauseOpen || D.Gallery>=0 || D.ShowHelp ||
           State.speedMps<1. || D.Run->replaying() || D.View!=0){Failed(TEXT("manual-approach"));return;}
        if(Age==1)D.WheelMode=1;
        if(Age==1 || Age==3)D.ScriptKey=EKeys::MouseScrollUp;
        if(Age>=11 && Age<=14)D.ScriptKey=EKeys::MouseScrollDown;
        if(Age==9 || Age==19){
            if(D.Handle.notch!=(Age==9?2:-2) || !D.ShowNavigation || !D.CabMap.Image || D.HideHud){
                Failed(TEXT("manual-notch"));return;
            }
            D.EventLogJson.Add(FString::Printf(
                TEXT("{\"event\":\"manual_cab\",\"metres\":%.3f,\"kmh\":%.2f,\"notch\":%d,\"auto\":%d,\"wheel\":%d,\"map\":%d,\"paused\":%d}"),
                State.pathM,3.6*State.speedMps,D.Handle.notch,int(D.Run->automatic()),D.WheelMode,D.MapStyle,int(D.PauseOpen)));
            Checkpoint(Age==9?TEXT("power"):TEXT("brake"),true);
        }
        if(Age==22){
            D.WheelMode=0;D.ScriptKey=EKeys::D;
            D.CheckIndex=7;D.SettleFrames=0;
        }
        break;
    }
    default:Failed(TEXT("unexpected"));return;
    }
}
