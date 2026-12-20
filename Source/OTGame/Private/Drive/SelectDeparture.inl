    if (D.Home.active() && !D.SettingsOpen) {
        auto& Menu=D.Home;
        const bool WasRoutes=Menu.routes();
        float MouseX=0,MouseY=0;
        const bool Point=PC->GetMousePosition(MouseX,MouseY);
        const FIntPoint Pixels=Client->Viewport->GetSizeXY();
        const float UIScale=FMath::Max(.4f,FMath::Min(Pixels.X/1280.f,Pixels.Y/720.f));
        const float MX=MouseX/UIScale-FMath::Max(48.f,.049f*Pixels.X/UIScale);
        const float MY=MouseY/UIScale-(Pixels.Y/UIScale-720.f)*.5f;
        const bool Click=Point && Press(EKeys::LeftMouseButton);
        bool Activate=Confirm;
        bool Start=false;
        if(WasRoutes && Menu.open>=0) {
            const int N=Menu.options(Menu.open);
            const int Delta=(Down() || Press(EKeys::MouseScrollDown)?1:0)-(Up() || Press(EKeys::MouseScrollUp)?1:0);
            Menu.option=(Menu.option+Delta+N)%N;
            if(Cancel)Menu.open=-1;
            else if(Confirm)Menu.selectOption(Menu.option);
            else if(Click) {
                const int Row=FMath::FloorToInt((MY-217.f-Menu.open*88.f)/39.f);
                if(MX>=0 && MX<456 && Row>=0 && Row<6 && Menu.firstOption()+Row<N)
                    Menu.selectOption(Menu.firstOption()+Row);
                else Menu.open=-1;
            }
        } else if(Cancel) {
            if(WasRoutes)Menu.home(Menu.resume);
            else Menu.choice=Menu.count()-1;
        } else {
            if(WasRoutes) {
                const int Count=Menu.fields();
                Menu.field=(Menu.field+Count+(Down()?1:0)-(Up()?1:0))%Count;
                if(Click && MX>=0 && MX<456) {
                    for(int i=0;i<Count-1;++i)if(MY>=158+i*88 && MY<213+i*88) {
                        Menu.field=i;Activate=true;
                    }
                    if(MY>=527 && MY<584){Menu.field=Count-1;Activate=true;}
                    if(MY>=602 && MY<652)Menu.home(Menu.resume);
                }
                if(Activate) {
                    if(Menu.field==Count-1)Start=true;
                    else {Menu.open=Menu.field; Menu.option=Menu.value(Menu.field);}
                }
            } else {
                if(Up())Menu.move(-1);
                if(Down())Menu.move(1);
                if(Click && MX>=0 && MX<314) {
                    const float Offset=MY-(Menu.resume?341.f:365.f);
                    const int Row=FMath::FloorToInt(Offset/61.f);
                    if(Row>=0 && Row<Menu.count() && Offset-Row*61<52) {
                        Menu.choice=Row;Activate=true;
                    }
                }
            }
            const int Action=Menu.choice-(Menu.resume?1:0);
            if(Start) {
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
            } else if (SystemKey || (!WasRoutes && Activate && Action==1)) {
                D.SettingsOpen=true;D.DraftGraphics=D.Graphics;D.DraftMapStyle=D.MapStyle;
                D.SettingsRow=0;D.HudPref.open();D.Status.Empty();
            } else if (!WasRoutes && Activate && Action==0) {
                if (D.DeparturesLoaded) { Menu.routesPage();D.Status.Empty(); }
            } else if (!WasRoutes && Activate && Action==-1 && D.Run) {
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
            } else if (!WasRoutes && Activate && Action==2) {
                FPlatformMisc::RequestExit(false);
                return;
            }
        }
        D.DisplayTrain(Camera);
        return;
    }
