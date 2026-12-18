        if (D.TestMode==TEXT("portfolio") || D.TestMode==TEXT("cabreview")) {
            const bool Review=D.TestMode==TEXT("cabreview");
            const int Interval=Review?32:24;
            const int Shot=(D.TestTicks-1)/Interval;
            const int Phase=(D.TestTicks-1)%Interval;
            const int Last=Review?10:40;
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            if (Shot>=Last) {
                D.FinishTestAndExit(TEXT("portfolio_report.json")); return;
            }
            static const TCHAR* Titles[]={TEXT("113_Kurihama"),TEXT("E217_Kurihama"),TEXT("E235_Kurihama"),
                TEXT("system"),TEXT("pause"),TEXT("cab_zoom"),TEXT("cab_clear"),TEXT("outside"),TEXT("ordinary"),TEXT("upper")};
            static const TCHAR* Angles[]={TEXT("front"),TEXT("side"),TEXT("rear"),TEXT("three_quarter"),
                TEXT("cab"),TEXT("green4"),TEXT("green5"),TEXT("pair"),TEXT("upper"),TEXT("lower")};
            static const TCHAR* Trains[]={TEXT("113"),TEXT("E217"),TEXT("E235")};
            if (Phase==0) {
                D.HideHud=false; D.SettingsOpen=false; D.PauseOpen=false; D.ShowTelemetry=false; D.View=0;
                D.Gallery=-1; D.World.Cab.mode=ot::game::CabMode::Normal;
                D.LastBrake=0; D.LastThrottle=.6f;
                if (Shot<3) {
                    D.Switch(Shot==2?3:Shot);
                    D.HudPref.load(Shot==1?1:0);
                    if (Shot==1) D.Run->signal(ot::sim::SignalMode::Atc,D.Run->state().currentSnapshot().limitMps);
                } else if (Shot==3) {
                    D.SettingsOpen=true; D.DraftGraphics=D.Graphics; D.HudPref.open(); D.HudPref.toggle();
                    const auto Expect=D.HudPref.draft; D.HudPref.apply();
                    const bool Saved=D.SaveGraphicsSettings();D.HudPref.load(0);
                    D.GraphicsSaveRestoreOk=Saved && D.LoadGraphicsSettings() && D.HudPref.active==Expect;
                } else if (Shot==4) {
                    D.PauseOpen=true; D.PauseRow=1;
                } else if (Shot==5) D.World.Cab.mode=ot::game::CabMode::Zoom;
                else if (Shot==6) D.World.Cab.mode=ot::game::CabMode::Clear;
                else if (Shot<10) D.View=Shot-6;
                else {
                    const int Mode=(Shot-10)%10, Model=(Shot-10)/10;
                    static const int Groups[]={0,0,5,0,6,1,2,4,7,8};
                    D.HideHud=true; D.Gallery=Model+Groups[Mode]*3; D.World.Inspect=true;
                    D.Angle=Mode==0?0.f:Mode==2?PI:Mode==3?-.49f:-PI*.5f;
                    D.World.GalleryElevation=Mode==3?366.f:229.f;
                    D.Radius=Mode==0 || Mode==2?2040.f:Mode==3?2010.f:Mode==7?5440.f:2910.f;
                    if (Mode==1) D.Radius=3200.f;
                }
            }
            if (Shot<=2 && Phase>0) {
                ot::sim::Command Input;
                Input.throttle=.9;
                D.LastThrottle=.9f;
                for (int Tick=0;Tick<29;++Tick) D.Run->advance(1./60.,Input);
            }
            D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
            if (Phase==Interval-5) {
                FString Id=Shot<10?FString(Titles[Shot]):FString::Printf(TEXT("%s_%s"),Trains[(Shot-10)/10],Angles[(Shot-10)%10]);
                FString File=FString::Printf(TEXT("%02d_%s.png"),Shot,*Id);
                RequestShot(*File);
                const auto& S=D.Run->state().currentSnapshot();
                const FString Log=FString::Printf(TEXT("%s,%d,%d,%d,%llu,%.3f,%.3f,%d,%d,%d,%d,%.2f,%.2f\n"),
                    *File,D.View,D.Gallery,int(D.HudPref.active),static_cast<unsigned long long>(S.tick),S.pathM,S.speedMps,
                    D.World.Fleet.Missing,D.LastDrawCalls,D.LastPrimitives,int(D.PeakPhysicalBytes/1048576),D.FrameMs,D.World.MaxTileSwapMs());
                FFileHelper::SaveStringToFile(Log,*FPaths::Combine(D.TestOutDir,TEXT("shots.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
            }
            return;
        }
