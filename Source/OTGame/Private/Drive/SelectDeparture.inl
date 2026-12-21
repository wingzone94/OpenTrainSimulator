    // The title shortcut opens a practice copy. A station stop permits
    // exactly the same activity without changing the live RunSession.
    if(!D.Home.active() && !D.Link.active() && Press(EKeys::J) && D.StationTask()>=0){
        if(D.OpenTask(D.Index,Camera))PC->FlushPressedKeys();
        return;
    }
    if ((D.Home.active() || D.Link.active()) && !D.SettingsOpen) {
        auto& Menu=D.Home;
        const bool WasRoutes=Menu.routes();
        // A trackpad can be active even when the platform reports that no
        // mouse is attached. Map the Slate position into drawable pixels;
        // never include the window title bar or apply Retina scale twice.
        const FIntPoint Pixels=Client->Viewport->GetSizeXY();
        float MouseX=0,MouseY=0;
        bool Point=false;
        const bool Live=!Scripted && FSlateApplication::IsInitialized();
        const bool HeldNow=Live && (PC->IsInputKeyDown(EKeys::LeftMouseButton) ||
            FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton));
        const bool Pressed=Live && (Press(EKeys::LeftMouseButton) || (HeldNow && !D.MenuButtonDown));
        D.MenuButtonDown=HeldNow;
        if (Pressed) {
            Point=PC->GetMousePosition(MouseX,MouseY);
            if (const auto Widget=Client->GetGameViewportWidget()) {
                const auto& Geometry=Widget->GetCachedGeometry();
                const auto Size=Geometry.GetLocalSize();
                if (Size.X>0 && Size.Y>0) {
                    const auto Local=Geometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
                    MouseX=Local.X*Pixels.X/Size.X;
                    MouseY=Local.Y*Pixels.Y/Size.Y;
                    Point=MouseX>=0 && MouseY>=0 && MouseX<Pixels.X && MouseY<Pixels.Y;
                }
            }
        }
        const float UIScale=FMath::Max(.4f,FMath::Min(Pixels.X/1280.f,Pixels.Y/720.f));
        const float MX=MouseX/UIScale-FMath::Max(48.f,.049f*Pixels.X/UIScale);
        const float MY=MouseY/UIScale-(Pixels.Y/UIScale-720.f)*.5f;
        const bool Click=Point && Pressed;
        if (Click && D.GuardPlay) ++D.MenuClicks;
#include "UnoLinkInput.inl"
#include "StockPreviewInput.inl"
        const float RightEdge=Pixels.X/UIScale-FMath::Max(48.f,.049f*Pixels.X/UIScale);
        const float ExtraX=MouseX/UIScale;
        const bool TaskClick=Click && ExtraX>=RightEdge-316 && ExtraX<RightEdge && MY>=578 && MY<639;
        if(WasRoutes && Menu.open<0 && (Press(EKeys::J) || TaskClick) &&
           ot::game::UnoCoupling::task(Menu.current().serviceId)>=0){
            if(D.OpenTask(Menu.current().slot,Camera))PC->FlushPressedKeys();
            return;
        }
        bool Activate=Confirm;
        bool Start=false;
        if(WasRoutes && Menu.open>=0) {
            const int N=Menu.options(Menu.open);
            const int Delta=(Down() || Press(EKeys::MouseScrollDown)?1:0)-(Up() || Press(EKeys::MouseScrollUp)?1:0);
            Menu.option=(Menu.option+Delta+N)%N;
            auto Back=[&](){
                if(Menu.byRoute && Menu.open==0)Menu.home(Menu.resume);
                else if(Menu.byRoute && Menu.open==1){Menu.field=Menu.open=0;Menu.option=Menu.value(0);}
                else Menu.open=-1;
            };
            if(Cancel)Back();
            else if(Confirm)Menu.selectOption(Menu.option);
            else if(Click) {
                const int Hit=Menu.hitOption(MX,MY);
                if(Hit>=0)Menu.selectOption(Hit);
                else Back();
            }
        } else if(Cancel) {
            if(WasRoutes && Menu.byRoute){Menu.field=Menu.open=1;Menu.option=Menu.value(1);}
            else if(WasRoutes)Menu.home(Menu.resume);
            else Menu.choice=Menu.count()-1;
        } else {
            if(WasRoutes) {
                const int Count=Menu.fields();
                Menu.field=(Menu.field+Count+(Down()?1:0)-(Up()?1:0))%Count;
                if(Click && MX>=0 && MX<456) {
                    const int Hit=Menu.hitField(MX,MY);
                    if(Hit>=0){Menu.field=Hit;Activate=true;}
                    if(MY>=Menu.backTop && MY<Menu.backTop+Menu.backHeight)Menu.home(Menu.resume);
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
                if (D.BeginSelectedTrip()) {
                    D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
                    Menu.leave();
                    D.World.TitleCamera=false;
                    D.View=0;D.World.Cab.mode=ot::game::CabMode::Normal;
                    D.World.Cab.resetLook();
                    D.LastThrottle=D.LastBrake=0.f;
                    D.TransferTime={};
                    D.Departure.begin();
                    D.Angle=-.75f;D.Radius=1730.f;
                    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius);
                    D.LastTime=FPlatformTime::Seconds();
                    PC->FlushPressedKeys();
                    return;
                }
                D.Status=TEXT("運転データを読み込めません");
            } else if (!WasRoutes && Activate && Action==1 && !SystemKey) {
                if (D.Yard || D.Switch(ot::game::expansion::UnoSlot,false,nullptr,false,false,false,true)) {
                    ++D.Generation;
                    D.World.ApplyEnvironment(EOTTimeOfDay::Day,EOTWeather::Clear);
                    D.Link.select();D.ShowLink(Camera);
                    PC->FlushPressedKeys();D.LastTime=FPlatformTime::Seconds();
                    return;
                }
            } else if (SystemKey || (!WasRoutes && Activate && Action==2)) {
                D.SettingsOpen=true;D.DraftGraphics=D.Graphics;D.OpenPreferences();
                D.SettingsRow=0;D.HudPref.open();D.Status.Empty();
            } else if (!WasRoutes && Activate && Action==0) {
                if (D.DeparturesLoaded) { Menu.pickRoute(D.Weather);D.Status.Empty(); }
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
            } else if (!WasRoutes && Activate && Action==3) {
                FPlatformMisc::RequestExit(false);
                return;
            }
        }
        D.DisplayTrain(Camera);
        return;
    }
