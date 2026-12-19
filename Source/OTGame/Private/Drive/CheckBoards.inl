        // Fully assembled vehicles, with the same materials and service data as
        // the player. Index 0..2 are exhibitions; all other views run Switch().
        if (D.TestMode==TEXT("headboards")) {
            constexpr int GalleryCount=12;
            constexpr int Total=GalleryCount+2*8;
            if (D.CheckIndex==Total) {
                D.FinishTestAndExit(TEXT("headboards_report.json"));return;
            }
            const int Shot=D.CheckIndex;
            const bool Exhibit=Shot<GalleryCount;
            const int Pick=Exhibit?-1:(Shot-GalleryCount)/2;
            if (D.SettleFrames==0) {
                if (!Exhibit && (Shot-GalleryCount)%2==0 && !D.Switch(Pick)) {
                    D.FinishTestAndExit(TEXT("headboards_failed_report.json"));return;
                }
                D.Gallery=Exhibit?Shot%3:-1;
                D.View=1;
                D.HideHud=true;
                D.World.Quiet=true;
                D.World.BoardCamera=Exhibit?Shot/3:((Shot-GalleryCount)%2==0?0:4);
                D.SettleFrames=19;
            }
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius);
            if (--D.SettleFrames==3) {
                const auto& F=D.World.Fleet;
                const FString Name=FString::Printf(TEXT("%02d_%s_%s.png"),Shot,
                    F.Series==0?TEXT("113"):F.Series==1?TEXT("E217"):TEXT("E235"),
                    D.World.BoardCamera==0?TEXT("panel"):D.World.BoardCamera==1?TEXT("front"):
                    D.World.BoardCamera==2?TEXT("approach"):D.World.BoardCamera==3?TEXT("edge"):TEXT("side"));
                RequestShot(*Name);
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"shot\":\"%s\",\"pick\":%d,\"page\":%d,\"series\":%d,\"camera\":%d}"),
                    *Name,Pick,F.HeadboardPage,F.Series,D.World.BoardCamera));
            }
            if (!D.SettleFrames)++D.CheckIndex;
            return;
        }
