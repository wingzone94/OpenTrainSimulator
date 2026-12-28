        if (D.TestMode==TEXT("traffic")) {
            auto& T=D.World.Traffic;
            // -OTInspectM= moves the photo along the other train, -OTFamilies= ends early.
            int32 Families=ot::traffic::Count;float InspectAt=12.f;
            FParse::Value(FCommandLine::Get(),TEXT("OTFamilies="),Families);
            FParse::Value(FCommandLine::Get(),TEXT("OTInspectM="),InspectAt);
            if (D.CheckIndex>=FMath::Min(Families,ot::traffic::Count)) {
                D.FinishTestAndExit(TEXT("traffic_report.json"));return;
            }
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            const auto& Item=ot::traffic::Types[D.CheckIndex];
            T.Inspect=D.CheckIndex;
            D.Gallery=-1;
            D.View=0;
            D.World.Cab.mode=ot::game::CabMode::Clear;
            D.World.Cab.yaw=16.f;
            D.HideHud=true;
            T.InspectM=D.SettleFrames<19?InspectAt:D.SettleFrames<30?-.75f*(D.SettleFrames-19):-20.f*Item.count-90.f;
            D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius);
            if (T.Current.family!=D.CheckIndex) {
                if (++D.PassIndex>200 || T.Missing) {
                    D.EventLogJson.Add(TEXT("{\"failure\":\"stream\"}"));
                    D.FinishTestAndExit(TEXT("traffic_report.json"));
                }
                return;
            }
            if (++D.SettleFrames==16)RequestShot(*FString::Printf(TEXT("%02d_%s.png"),D.CheckIndex,UTF8_TO_TCHAR(Item.id)));
            if (D.SettleFrames==26) {
                D.EventLogJson.Add(FString::Printf(TEXT("{\"id\":\"%s\",\"cars\":%d,\"tone\":%d,\"gain\":%.4f,\"playing\":%d,\"missing\":%d}"),
                    UTF8_TO_TCHAR(Item.id),Item.count,Item.tone,D.World.Audio.PassGain,D.World.Audio.Playing(),
                    T.Missing+D.World.Fleet.Missing+D.World.Audio.Missing));
            }
            if (D.SettleFrames==35) {
                ++D.CheckIndex;D.SettleFrames=0;D.PassIndex=0;
            }
            return;
        }
