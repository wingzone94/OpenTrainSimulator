    if (D.Home.active() && !D.SettingsOpen) {
        auto& Menu=D.Home;
        const bool WasRoutes=Menu.routes();
        const bool Tokyo=Press(EKeys::Zero);
        const int Rapid=Press(EKeys::One)?0:Press(EKeys::Two)?1:Press(EKeys::Three)?2:-1;
        const int South=Press(EKeys::Four)?0:Press(EKeys::Five)?1:Press(EKeys::Six)?2:-1;
        const bool StartOver=Press(EKeys::Nine) || Tokyo || Rapid>=0 || South>=0;
        if (Cancel) {
            if (WasRoutes) Menu.home(Menu.resume);
            else Menu.choice=Menu.count()-1;
        } else {
            if (Up())Menu.move(-1);
            if (Down())Menu.move(1);
            const int Action=Menu.choice-(Menu.resume?1:0);
            if (StartOver || (WasRoutes && Confirm)) {
                if (StartOver) Menu.selection=Menu.rowFor(Tokyo?ot::game::TokyoSlot:Rapid>=0?ot::game::ChibaSlot+Rapid:South>=0?ot::game::DownSlot+South:8);
                const auto& Selected=Menu.current();
                if (D.DeparturesLoaded && D.Switch(Selected.slot)) {
                    Menu.leave();
                    D.World.TitleCamera=false;
                    D.View=0;D.World.Cab.mode=ot::game::CabMode::Normal;
                    D.World.Cab.resetLook();
                    D.LastThrottle=D.LastBrake=0.f;
                    D.TransferTime={};
                    D.Angle=-.75f;D.Radius=1730.f;
                    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius);
                    D.LastTime=FPlatformTime::Seconds();
                    PC->FlushPressedKeys();
                    return;
                }
                D.Status=TEXT("運転データを読み込めません");
            } else if (SystemKey || (!WasRoutes && Confirm && Action==1)) {
                D.SettingsOpen=true;D.DraftGraphics=D.Graphics;
                D.SettingsRow=0;D.HudPref.open();D.Status.Empty();
            } else if (!WasRoutes && Confirm && Action==0) {
                if (D.DeparturesLoaded) { Menu.routesPage();D.Status.Empty(); }
            } else if (!WasRoutes && Confirm && Action==-1 && D.Run) {
                if (D.Run->state().currentSnapshot().phase==ot::sim::RunPhase::Paused) {
                    ot::sim::Command Command;Command.pauseToggle=true;
                    D.Run->advance(0,Command);
                }
                D.World.TitleCamera=false;
                Menu.leave();
                D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius);
                D.LastTime=FPlatformTime::Seconds();
                PC->FlushPressedKeys();
                return;
            } else if (!WasRoutes && Confirm && Action==2) {
                FPlatformMisc::RequestExit(false);
                return;
            }
        }
        D.DisplayTrain(Camera);
        return;
    }
