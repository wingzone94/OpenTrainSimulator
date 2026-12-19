        if (D.TestMode==TEXT("descent")) {
            // Fast-forward the real 60 Hz command stream up to a fixed marker.
            // All measured frames below advance with the observed wall clock.
            const auto& RunState=D.Run->state();
            const auto& State=RunState.currentSnapshot();
            constexpr double LeadIn=18640.,RunOut=19190.;
            if (!D.WarmupDone) {
                for (int i=0;i<1000 && State.pathM<LeadIn;++i) {
                    if (D.Run->advance(1./60.,{})!=1 || State.phase==ot::sim::RunPhase::Failed ||
                        State.tick>160000) {
                        D.FinishTestAndExit(TEXT("descent_setup_failed_report.json"));
                        return;
                    }
                }
                if (State.pathM<LeadIn) {
                    D.TestStartSec=Now;
                    return;
                }
                D.World.Update(Camera,RunState,D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius,
                    float(D.Run->controls().throttle),float(D.Run->controls().brake));
                if (Now-D.TestStartSec>=D.WarmupSec) {
                    D.WarmupDone=true;
                    D.Frames.Begin(D.World.TileSwapCount());
                    D.TestStartSec=Now;
                    D.MaxPathRecorded=State.pathM;
                    D.EventLogJson.Add(FString::Printf(
                        TEXT("{\"event\":\"descentStart\",\"tick\":%llu,\"pathM\":%.3f,\"ceiling\":%d,\"telemetry\":%s}"),
                        static_cast<unsigned long long>(State.tick),State.pathM,D.Graphics.MaxFps,D.ShowTelemetry?TEXT("true"):TEXT("false")));
                    D.TestCaptureArmed=ot::present::StartCapture();
                    ot::present::UpdateContext(State.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
                }
                return;
            }
            const double Before=State.pathM;
            D.Run->advance(Elapsed,{});
            D.LastThrottle=float(D.Run->controls().throttle);
            D.LastBrake=float(D.Run->controls().brake);
            D.MaxPathRecorded=State.pathM;
            ot::present::UpdateContext(State.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            D.World.Update(Camera,RunState,D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
            D.Frames.Add({Now-D.TestStartSec,State.pathM,float(D.FrameMs),float(D.LastGtMs),float(D.LastRtMs),
                          float(D.LastGpuMs),float(FPlatformMemory::GetStats().UsedPhysical/1048576.),float(D.World.LastTileSwapMs()),
                          D.LastDrawCalls,D.LastPrimitives,D.World.ActiveCell(),D.World.TileSwapCount(),D.World.Traffic.Current.family});
            for (double Mark:{ot::sim::ofuna::Descent,19000.,ot::sim::ofuna::Level,RunOut}) {
                if (Before<Mark && State.pathM>=Mark)D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"descentMarker\",\"targetM\":%.0f,\"tick\":%llu,\"pathM\":%.3f,\"elapsed\":%.6f,\"speed\":%.3f}"),
                    Mark,static_cast<unsigned long long>(State.tick),State.pathM,Now-D.TestStartSec,State.speedMps));
            }
            if (State.phase!=ot::sim::RunPhase::Running || !D.Run->automatic() || Now-D.TestStartSec>150.) {
                D.FinishTestAndExit(TEXT("descent_interrupted_report.json"));
                return;
            }
            if (State.pathM>=RunOut)D.FinishTestAndExit(TEXT("descent_report.json"));
            return;
        }
