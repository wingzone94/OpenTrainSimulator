// Fixed-step camera run: the same title, input edges, scoring, display and
// physical meshes as the interactive game. No teleport or forged contacts.
if(D.TestMode==TEXT("unolink")){
    using Exercise=ot::game::UnoCoupling;
    using namespace ot::game::linktest;
    const auto& Link=D.Link;
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("OTLinkFilm"));
    const bool Photos=!Film && !FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos"));
    const bool ViaCab=FParse::Param(FCommandLine::Get(),TEXT("OTLinkCab"));
    const bool Reverse=FParse::Param(FCommandLine::Get(),TEXT("OTSideFirst"));
    const bool SunriseTest=FParse::Param(FCommandLine::Get(),TEXT("OTOkayama"));
    int Pair=2;
    FParse::Value(FCommandLine::Get(),TEXT("OTLinkPair="),Pair);
    D.ScriptKey=EKeys::Invalid;
    auto FailLink=[&](){D.FinishTestAndExit(TEXT("unolink_failed_report.json"));};
    if(Pair<0 || Pair>=Exercise::combinations || !D.Home.active() || D.Home.routes() ||
        !D.DeparturesLoaded || D.TestTicks>(FParse::Param(FCommandLine::Get(),TEXT("OTShowAll"))?2600:510) || D.World.Fleet.Missing || D.World.Waiting.Missing){FailLink();return;}
    const int Frame=D.TestTicks;
    auto NoteLink=[&](const TCHAR* Title){
        D.EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"link\",\"shot\":\"%s\",\"frame\":%d,\"pair\":%d,\"passage\":%.4f,\"phase\":%d,\"step\":%d,\"tick\":%d,\"gap\":%.6f,\"kmh\":%.5f,\"view\":%d,\"score\":%d,\"cars\":%d,\"stock\":%d,\"waiting\":%d}"),
            Title,Frame,Link.pair(),double(Link.passage()),int(Link.page),Link.lever.notch,Link.motion.ticks,Link.motion.metres(),
            Link.motion.kmh(),int(Link.view),Link.motion.score(),Link.joinedCars(),Link.movingModel(),Link.waitingModel()));
        if(Photos && *Title)RequestShot(*FString::Printf(TEXT("%s.png"),Title));
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("OTShowAll"))){
        // Every train of the hall from the corner and head on, in one run.
        constexpr int Start=12,Turn=20,Span=30;
        if(Frame==8)D.ScriptKey=EKeys::Down;
        if(Frame==9)D.ScriptKey=EKeys::Enter;
        if(Frame>=Start){
            const int Drivers=int(D.Show.driven.size()),Total=Drivers+int(D.Show.met.size());
            const int Item=(Frame-Start)/Span,Beat=(Frame-Start)%Span;
            if(!D.Home.showroom() || Drivers<30){FailLink();return;}
            if(Item>=Total){D.FinishTestAndExit(TEXT("unolink_report.json"));return;}
            if(Beat==0){D.Show.tab(Item>=Drivers);D.Show.choose(Item<Drivers?Item:Item-Drivers);D.Show.aim(0);}
            if(Beat==Turn)D.Show.aim(1);
            if(Beat==Turn-1 || Beat==Span-1){
                if(D.World.Fleet.Missing){FailLink();return;}
                RequestShot(*FString::Printf(TEXT("all_%02d_%d.png"),Item,int(Beat==Span-1)));
            }
        }
    }else if(FParse::Param(FCommandLine::Get(),TEXT("OTShowWalk"))){
        // Along one train of the hall, car by car, by key edges only. The row
        // is OTShowRow of the driven trains, or of those met with OTShowMet.
        static int Row=0,Count=0;
        const bool Met=FParse::Param(FCommandLine::Get(),TEXT("OTShowMet"));
        auto Shot=[&](const TCHAR* Title,int Car){
            const bool Good=D.Show.car==Car && !D.World.Fleet.Missing;
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"walk\",\"shot\":\"%s\",\"row\":%d,\"car\":%d,\"wanted\":%d,\"cars\":%d,\"missing\":%d}"),
                Title,D.Show.row(),D.Show.car,Car,Count,D.World.Fleet.Missing));
            RequestShot(*FString::Printf(TEXT("%s.png"),Title));
            return Good;
        };
        if(Frame==8)D.ScriptKey=EKeys::Down;
        if(Frame==9)D.ScriptKey=EKeys::Enter;
        if(Frame==12){
            FParse::Value(FCommandLine::Get(),TEXT("OTShowRow="),Row);
            if(!D.Home.showroom()){FailLink();return;}
            D.Show.tab(Met);D.Show.choose(Row);Count=D.Show.cars(D.Home);
            if(D.Show.row()!=Row || Count<2){FailLink();return;}
        }
        if(Frame==40 && !Shot(TEXT("walk_1_first"),0)){FailLink();return;}
        if(Frame==42)D.ScriptKey=EKeys::Z; // already at the end: stays
        if(Frame==44)D.ScriptKey=EKeys::X;
        if(Frame==60 && !Shot(TEXT("walk_2_second"),1)){FailLink();return;}
        if(Frame==62){D.Show.aim(2);D.ScriptKey=EKeys::X;}
        if(Frame==80 && !Shot(TEXT("walk_3_side"),FMath::Min(2,Count-1))){FailLink();return;}
        if(Frame==82){D.Show.aim(0);D.ScriptKey=EKeys::End;}
        if(Frame==110 && !Shot(TEXT("walk_4_last"),Count-1)){FailLink();return;}
        if(Frame==112)D.ScriptKey=EKeys::X; // the last car: stays
        if(Frame==116 && D.Show.car!=Count-1){FailLink();return;}
        if(Frame==118)D.ScriptKey=EKeys::Home;
        if(Frame==140 && !Shot(TEXT("walk_5_home"),0)){FailLink();return;}
        if(Frame==146){D.FinishTestAndExit(TEXT("unolink_report.json"));return;}
    }else if(FParse::Param(FCommandLine::Get(),TEXT("OTShowScreen"))){
        // The vehicle hall from the title and back, by key edges only.
        const int Half=int(D.Show.driven.size())/2;
        auto Shot=[&](const TCHAR* Title){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"hall\",\"shot\":\"%s\",\"passing\":%d,\"row\":%d,\"driven\":%d,\"met\":%d,\"missing\":%d}"),
                Title,int(D.Show.passing),D.Show.row(),int(D.Show.driven.size()),int(D.Show.met.size()),D.World.Fleet.Missing));
            RequestShot(*FString::Printf(TEXT("%s.png"),Title));
        };
        if(Frame==6)Shot(TEXT("hall_01_title"));
        if(Frame==8)D.ScriptKey=EKeys::Down;
        if(Frame==9)D.ScriptKey=EKeys::Enter;
        if(Frame==12 && (!D.Home.showroom() || D.Show.driven.size()<30 || D.Show.met.size()<10)){FailLink();return;}
        if(Frame==30)Shot(TEXT("hall_02_first"));
        if(Frame==32)D.ScriptKey=EKeys::C;
        if(Frame==50)Shot(TEXT("hall_03_coach"));
        if(Frame>=52 && Frame<150 && D.Show.row()<Half && Frame%2==0)D.ScriptKey=EKeys::Down;
        if(Frame==190)Shot(TEXT("hall_04_middle"));
        if(Frame==192)D.ScriptKey=EKeys::Right;
        if(Frame==205)Shot(TEXT("hall_05_front"));
        if(Frame==207)D.ScriptKey=EKeys::Right;
        if(Frame==220)Shot(TEXT("hall_06_side"));
        if(Frame==222)D.ScriptKey=EKeys::Up;
        if(Frame==240)Shot(TEXT("hall_07_side2"));
        if(Frame==242)D.ScriptKey=EKeys::E;
        if(Frame==244)D.ScriptKey=EKeys::Left;
        if(Frame==245)D.ScriptKey=EKeys::Left;
        if(Frame==330)Shot(TEXT("hall_08_passing"));
        if(Frame==334){if(!D.Show.passing){FailLink();return;}D.ScriptKey=EKeys::Escape;}
        if(Frame==337 && (D.Home.showroom() || D.World.Traffic.Inspect>=0 ||
           D.Home.entry(D.Home.choice)!=ot::game::DepartureBoard::Entry::Showroom)){FailLink();return;}
        if(Frame==345)Shot(TEXT("hall_09_back"));
        if(Frame==350){D.FinishTestAndExit(TEXT("unolink_report.json"));return;}
    }else if(FParse::Param(FCommandLine::Get(),TEXT("OTListenScreen"))){
        if(Frame==4 || Frame==5)D.ScriptKey=EKeys::Down;
        if(Frame==6)D.ScriptKey=EKeys::Enter;
        if(Frame==12){
            if(D.SoundRow!=0){FailLink();return;}
            D.ScriptKey=EKeys::PageDown;
        }
        if(Frame==13)D.ScriptKey=EKeys::PageDown;
        if(Frame==14 || Frame==15)D.ScriptKey=EKeys::Down;
        if(Frame==19){
            if(D.SoundRow!=20){FailLink();return;}
            D.ScriptKey=EKeys::SpaceBar;
        }
        if(Frame==20){
            // Silent screenshot probes have no sound device. The offline mixer
            // checks the actual audio per vehicle in a separate run.
            if(D.SoundRow!=20 || (!FParse::Param(FCommandLine::Get(),TEXT("nosound")) &&
               !D.World.Audio.HornRequested())){FailLink();return;}
            NoteLink(TEXT("sound_listen"));
        }
        if(Frame==21)D.ScriptKey=EKeys::Q;
        if(Frame==25){
            if(D.SoundArea!=7 || !ot::audio::soundIn(D.SoundRow,7)){FailLink();return;}
            NoteLink(TEXT("sound_area"));
        }
        if(Frame==27)D.ScriptKey=EKeys::Escape;
        if(Frame==30){
            if(D.SoundRow>=0 || D.World.Audio.HornRequested()){FailLink();return;}
            D.FinishTestAndExit(TEXT("unolink_report.json"));return;
        }
    }else{
    if(Frame==6)NoteLink(TEXT("01_title"));
    if(Frame==7)D.ScriptKey=EKeys::Down;
    if(Frame==8)D.ScriptKey=EKeys::Right;
    if(Frame==9)D.ScriptKey=EKeys::Enter;
    if(Frame==10 && !Link.selecting()){FailLink();return;}
    if(SunriseTest){
        if(Frame==22)NoteLink(TEXT("02_selection"));
        if(Frame==readyFrame)D.ScriptKey=EKeys::J;
        if(Frame==36){
            if(!Link.atOkayama() || Link.page!=Exercise::Page::Ready || !D.Yard ||
               Link.view!=Exercise::View::Side || Link.movingModel()!=Exercise::sunrise ||
               Link.waitingModel()!=Exercise::sunrise){FailLink();return;}
            NoteLink(TEXT("03_ready"));
        }
    }else{
    if(Frame>=11 && Frame<=12 && Link.moving!=Pair/3)D.ScriptKey=EKeys::Right;
    if(Frame==13)D.ScriptKey=EKeys::Down;
    if(Frame>=14 && Frame<=15 && Link.standing!=Pair%3)D.ScriptKey=EKeys::Right;
    if(Frame==16 && Reverse)D.ScriptKey=EKeys::V;
    if(Frame==22)NoteLink(TEXT("02_selection"));
    if(Frame==readyFrame)D.ScriptKey=EKeys::Enter;
    if(Frame==36){
        if(Link.pair()!=Pair || Link.page!=Exercise::Page::Ready){FailLink();return;}
        NoteLink(TEXT("03_ready"));
    }
    }
    const int Every=Film?2:6;
    const int T=(Frame-powerFrame)*Every;
    if(T>=0 && T<steps){
        if(Link.motion.ticks!=T){FailLink();return;}
        const int Input=command(T);
        if(Input)D.ScriptKey=Input>0?EKeys::Up:EKeys::Down;
        switch(T){
        case 42:if(ViaCab)D.ScriptKey=EKeys::C;break;
        case 60:if(ViaCab){
            if(!Link.cab){FailLink();return;}
            NoteLink(TEXT("04_cab"));
        }break;
        case 156:if(ViaCab)D.ScriptKey=EKeys::C;break;
        case 90:NoteLink(TEXT("04_power"));break;
        case 210:NoteLink(TEXT("05_front"));break;
        case 240:if(!Reverse || !ViaCab)D.ScriptKey=EKeys::V;break;
        case 354:if(Reverse && ViaCab)D.ScriptKey=EKeys::V;break;
        case 282:NoteLink(TEXT("06_change"));break;
        case 450:NoteLink(TEXT("07_close"));break;
        case 540:NoteLink(TEXT("08_brake"));break;
        case 570:NoteLink(TEXT("09_cm"));break;
        }
    }
    const int End=powerFrame+steps/Every;
    if(Frame==End+5){
        if(!Link.ended() || !Link.joinedCars() || Link.motion.score()<90 ||
           !D.Yard || D.Run->state().currentSnapshot().tick!=0){FailLink();return;}
        if(SunriseTest && (!Link.atOkayama() || Link.joinedCars()!=14 ||
           Link.motion.score()!=96 || !Link.hasPassage())){FailLink();return;}
        NoteLink(TEXT("10_joined"));
    }
    if(Frame==End+(Film?42:14) && Link.hasPassage()){
        if(Link.passage()!=1.f){FailLink();return;}
        NoteLink(TEXT("10_passage"));
    }
    const int Wrap=End+(Film?50:(SunriseTest || (Pair/3<2 && Pair%3<2))?17:10);
    if(Film && Frame>=firstFrame && Frame<Wrap){
        NoteLink(TEXT(""));
        RequestShot(*FString::Printf(TEXT("frame_%04d.png"),Frame-firstFrame));
    }
    if(Frame==Wrap)D.ScriptKey=EKeys::V;
    if(Frame==Wrap+4)NoteLink(TEXT("11_other"));
    if(Frame==Wrap+6)D.ScriptKey=EKeys::Enter;
    if(Frame==Wrap+7){
        if(Link.page!=Exercise::Page::Ready || Link.motion.gap!=Exercise::Approach::initialGap ||
           Link.cleared()!=1){FailLink();return;}
        D.ScriptKey=EKeys::Up;
    }
    if(Frame==Wrap+8)D.ScriptKey=EKeys::Enter;
    if(Frame==Wrap+10){
        if(!Link.paused() || Link.motion.ticks!=Every){FailLink();return;}
        NoteLink(TEXT("12_pause"));D.ScriptKey=EKeys::Enter;
    }
    if(Frame==Wrap+11)D.ScriptKey=EKeys::Escape;
    if(Frame==Wrap+12 && !SunriseTest)D.ScriptKey=EKeys::Escape;
    if(Frame==Wrap+16){
        if(Link.active() || D.Yard || D.Run->state().currentSnapshot().tick!=0){FailLink();return;}
        NoteLink(TEXT("13_back"));
    }
    if(Frame==Wrap+19){D.FinishTestAndExit(TEXT("unolink_report.json"));return;}
    }
}
if(D.TestMode==TEXT("wheel")){
    D.ScriptKey=EKeys::Invalid;
    auto CheckWheel=[&](bool Pass){
        if(!Pass){
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"wheel_fail\",\"step\":%d,\"notch\":%d,\"pause\":%d,\"pending\":%d}"),
                int(D.TestTicks),int(D.Handle.notch),int(D.PauseOpen),int(D.Departure.pending())));
            D.FinishTestAndExit(TEXT("wheel_failed_report.json"));
        }
        return Pass;
    };
    // A fresh process, using only the previous probe's isolated preferences.
    if(FParse::Param(FCommandLine::Get(),TEXT("OTWheelRestart"))){
        switch(D.TestTicks){
        case 1:
            if(!CheckWheel(D.LoadGraphicsSettings() && D.WheelMode==1 && D.DraftWheel==1))return;
            break;
        case 3:D.ScriptKey=EKeys::O;break;
        case 4:D.SettingsRow=ot::settings::Wheel;break;
        case 5:D.ScriptKey=EKeys::Right;break;
        case 7:
            if(!CheckWheel(D.SettingsOpen && D.DraftWheel==2 && D.WheelMode==1))return;
            D.ScriptKey=EKeys::Escape;break;
        case 9:
            if(!CheckWheel(D.Home.active() && D.WheelMode==1 && D.Switch(ot::game::expansion::UnoSlot)))return;
            D.Home.leave();D.World.TitleCamera=false;D.Departure.begin();break;
        case 12:D.ScriptKey=EKeys::MouseScrollUp;break;
        case 14:
            if(!CheckWheel(D.Handle.notch==1 && D.WheelMode==1))return;
            D.EventLogJson.Add(TEXT("{\"event\":\"wheel_restart\",\"saved\":1,\"cancelled\":2,\"notch\":1}"));
            D.FinishTestAndExit(TEXT("wheel_report.json"));return;
        }
    }else switch(D.TestTicks){
    case 3:D.ScriptKey=EKeys::O;break;
    case 4:D.SettingsRow=ot::settings::Wheel;break;
    case 5:D.ScriptKey=EKeys::Right;break;
    case 7:
        if(!CheckWheel(D.SettingsOpen && D.DraftWheel==1 && D.WheelMode==0))return;
        RequestShot(TEXT("wheel.png"));break;
    case 8:D.ScriptKey=EKeys::Enter;break;
    case 9:
        if(!CheckWheel(!D.SettingsOpen && D.WheelMode==1 && D.LoadGraphicsSettings() && D.WheelMode==1))return;
        D.ScriptKey=EKeys::O;break;
    case 10:D.SettingsRow=ot::settings::Wheel;break;
    case 11:D.ScriptKey=EKeys::Right;break;
    case 12:D.ScriptKey=EKeys::Escape;break;
    case 13:
        if(!CheckWheel(D.WheelMode==1 && D.Home.active()))return;
        D.ScriptKey=EKeys::MouseScrollUp;break;
    case 14:
        if(!CheckWheel(!D.Handle.notch && D.Switch(ot::game::expansion::UnoSlot)))return;
        // Mirror SelectDeparture. Switching the preview to the full consist
        // submits two loading frames before the first driving command.
        D.Home.leave();D.World.TitleCamera=false;D.Departure.begin();break;
    case 17:case 18:case 22:case 26:case 30:case 34:D.ScriptKey=EKeys::MouseScrollUp;break;
    case 19:
        if(!CheckWheel(D.Handle.notch==2))return;
        D.ScriptKey=EKeys::MouseScrollDown;break;
    case 20:if(!CheckWheel(D.Handle.notch==1))return;D.ScriptKey=EKeys::Enter;break;
    case 23:if(!CheckWheel(D.PauseOpen && !D.Handle.notch))return;D.ScriptKey=EKeys::Enter;break;
    case 24:D.ScriptKey=EKeys::G;break;
    case 27:if(!CheckWheel(D.Gallery<0 && D.Handle.notch==1))return;break; // G no longer leaves the cab
    case 28:D.ScriptKey=EKeys::D;break;
    case 31:if(!CheckWheel(D.Run->automatic() && !D.Handle.notch))return;D.ScriptKey=EKeys::D;break;
    case 32:D.WheelMode=2;break;
    case 35:if(!CheckWheel(D.Handle.notch==-1))return;RequestShot(TEXT("wheel_brake.png"));break;
    case 38:D.FinishTestAndExit(TEXT("wheel_report.json"));return;
    }
}
