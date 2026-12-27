    if (D.MapRow>=0 && D.PauseOpen && D.Run) {
        const int Last=int(D.Run->state().service().calls.size())-1;
        using Travel=ot::game::StationTravel;
        if (Cancel || PauseKey || Press(EKeys::M)) {
            if (D.Travel.busy()) D.Travel.cancel();
            else if (!D.MapConfirm) {D.MapRow=-1;Client->bDisableWorldRendering=false;}
            D.MapConfirm=false;D.MapError=false;
        } else if (D.Travel.busy()) {
            const auto Result=D.Travel.step(3800);
            if (Result==Travel::Step::Failed)D.MapError=true;
            if (Result==Travel::Step::Arrived) {
                auto Arrived=D.Travel.take();
                if (!Arrived) {D.MapError=true;return;}
                D.ReleaseControls();
                D.Run=std::move(Arrived);
                D.Rate.reset();
                D.Timing.build(D.Guide,D.Run->state().resolvedPath(),D.Run->state().service());
                ++D.Generation;
                D.TransferTime={};D.LastThrottle=D.LastBrake=0;
                D.World.Cab.resetLook();
                D.Gallery=-1;D.World.Traffic.Inspect=-1;
                Client->bDisableWorldRendering=false;
                D.PauseOpen=false;D.MapRow=-1;D.PauseRow=0;
                D.Status.Empty();
                PC->FlushPressedKeys();
            }
        } else if (Confirm) {
            if (D.MapConfirm) {
                D.MapError=!D.Travel.start(*D.Run,D.MapRow);
                D.MapConfirm=false;
            } else {D.MapConfirm=true;D.MapError=false;}
        } else if (!D.MapConfirm) {
            const int Delta=Up() || Left()?-1:Down() || Right()?1:
                Press(EKeys::PageUp) || Press(EKeys::Gamepad_LeftShoulder)?-9:
                Press(EKeys::PageDown) || Press(EKeys::Gamepad_RightShoulder)?9:0;
            if (Delta || Press(EKeys::Home) || Press(EKeys::End))D.MapError=false;
            D.MapRow=Press(EKeys::Home)?0:Press(EKeys::End)?Last:FMath::Clamp(D.MapRow+Delta,0,Last);
        }
        // Recreate the scene only after committing the destination.
        if (!D.PauseOpen) {
            D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius);
            D.LastTime=FPlatformTime::Seconds();
            D.ArrivalNoticeUntil=D.LastTime+2.;
        }
        return;
    }
    if (D.PauseOpen && !D.SettingsOpen && D.TimetablePage<0 && D.Run &&
        (Press(EKeys::M) || (D.PauseRow==5 && Confirm))) {
        // Canvas is rendered independently of the 3D view. Do not redraw
        // the paused train behind a full-screen modal map.
        Client->bDisableWorldRendering=true;
        D.MapRow=FMath::Min(int(D.Run->state().currentSnapshot().callIndex)+1,int(D.Run->state().service().calls.size())-1);
        D.MapConfirm=D.MapError=false;
        D.PauseRow=5;
        return;
    }
