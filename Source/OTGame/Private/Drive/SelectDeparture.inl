    // The title shortcut opens a practice copy. A station stop permits
    // exactly the same activity without changing the live RunSession.
    if(!D.Home.active() && !D.Link.active() && Press(EKeys::J) && D.StationTask()>=0){
        if(D.OpenTask(D.Index,Camera))PC->FlushPressedKeys();
        return;
    }
    // At Yokokawa the bank engines are part of the trip. Open once per stop,
    // shortly after the arrival, also of an automatic run; J repeats it while
    // standing there and Esc goes back to the stopped train.
    if(((!Scripted && D.TestMode.IsEmpty()) || FParse::Param(FCommandLine::Get(),TEXT("OTTaskAuto"))) && D.Run && !D.Home.active() && !D.Link.active()){
        const bool TaskDue=!D.Run->replaying() &&
            D.Run->state().currentSnapshot().phase==ot::sim::RunPhase::Stopped &&
            ot::game::UnoCoupling::isYokokawa(D.StationTask());
        if(D.Run->state().currentSnapshot().speedMps>5.){D.YokokawaDone=false;D.YokokawaSince=0.;}
        else if(!TaskDue)D.YokokawaSince=0.;
        else if(!D.YokokawaDone){
            const double StoodAt=FPlatformTime::Seconds();
            if(D.YokokawaSince<=0.)D.YokokawaSince=StoodAt;
            else if(StoodAt-D.YokokawaSince>2.){
                D.YokokawaDone=true;
                if(D.OpenTask(D.Index,Camera)){PC->FlushPressedKeys();return;}
            }
        }
    }
    if ((D.Home.active() || D.Link.active()) && !D.SettingsOpen) {
        auto& Menu=D.Home;
        const bool WasRoutes=Menu.routes();
        auto Depart=[&](){
            D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
            Menu.leave();
            D.World.TitleCamera=false;
            if(D.TestMode.IsEmpty())D.World.Quiet=D.HornMuted;
            D.View=0;D.World.Cab.mode=ot::game::CabMode::Normal;
            D.World.Cab.resetLook();
            D.LastThrottle=D.LastBrake=0.f;
            D.TransferTime={};
            D.Departure.begin();
            D.Angle=-.75f;D.Radius=1730.f;
            D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius);
            D.LastTime=FPlatformTime::Seconds();
            PC->FlushPressedKeys();
        };
        if(Menu.active() && D.Travel.busy()){
            using Travel=ot::game::StationTravel;
            auto Result=Travel::Step::Busy;
            if(Cancel){D.Travel.cancel();D.Status.Empty();}
            else{
                const double Until=FPlatformTime::Seconds()+.03;
                do Result=D.Travel.step(600);while(Result==Travel::Step::Busy && FPlatformTime::Seconds()<Until);
            }
            if(Result==Travel::Step::Arrived){
                if(auto Arrived=D.Travel.take()){
                    D.Run=std::move(Arrived);
                    D.Rate.reset();
                    D.Timing.build(D.Guide,D.Run->state().resolvedPath(),D.Run->state().service());
                    ++D.Generation;
                    Depart();
                    return;
                }
                Result=Travel::Step::Failed;
            }
            if(Result==Travel::Step::Failed)D.Status=TEXT("この駅からは始められません");
            D.DisplayTrain(Camera);
            return;
        }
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
            if(D.WantedOutput.X>0 || !Point)Point=FOTDrive::Pointer(Client,MouseX,MouseY);
        }
        const float UIScale=FMath::Max(.4f,FMath::Min(Pixels.X/1280.f,Pixels.Y/720.f));
        const float MX=MouseX/UIScale-FMath::Max(48.f,.049f*Pixels.X/UIScale);
        const float MY=MouseY/UIScale-(Pixels.Y/UIScale-720.f)*.5f;
        const bool Click=Point && Pressed;
        if (Click && D.GuardPlay) ++D.MenuClicks;
#include "UnoLinkInput.inl"
#include "StockPreviewInput.inl"
#include "ShowroomInput.inl"
        const float RightEdge=Pixels.X/UIScale-FMath::Max(48.f,.049f*Pixels.X/UIScale);
        const float ExtraX=MouseX/UIScale;
        const bool TaskClick=Click && ExtraX>=RightEdge-ot::game::DepartureBoard::taskWidth && ExtraX<RightEdge && MY>=ot::game::DepartureBoard::taskTop && MY<ot::game::DepartureBoard::taskTop+ot::game::DepartureBoard::taskHeight;
        if(WasRoutes && (Press(EKeys::J) || TaskClick) &&
           ot::game::UnoCoupling::task(Menu.current().serviceId)>=0){
            if(D.OpenTask(Menu.current().slot,Camera))PC->FlushPressedKeys();
            return;
        }
        bool Activate=Confirm;
        bool Start=false;
        if(WasRoutes) {
            using BoardType=ot::game::DepartureBoard;
            const float CardWidth=ot::game::cardWidth(Pixels.X/UIScale,RightEdge);
            auto Aim=Point?Menu.hit(MX,MY):BoardType::Hit{};
            if(Point && Aim.zone==BoardType::Zone::None)Aim=Menu.cardHit(ExtraX-(RightEdge-CardWidth),MY,CardWidth);
            // The wheel turns the list with the cursor.
            const int Turn=int(Down() || Press(EKeys::MouseScrollDown))-int(Up() || Press(EKeys::MouseScrollUp));
            const int Area=int(Press(EKeys::E) || Press(EKeys::Gamepad_RightShoulder))-int(Press(EKeys::Q) || Press(EKeys::Gamepad_LeftShoulder));
            // On the route map the arrows go along the line and from row to row.
            const bool OnMap=Menu.pane==BoardType::Pane::Stations;
            if(OnMap)Menu.mapMove(int(Right())-int(Left()),Turn);
            else if(Turn)Menu.move(Turn);
            if(Area)Menu.chooseArea(Menu.area+Area);
            if(Press(EKeys::W) || Press(EKeys::Gamepad_FaceButton_Top))Menu.changeWeather(1);
            if(!OnMap && Right())Menu.step(1);
            if(!OnMap && Left())Menu.step(-1);
            if(Cancel || (Click && Aim.zone==BoardType::Zone::Back)) {
                if(Cancel && Menu.pane!=BoardType::Pane::Companies)Menu.step(-1);
                else Menu.home(Menu.resume);
            } else if(Click)Start=Menu.apply(Aim);
            else if(Confirm) {
                if(Menu.pane>=BoardType::Pane::Trains)Start=true;
                else Menu.step(1);
            }
        } else if(Cancel) {
            Menu.choice=0; // quitting is in the pause menu only
        } else {
#if PLATFORM_MAC
            if(Live && (Press(EKeys::U) || (Click && MX>=326 && MX<429 && MY>=40 && MY<72))){
                D.Status=OTOpenUpdater()?TEXT("更新を別のウインドウで確認します"):TEXT("更新ツールを起動できません。Mac版の配布パッケージをご確認ください");
                return;
            }
#endif
            Menu.nudge(int(Right())-int(Left()),int(Down())-int(Up()));
            if(Click){
                const int Card=Menu.cardAt(MX,MY);
                if(Card>=0){Menu.choice=Card;Activate=true;}
            }
        }
        {
            using Entry=ot::game::DepartureBoard::Entry;
            const auto Action=Menu.entry(Menu.choice);
            if(Start) {
                if (D.BeginSelectedTrip()) {
                    if(Menu.from<=0){Depart();return;}
                    // A trip from the middle is driven there first, by the
                    // same means as a move on the route map.
                    if(D.Travel.start(*D.Run,Menu.from)){
                        Menu.resume=false;D.Status.Empty();
                        PC->FlushPressedKeys();
                        D.DisplayTrain(Camera);
                        return;
                    }
                }
                D.Status=TEXT("運転データを読み込めません");
            } else if (!WasRoutes && Activate && Action==Entry::Coupling && !SystemKey) {
                if (D.Yard || D.Switch(ot::game::expansion::UnoSlot,false,nullptr,false,false,false,true)) {
                    ++D.Generation;
                    D.World.ApplyEnvironment(EOTTimeOfDay::Day,EOTWeather::Clear);
                    D.Link.select();D.ShowLink(Camera);
                    PC->FlushPressedKeys();D.LastTime=FPlatformTime::Seconds();
                    return;
                }
            } else if (SystemKey || (!WasRoutes && Activate && Action==Entry::Settings)) {
                D.SettingsOpen=true;D.DraftGraphics=D.Graphics;D.OpenPreferences();
                D.SettingsRow=0;D.HudPref.open();D.Status.Empty();
            } else if (!WasRoutes && Activate && Action==Entry::Sounds) {
                D.SoundRow=0;D.SoundAction=0;
                D.World.Audio.StockPreview(0,0,false,D.World.Quiet);
                return;
            } else if (!WasRoutes && Activate && Action==Entry::Showroom) {
                if (D.DeparturesLoaded) {
                    D.Show.open(Menu,D.World.Seen);
                    Menu.page=ot::game::DepartureBoard::Page::Showroom;D.Status.Empty();
                }
            } else if (!WasRoutes && Activate && Action==Entry::Routes) {
                if (D.DeparturesLoaded) { Menu.routesPage(D.Weather);D.Status.Empty(); }
            } else if (!WasRoutes && Activate && Action==Entry::Resume && D.Run) {
                if (D.Run->state().currentSnapshot().phase==ot::sim::RunPhase::Paused) {
                    ot::sim::Command Command;Command.pauseToggle=true;
                    D.Run->advance(0,Command);
                }
                D.World.TitleCamera=false;
                if(D.TestMode.IsEmpty())D.World.Quiet=D.HornMuted;
                Menu.leave();
                D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius);
                D.LastTime=FPlatformTime::Seconds();
                PC->FlushPressedKeys();
                return;
            }
        }
        D.DisplayTrain(Camera);
        return;
    }
