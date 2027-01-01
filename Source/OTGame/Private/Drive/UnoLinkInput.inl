        if(D.Link.active()){
            using Exercise=ot::game::UnoCoupling;
            auto& L=D.Link;
            const double LinkDt=(D.TestMode==TEXT("unolink") || D.TestMode==TEXT("maptest"))?
                (FParse::Param(FCommandLine::Get(),TEXT("OTLinkFilm"))?2.:6.)/60.:Elapsed;
            L.afterContact(LinkDt);
            const float LocalX=MouseX/UIScale-(Pixels.X/UIScale-1280.f)*.5f;
            const float Bottom=Pixels.Y/UIScale-MouseY/UIScale;
            auto Hit=[&](float X,float FromBottom,float W,float H) {
                return Click && LocalX>=X && LocalX<X+W && Bottom<=FromBottom && Bottom>FromBottom-H;
            };
            const bool PickCamera=Click && MouseY/UIScale>=22 && MouseY/UIScale<72 &&
                                  LocalX>=982 && LocalX<1242;
            if(Press(EKeys::V) || Press(EKeys::Gamepad_FaceButton_Top))L.cycleView();
            if(PickCamera){L.cab=false;L.view=LocalX<1112?Exercise::View::Front:Exercise::View::Side;}
            if(!L.selecting() && !L.atYokokawa() && (Press(EKeys::C) || Press(EKeys::Gamepad_RightThumbstick) ||
               (Click && MouseY/UIScale>=22 && MouseY/UIScale<72 && LocalX>=788 && LocalX<914))){
                L.cab=!L.cab;L.view=Exercise::View::Front;
            }
            if(L.selecting()){
                if(Press(EKeys::J) || Press(EKeys::Gamepad_FaceButton_Left) ||
                   (Click && LocalX>=620 && LocalX<906 && MouseY/UIScale>=22 && MouseY/UIScale<76)){
                    namespace Ex=ot::game::expansion;
                    for(int Slot=Ex::First;Slot<=Ex::Last;++Slot){
                        if(Exercise::task(Ex::atSlot(Slot)->id)!=Exercise::okayama)continue;
                        if(D.OpenTask(Slot,Camera))PC->FlushPressedKeys();
                        break;
                    }
                    return;
                }
                if(Cancel || Hit(50,56,182,44)){
                    L.close();D.Yard.reset();++D.Generation;
                    D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
                    D.DisplayTrain(Camera);PC->FlushPressedKeys();
                    D.LastTime=FPlatformTime::Seconds();return;
                }
                L.menu(int(Down())-int(Up()),int(Right())-int(Left()));
                for(int Row=0;Row<3;++Row)
                    for(int K=0;K<(Row==2?2:3);++K)
                        if(Hit(188+147*K,209-Row*51,139,43))L.choose(Row,K);
                if(Confirm || Hit(918,121,306,58))L.start();
            }else if(Cancel || (L.ended() && Hit(1040,118,184,52))){
                if(L.onBranch()){
                    D.CloseTask(Camera);PC->FlushPressedKeys();return;
                }
                L.select();
            }else if(L.ended()){
                if(Confirm || Press(EKeys::R) || Hit(836,118,194,52))L.start();
            }else if(L.paused()){
                if(Confirm || PauseKey || Hit(466,166,348,46))L.resume();
                else if(Press(EKeys::R) || Hit(466,112,348,46))L.start();
            }else if(Confirm || PauseKey || Hit(1146,43,90,36)){
                L.pause();
            }else{
                const bool Plus=Up() || Hit(924,131,98,55);
                const bool Minus=Down() || Hit(1126,131,98,55);
                const bool Neutral=Hit(1025,131,98,55);
                L.drive(LinkDt,Plus || Neutral,Minus || Neutral,WheelInput());
            }
            D.ShowLink(Camera);
            D.World.Audio.SetHorn(L.driving() && !D.World.Quiet && !D.HornMuted &&
                HornKey());
            return;
        }
