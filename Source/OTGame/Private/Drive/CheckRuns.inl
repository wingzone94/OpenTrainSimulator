        if (D.TestMode==TEXT("runall") || D.TestMode==TEXT("guide") || D.TestMode==TEXT("transfers") || D.TestMode==TEXT("ofuna")) {
            // Full deterministic ticks, accelerated between photographic checks.
            // The benchmark modes never execute this branch.
            using ot::sim::RunPhase;
            const bool One=D.TestMode==TEXT("guide");
            const bool Ofuna=D.TestMode==TEXT("ofuna");
            const bool Assist=One || Ofuna || D.TestMode==TEXT("transfers");
            const auto& StartSnap=D.Run->state().currentSnapshot();
            if (!D.CheckIndex || ((StartSnap.phase==RunPhase::Completed || StartSnap.phase==RunPhase::Failed) &&
                                  D.SettleFrames==0)) {
                if (D.CheckIndex) {
                    if (Assist) {
                        double Worst=0.;
                        for (const auto& Stop:D.Run->state().stopRecords())Worst=FMath::Max(Worst,FMath::Abs(Stop.errorM));
                        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"automatic\",\"route\":%d,\"overspeed\":%s,\"errorM\":%.4f,\"tick\":%llu}"),
                            D.CheckIndex,D.AutoViolation?TEXT("true"):TEXT("false"),Worst,static_cast<unsigned long long>(StartSnap.tick)));
                    }
                    D.ServiceLogJson.Add(FString::Printf(TEXT("{\"id\":\"%s\",\"success\":%s,\"distance\":%.2f,\"calls\":%d,\"cars\":%d,\"missing\":%d}"),
                        *JsonEscape(U(D.Run->state().service().id)),StartSnap.phase==RunPhase::Completed?TEXT("true"):TEXT("false"),
                        StartSnap.pathM,int(StartSnap.callIndex)+1,int(D.Run->state().resolvedFormation().cars.size()),D.World.Fleet.Missing));
                }
                if (Ofuna && !D.CheckIndex) D.CheckIndex=7;
                if (++D.CheckIndex>(One?1:Assist?8:7)) {D.FinishTestAndExit(TEXT("routes_report.json"));return;}
                if (!D.Switch(D.CheckIndex,!Assist)) {D.FinishTestAndExit(TEXT("switch_failed_report.json"));return;}
                D.HudPref.load(D.CheckIndex%2);
                D.PreviousCut=D.PreviousJoin=D.PreviousDetach=false;
                D.LastLoggedCallIndex=0;
                if (Assist) { D.PassIndex=0;D.NextPageTick=0;D.AutoViolation=false;D.Run->setAutomatic(true); }
                D.View=0;
                D.SettleFrames=16;
                D.PendingPhoto=FString::Printf(TEXT("route%02d_start.png"),D.CheckIndex);
            }
            const auto& Sim=D.Run->state();
            auto Capture=[&](const FString& Name,int32 Frames=8) {
                const auto& S=Sim.currentSnapshot();
                D.EventLogJson.Add(FString::Printf(TEXT("{\"route\":%d,\"event\":\"%s\",\"m\":%.2f,\"tick\":%llu,\"count\":%d}"),
                    D.CheckIndex,*Name,S.pathM,static_cast<unsigned long long>(S.tick),int(Sim.resolvedFormation().cars.size())));
                D.PendingPhoto=FString::Printf(TEXT("route%02d_%s.png"),D.CheckIndex,*Name);
                D.SettleFrames=Frames;
            };
            if (D.SettleFrames>0) {
                if (--D.SettleFrames==3 && !D.PendingPhoto.IsEmpty()) RequestShot(*D.PendingPhoto);
            } else if (Ofuna && D.TimetablePage>=0) {
                D.PauseOpen=false;
                D.TimetablePage=-1;
            } else if (Ofuna && D.PassIndex==0 && StartSnap.tick==0 && D.TestTicks<20) {
                D.PauseOpen=true;
                D.TimetablePage=0;
                Capture(TEXT("timetable"),12);
            } else {
                constexpr double Marks[]={25171.,27401.,31062.,37129.,38046.,39786.,42100.,44260.,46810.,49311.,53712.,56182.,60104.,62941.,64105.,67664.};
                for (int i=0;i<1200 && !D.SettleFrames;++i) {
                    ot::sim::Command C=Assist?ot::sim::Command{}:ComputeAutopilot(Sim);
                    const auto& Prev=Sim.currentSnapshot();
                    // Use the same conservative speed and stopping law as TestDriver.h.
                    if (!Assist && Prev.phase==RunPhase::Running && Prev.callIndex+1<Sim.service().calls.size()) {
                        const double Left=Sim.resolvedPath().cumulativeM[Sim.service().calls[Prev.callIndex+1].vertex]-Prev.pathM;
                        C={};
                        if (Left<=1.2) C.brake=1.;
                        else if (Left<=Prev.speedMps*Prev.speedMps/1.90+15.)
                            C.brake=std::clamp(Prev.speedMps*Prev.speedMps/(2.1*Left),.15,1.);
                        else if (Prev.speedMps<20.) C.throttle=.85;
                        else if (Prev.speedMps>21.) C.brake=.2;
                    }
                    D.Run->advance(1./60.,C);
                    D.LastThrottle=float(D.Run->controls().throttle);
                    D.LastBrake=float(D.Run->controls().brake);
                    const auto& S=Sim.currentSnapshot();
                    const bool Cut=bool(S.activeDoorCut), Join=bool(S.joinPrompt);
                    if (Cut && !D.PreviousCut) {D.DoorCutObserved=true;Capture(TEXT("taura_cut"));}
                    if (!Cut && D.PreviousCut) D.DoorCutCleared=true;
                    if (Join && !D.PreviousJoin) {D.JoinPromptObserved=true;Capture(FString::Printf(TEXT("join%02d"),int(S.callIndex)));}
                    if (!Join && D.PreviousJoin && S.phase!=RunPhase::Failed) D.JoinSucceeded=true;
                    if (S.detachBlackout!=D.PreviousDetach) Capture(S.detachBlackout?TEXT("blackout"):TEXT("detached"));
                    D.PreviousCut=Cut; D.PreviousJoin=Join; D.PreviousDetach=S.detachBlackout;
                    if (S.callIndex>D.LastLoggedCallIndex) {
                        D.LastLoggedCallIndex=S.callIndex;
                        if (!D.SettleFrames && (D.CheckIndex==1 || Ofuna))
                            Capture(U(Sim.service().calls[S.callIndex].nodeId));
                    }
                    if (Assist) {
                        if (S.limitMps && S.speedMps>*S.limitMps+.001) D.AutoViolation=true;
                        if (D.NextPageTick && uint64(S.tick)>=D.NextPageTick) {
                            Capture(FString::Printf(TEXT("more%02d"),D.PassIndex-1),10);
                            D.NextPageTick=0;
                        }
                        if (!D.SettleFrames && size_t(D.PassIndex)<D.Guide.points.size()) {
                            const auto& Pt=D.Guide.points[D.PassIndex];
                            if (S.displayPathM>=Pt.atM-(Pt.kind==ot::game::GuideKind::Stop?399.9:175.)) {
                                const auto Slot=ot::game::stationIcon(Pt.name);
                                const bool Stop=Pt.kind==ot::game::GuideKind::Stop;
                                const auto& Calls=Sim.service().calls;
                                const int Changes=Stop && S.callIndex+1<Calls.size()?
                                    ot::game::connections(Calls[S.callIndex+1].nodeId,Calls.back().nodeId).count:0;
                                if (One || Stop) {
                                    const FString Code=Slot<0?FString(TEXT("none")):FString(UTF8_TO_TCHAR(ot::game::kStationNumbers[Slot].code.data()));
                                    D.HudPref.load(D.PassIndex%2);
                                    if (Changes>4)D.NextPageTick=S.tick+240;
                                    Capture(FString::Printf(TEXT("%s%02d_%s_x%02d"),Stop?TEXT("call"):TEXT("pass"),
                                        D.PassIndex,*Code,Changes),10);
                                }
                                ++D.PassIndex;
                            }
                        }
                    } else if (D.CheckIndex==1 && D.PassIndex<int(UE_ARRAY_COUNT(Marks)) && S.pathM>=Marks[D.PassIndex])
                        Capture(FString::Printf(TEXT("guide%02d"),D.PassIndex++),12);
                    if (S.phase==RunPhase::Completed || S.phase==RunPhase::Failed) {
                        Capture(S.phase==RunPhase::Completed?TEXT("end"):TEXT("failed"));
                        break;
                    }
                }
            }
            ot::present::UpdateContext(Sim.currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            D.World.Update(Camera,Sim,D.Run->pack().get(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
            return;
        }
