        // A vehicle which only passes the driver's train can still be heard
        // in isolation. Presentation only: no timetable switch, no saved edits.
        if(!WasRoutes && !D.Link.active()){
            const float PX=MouseX/UIScale-(Pixels.X/UIScale-1280.f)*.5f;
            const float PY=MY;
            auto Button=[&](float X,float Y,float W,float H){
                return Click && PX>=X && PX<X+W && PY>=Y && PY<Y+H;
            };
            if(D.SoundRow>=0){
                constexpr int Count=int(std::size(ot::audio::soundList));
                constexpr int AreaCount=int(std::size(ot::audio::soundAreas));
                int Turn=int(Press(EKeys::E) || Press(EKeys::Gamepad_RightShoulder))-int(Press(EKeys::Q) || Press(EKeys::Gamepad_LeftShoulder));
                int Area=(D.SoundArea+Turn+AreaCount)%AreaCount;
                for(int i=0;i<AreaCount;++i)if(Button(116+i*126,126,120,34))Area=i;
                TArray<int> Shown;
                for(int i=0;i<Count;++i)if(ot::audio::soundIn(i,Area))Shown.Add(i);
                // Another area keeps the train if it is there, else its first.
                D.SoundArea=Area;
                const int Total=Shown.Num(),At=FMath::Max(0,Shown.Find(D.SoundRow));
                const int Start=FMath::Clamp(At-4,0,FMath::Max(0,Total-9));
                const int Delta=int(Down() || Press(EKeys::MouseScrollDown))-int(Up() || Press(EKeys::MouseScrollUp));
                int Pick=(At+Delta+Total)%Total;
                for(int i=0;i<FMath::Min(9,Total);++i)if(Button(116,171+48*i,508,46))Pick=Start+i;
                if(Press(EKeys::PageDown))Pick=FMath::Min(Total-1,Pick+9);
                if(Press(EKeys::PageUp))Pick=FMath::Max(0,Pick-9);
                Pick=Shown[Pick];
                D.SoundRow=Pick;
                D.SoundAction=0;
                if(Cancel || Button(1006,78,146,46)){
                    D.World.Audio.StockPreview(-1,0,false,true);
                    D.SoundRow=-1;D.DisplayTrain(Camera);D.LastTime=FPlatformTime::Seconds();return;
                }
                if(Left() || Button(678,310,214,67))D.SoundAction=1;
                if(Right() || Button(910,310,214,67))D.SoundAction=-1;
                const bool Blast=Held(EKeys::SpaceBar) || Press(EKeys::SpaceBar) || Button(678,401,446,69);
                D.World.Audio.StockPreview(Pick,D.SoundAction,Blast,D.World.Quiet);
                return;
            }
        }
