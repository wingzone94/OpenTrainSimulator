    auto Up=[&](){return Press(EKeys::Up) || Press(EKeys::Gamepad_DPad_Up);};
    auto Down=[&](){return Press(EKeys::Down) || Press(EKeys::Gamepad_DPad_Down);};
    auto Right=[&](){return Press(EKeys::Right) || Press(EKeys::Gamepad_DPad_Right);};
    auto Left=[&](){return Press(EKeys::Left) || Press(EKeys::Gamepad_DPad_Left);};
    bool Confirm=Press(EKeys::Enter) || Press(EKeys::Gamepad_FaceButton_Bottom);
    const bool Cancel=Press(EKeys::Escape) || Press(EKeys::Gamepad_FaceButton_Right);
    // Escape while driving opens the pause menu. It never closes the game.
    const bool EscapePause=Press(EKeys::Escape) && D.Run && !D.Home.active() && !D.Link.active() && !D.PauseOpen &&
        !D.SettingsOpen && D.TimetablePage<0 && D.MapRow<0 && !D.ShowHelp && D.Gallery<0 && !D.Benchmark.active();
    // Enter answers an incident first.
    const bool Asked=D.Run && !D.PauseOpen && D.Incidents.choosing();
    const bool PauseKey=EscapePause || Press(EKeys::Gamepad_Special_Right) ||
        (Press(EKeys::Enter) && !Asked && !D.Home.active() && !D.PauseOpen && !D.SettingsOpen && D.TimetablePage<0);
    const bool SystemKey=Press(EKeys::O) || Press(EKeys::Gamepad_Special_Left);
    // The pointer picks a pause row. The arrows of a value count as left and right.
    int PauseWay=0;
    if(D.PauseOpen && !D.SettingsOpen && !D.Home.active() && D.TimetablePage<0 && D.MapRow<0 && !D.Benchmark.active() &&
       !Scripted && FSlateApplication::IsInitialized()) {
        const bool Holding=PC->IsInputKeyDown(EKeys::LeftMouseButton) ||
            FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
        float PX=0,PY=0;
        if(Holding && !D.MenuButtonDown && FOTDrive::Pointer(Client,PX,PY)) {
            using Sheet=ot::pause::Panel;
            const FIntPoint Pixels=Client->Viewport->GetSizeXY();
            const float Unit=FMath::Max(.4f,FMath::Min(Pixels.X/1280.f,Pixels.Y/720.f));
            const auto Hit=ot::pause::touch(PX/Unit-(Pixels.X/Unit-Sheet::Wide)*.5f,PY/Unit-(Pixels.Y/Unit-Sheet::High)*.5f);
            if(Hit.row>=0) {
                D.PauseRow=Hit.row;PauseWay=Hit.delta;
                if(!ot::pause::Items[ot::pause::indexOf(Hit.row)].value)Confirm=true;
            }
        }
        D.MenuButtonDown=Holding;
    }
#include "RunBenchmark.inl"
#include "SelectDeparture.inl"
#include "RouteMapInput.inl"
    if (!D.Home.active() && Press(EKeys::H)) {
        D.ShowHelp=!D.ShowHelp;
        if(D.ShowHelp)D.HelpPage=D.PadNow.connected?1:0;
    } else if (D.ShowHelp && (Press(EKeys::Left) || Press(EKeys::Right) || Press(EKeys::Gamepad_LeftShoulder) || Press(EKeys::Gamepad_RightShoulder)))
        D.HelpPage=1-D.HelpPage;
    if (!D.Home.active() && Press(EKeys::F3)) D.ShowTelemetry=!D.ShowTelemetry;
    if (!D.Home.active() && Press(EKeys::F2)) D.HideHud=!D.HideHud;
    if (!D.Run && !D.Home.active()) { if (Cancel || Confirm) D.OpenTitle(false); return; }
    const bool ScheduleKey=Press(EKeys::F1);
    if (D.SettingsOpen || D.PauseOpen || PauseKey || SystemKey || ScheduleKey) {
        if (D.SettingsOpen) {
            if (Cancel || SystemKey || PauseKey) {
                D.SettingsOpen=false;
                D.HudPref.open();
            } else {
                const bool Custom=D.DraftNavTheme.kind==ot::nav::Theme::Custom;
                if (Up()) D.SettingsRow=ot::settings::step(D.SettingsRow,-1,Custom);
                if (Down()) D.SettingsRow=ot::settings::step(D.SettingsRow,1,Custom);
                if (Press(EKeys::Q) || Press(EKeys::Gamepad_LeftShoulder)) D.SettingsRow=ot::settings::turnPage(D.SettingsRow,-1);
                if (Press(EKeys::E) || Press(EKeys::Gamepad_RightShoulder) || Press(EKeys::Tab)) D.SettingsRow=ot::settings::turnPage(D.SettingsRow,1);
                if((D.SettingsRow==16 && Confirm) || Press(EKeys::F8)) {
                    D.Benchmark=FOTMenuBenchmark{};
                    D.Benchmark.phase=FOTMenuBenchmark::Phase::Offer;
                    return;
                }
                int Delta=Right()?1:Left()?-1:0;
#include "NavPickerInput.inl"
                auto& G=D.DraftGraphics;
                if (Delta) {
                    switch (D.SettingsRow) {
                    case 0: D.HudPref.toggle();break;
                    case 1: G=FOTGraphicsSettings::FromPreset(NextQuality(G.Preset,Delta));break;
                    case 2: G.Resolution=(G.Resolution+5+Delta)%5;break;
                    case 3: G.ScreenPercentage=FMath::Clamp(G.ScreenPercentage+Delta*10,50,100);break;
                    case 4: G.ViewDistanceTiles=FMath::Clamp(G.ViewDistanceTiles+Delta,2,4);break;
                    case 5: if (!D.World.UsesBakedShadows())G.Shadows=!G.Shadows;break;
                    case 6: G.Reflections=(G.Reflections+3+Delta)%3;break;
                    case 7: G.AntiAliasing=(G.AntiAliasing+3+Delta)%3;break;
                    case 8: G.TextureQuality=FMath::Clamp(G.TextureQuality+Delta,0,3);break;
                    case 9: G.RainDrops=!G.RainDrops;break;
                    case 10: G.Foliage=(G.Foliage+3+Delta)%3;break;
                    case 11: G.VSync=!G.VSync;break;
                    case 13: D.DraftMapStyle=(D.DraftMapStyle+3+Delta)%3;break;
                    case 14: D.DraftDistanceUnit=(D.DraftDistanceUnit+3+Delta)%3;break;
                    case 15: D.DraftAnnouncementMode=(D.DraftAnnouncementMode+4+Delta)%4;break;
                    case 17: D.DraftWheel=(D.DraftWheel+3+Delta)%3;break;
                    case 18: D.DraftIncidents=(D.DraftIncidents+3+Delta)%3;break;
                    case 19: D.DraftNavTheme.kind=(D.DraftNavTheme.kind+ot::nav::Theme::Kinds+Delta)%ot::nav::Theme::Kinds;break;
                    case 20: D.DraftNavEnglish=1-D.DraftNavEnglish;break;
                    case 21: if(ot::hdr::Offered())D.DraftHdr=1-D.DraftHdr;break;
                    case 22: D.DraftNavTheme.hue=(D.DraftNavTheme.hue+360+Delta*10)%360;break;
                    case 23: D.DraftNavTheme.sat=FMath::Clamp(D.DraftNavTheme.sat+Delta*5,0,100);break;
                    case 24: D.DraftNavTheme.val=FMath::Clamp(D.DraftNavTheme.val+Delta*5,20,100);break;
                    case 12: G.MaxFps=ot::settings::nextCap(G.MaxFps,Delta);break;
                    case 25: G.FullScreen=!G.FullScreen;break;
                    case 26: G.AutoInner=!G.AutoInner;break;
                    case 27: {
                        const int Was=ot::settings::targetOf(G),N=ot::settings::TargetCount;
                        ot::settings::aim(G,Was<0?(Delta>0?0:N-1):(Was+Delta+N)%N);
                        break;
                    }
                    case 28: D.DraftHold=1-D.DraftHold;break;
                    case 29: D.DraftReadLimit=1-D.DraftReadLimit;break;
                    case 30: D.DraftRadio=1-D.DraftRadio;break;
                    case 31: D.DraftPointing=1-D.DraftPointing;break;
                    }
                }
                if (Press(EKeys::BackSpace)) G=FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
                if (Confirm || Accept) {
                    G.TemporalUpsampling=G.TemporalUpsampling && ot::settings::temporalPair(G);
                    const bool Resize=D.Graphics.Resolution!=G.Resolution || D.Graphics.FullScreen!=G.FullScreen;
                    D.HoldOnDisplay=D.DraftHold;
                    D.Graphics=G; D.MapStyle=D.DraftMapStyle; D.NavTheme=D.DraftNavTheme; D.NavEnglish=D.DraftNavEnglish; if(D.HdrOutput!=D.DraftHdr){D.HdrOutput=D.DraftHdr;ot::hdr::Request(D.HdrOutput==1);} D.DistanceUnit=D.DraftDistanceUnit;
                    D.WheelMode=D.DraftWheel;D.ReadLimit=D.DraftReadLimit;D.RadioTalk=D.DraftRadio;D.Pointing=D.DraftPointing;
                    D.IncidentRate=D.DraftIncidents;
                    D.AnnouncementMode=D.DraftAnnouncementMode; D.World.AnnouncementMode=D.AnnouncementMode;
                    D.HudPref.apply(); D.World.ApplyQuality(G); D.Adapting=false;
                    if (Resize) D.ApplyResolution();
                    D.SettingsOpen=false;
                    D.Status=D.SaveGraphicsSettings()?TEXT("設定を保存しました"):TEXT("設定の保存に失敗しました");
                }
            }
        } else if (D.TimetablePage>=0) {
            const int Pages=(int(D.Run->state().service().calls.size())+8)/9;
            if (Cancel || Confirm || ScheduleKey || PauseKey) {
                D.TimetablePage=-1;
                // Opened with F1 while driving: straight back to the run.
                if(D.TimetableDirect) {
                    D.TimetableDirect=false;D.PauseOpen=false;
                    if (D.Run->state().currentSnapshot().phase==ot::sim::RunPhase::Paused) {
                        ot::sim::Command Command; Command.pauseToggle=true; D.Run->advance(0,Command);
                    }
                }
            }
            else if (Up() || Left())D.TimetablePage=(D.TimetablePage+Pages-1)%Pages;
            else if (Right() || Down())D.TimetablePage=(D.TimetablePage+1)%Pages;
        } else if (SystemKey || (D.PauseOpen && D.PauseRow==2 && Confirm)) {
            D.SettingsOpen=true; D.DraftGraphics=D.Graphics; D.OpenPreferences(); D.SettingsRow=0; D.HudPref.open();
        } else if (!D.PauseOpen) {
            D.PauseOpen=true; D.PauseRow=0; D.HudPref.open();
            D.ShowHelp=false;D.TimetableDirect=ScheduleKey;
            if (ScheduleKey)D.TimetablePage=int(D.Run->state().currentSnapshot().callIndex)/9;
            if (!D.Run->replaying() && D.Run->state().currentSnapshot().phase!=ot::sim::RunPhase::Paused) {
                ot::sim::Command Command; Command.pauseToggle=true;
                D.Run->advance(0,Command);
            }
        } else if (ScheduleKey || (D.PauseRow==4 && Confirm)) {
            D.TimetableDirect=false;
            D.TimetablePage=int(D.Run->state().currentSnapshot().callIndex)/9;
        } else if (Cancel || PauseKey || (D.PauseRow==0 && Confirm)) {
            D.PauseOpen=false;
            if (D.Run->state().currentSnapshot().phase==ot::sim::RunPhase::Paused) {
                ot::sim::Command Command; Command.pauseToggle=true; D.Run->advance(0,Command);
            }
        } else {
            if (Up()) D.PauseRow=ot::pause::step(D.PauseRow,-1);
            if (Down()) D.PauseRow=ot::pause::step(D.PauseRow,1);
            // The shortcuts shown beside the rows work here as well.
            if (Press(EKeys::D)) {D.PauseRow=3;PauseWay=1;}
            if (Press(EKeys::F7)) {D.PauseRow=6;PauseWay=1;}
            const bool Changed=Left() || Right() || Confirm || PauseWay;
            if(D.PauseRow==ot::pause::NavMode && Changed){
                D.ShowNavigation=true;
                D.NavigationAtStationsOnly=!D.NavigationAtStationsOnly;
            }
            if (D.PauseRow==ot::pause::ScreenMode && Changed) {
                D.Graphics.FullScreen=!D.Graphics.FullScreen;
                D.ApplyResolution();
                D.PauseNote=D.SaveGraphicsSettings()?TEXT(""):TEXT("表示方法を保存できませんでした");
            }
            if (D.PauseRow==1 && Changed) {
                D.HudPref.open(); D.HudPref.toggle(); D.HudPref.apply();
                D.Status=D.SaveGraphicsSettings()?TEXT(""):TEXT("設定の保存に失敗しました");
            }
            if (D.PauseRow==3 && Changed)
                D.Run->setAutomatic(!D.Run->automatic());
            if (D.PauseRow==6 && Changed)D.Rate.change(D.Run->state(),Left() || PauseWay<0?-1:1);
            if (D.PauseRow==7 && Confirm) { D.OpenTitle(true);D.DisplayTrain(Camera);return; }
            if (D.PauseRow==8 && Confirm) { FPlatformMisc::RequestExit(false); return; }
        }
        if (D.Home.active()) { D.DisplayTrain(Camera);return; }
        D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
        return;
    }
    if (Cancel && D.ShowHelp) {D.ShowHelp=false;return;}
    if (D.Gallery<0 && !D.Home.active() && !D.PauseOpen && !D.SettingsOpen && Press(EKeys::F7))
        D.Rate.change(D.Run->state(),1);
    if (D.Gallery<0 && Press(EKeys::N))D.ShowNavigation=!D.ShowNavigation;
    if (Press(EKeys::T)) {
        D.TimeOfDay=static_cast<EOTTimeOfDay>((int(D.TimeOfDay)+1)%4);
        D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
    }
    if (Press(EKeys::Y)) {
        const auto Turned=D.Home.guided?ot::weather::nextOwned(D.Weather,D.Home.license):ot::weather::next(D.Weather);
        if(Turned==D.Weather)D.SayAboutSky(TEXT("天気は、1区間を走り切ると選べるようになります"));
        D.Weather=Turned;
        D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
    }
    int Pick=-1;
#if PLATFORM_MAC
    Pick=D.QualityBar.Consume();
#endif
    if (Pick>=0 && Pick<OTQualityCount) {
        // A second tap on the active mode need not invalidate the tile pool.
        const auto& Mode=OTQualityModes[Pick];
        if (D.Graphics.Preset!=Mode.Preset || D.Graphics.Resolution!=Mode.Resolution || D.Graphics.MaxFps!=Mode.MaxFps)
            D.ApplyMode(Mode.Preset);
    } else if (Press(EKeys::F4)) D.ApplyMode(NextQuality(D.Graphics.Preset,1));
