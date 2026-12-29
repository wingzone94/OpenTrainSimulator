        // The vehicle hall. It is reached from the title only, never from a
        // running or a paused train.
        if(Menu.showroom()){
            using Hall=ot::game::Showroom;
            auto& Show=D.Show;
            const float MarginR=Pixels.X/UIScale-FMath::Max(48.f,.049f*Pixels.X/UIScale);
            auto Aim=Point?Show.hit(MX,MY):Hall::Hit{};
            if(Point && Aim.zone==Hall::Zone::None)Aim=Show.barHit(MouseX/UIScale-(MarginR-Hall::barWidth),MY);
            if(Point && Aim.zone==Hall::Zone::None)Aim=Show.stripHit(MouseX/UIScale-(MarginR-Hall::barWidth),MY,Show.cars(Menu));
            auto Leave=[&](){Menu.home(Menu.resume);Menu.select(ot::game::DepartureBoard::Entry::Showroom);D.Status.Empty();};
            if(Cancel || (Click && Aim.zone==Hall::Zone::Back)){Leave();D.DisplayTrain(Camera);return;}
            Show.move(int(Down())-int(Up()));
            if(Press(EKeys::PageDown))Show.choose(FMath::Min(int(Show.list().size())-1,Show.row()+Hall::rows));
            if(Press(EKeys::PageUp))Show.choose(FMath::Max(0,Show.row()-Hall::rows));
            if(Press(EKeys::Q) || Press(EKeys::E) || Press(EKeys::Tab) || Press(EKeys::Gamepad_LeftShoulder) || Press(EKeys::Gamepad_RightShoulder))Show.tab(!Show.passing);
            if(Right())Show.step(1);
            if(Left())Show.step(-1);
            if(Press(EKeys::C) || Press(EKeys::Gamepad_FaceButton_Top))Show.nextBody(Menu);
            // Along the train, one car at a time.
            Show.walk(Menu,int(Press(EKeys::X) || Press(EKeys::Gamepad_RightTrigger))-int(Press(EKeys::Z) || Press(EKeys::Gamepad_LeftTrigger)));
            if(Press(EKeys::Home))Show.toCar(Menu,0);
            if(Press(EKeys::End))Show.toCar(Menu,Show.cars(Menu)-1);
            bool ToTimetable=Confirm;
            if(Click)switch(Aim.zone){
                case Hall::Zone::Driven:Show.tab(false);break;
                case Hall::Zone::Passing:Show.tab(true);break;
                case Hall::Zone::Row:Show.choose(Aim.index);break;
                case Hall::Zone::Look:Show.aim(Aim.index);break;
                case Hall::Zone::Body:Show.nextBody(Menu);break;
                case Hall::Zone::Drive:ToTimetable=true;break;
                case Hall::Zone::Car:Show.toCar(Menu,Aim.index);break;
                case Hall::Zone::Before:Show.walk(Menu,-1);break;
                case Hall::Zone::After:Show.walk(Menu,1);break;
                default:break;
            }
            if(Live){
                float DragX=0,DragY=0;
                PC->GetInputMouseDelta(DragX,DragY);
                float PointX=0,PointY=0;
                if((D.WantedOutput.X>0 || !PC->GetMousePosition(PointX,PointY)))FOTDrive::Pointer(Client,PointX,PointY);
                const bool OverList=PointX/UIScale<FMath::Max(48.f,.049f*Pixels.X/UIScale)+Hall::width;
                const float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
                if(OverList){if(Wheel!=0.f)Show.move(Wheel<0.f?1:-1);}
                else Show.turn(HeldNow && !Click?DragX*.012f:0.f,HeldNow && !Click?-DragY*2.f:0.f,-140.f*Wheel);
                const float StickX=Analog(EKeys::Gamepad_RightX),StickY=Analog(EKeys::Gamepad_RightY);
                Show.turn(FMath::Abs(StickX)>.15f?StickX*DeltaSeconds*1.9f:0.f,FMath::Abs(StickY)>.15f?StickY*DeltaSeconds*420.f:0.f,0.f);
            }
            if(ToTimetable && !Show.passing && Show.item()>=0){
                const int Slot=Menu.services[Show.item()].slot;
                Menu.routesPage(D.Weather);Menu.pick(Slot);
                D.Status.Empty();
            }else if(SystemKey){
                D.SettingsOpen=true;D.DraftGraphics=D.Graphics;D.OpenPreferences();
                D.SettingsRow=0;D.HudPref.open();D.Status.Empty();
            }
            D.DisplayTrain(Camera);
            return;
        }
