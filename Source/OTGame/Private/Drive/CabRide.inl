        if (D.TestMode==TEXT("cabride") || D.TestMode==TEXT("sightlines") || D.TestMode==TEXT("plants") || D.TestMode==TEXT("kamakura")) {
            // Drive through normal simulation commands. Accelerate only between
            // photographs, never in the frame-time measurement modes.
            struct FPlace {double M;const TCHAR* Key;int Camera;};
            static const FPlace Journey[]={
                {0,TEXT("kurihama"),0},{8,TEXT("left_platform"),2},{65,TEXT("meadow"),1},
                {153,TEXT("merge"),1},{238,TEXT("turnout"),3},{485,TEXT("left_bend"),1},
                {818,TEXT("overpass"),2},{884,TEXT("crossing"),1},{1104,TEXT("right_bend"),1},
                {1622,TEXT("road"),1},{2187,TEXT("homes"),2},{2475,TEXT("loop"),1},
                {2748,TEXT("kinugasa"),1},{2951,TEXT("island"),0},{3322,TEXT("apartments"),1},
                {3675,TEXT("long_bore"),1},{4127,TEXT("inside"),0},{4952,TEXT("outlet"),1},
                {5061,TEXT("hemi"),2},{5294,TEXT("yokosuka"),1},{5485,TEXT("yokosuka_curve"),2},
                {5622,TEXT("yoshikura"),1},{5857,TEXT("houses"),1},{5980,TEXT("tanoura"),1},
                {6262,TEXT("nagaura"),1},{6612,TEXT("shikkama"),2},{6761,TEXT("station_light"),1},
                {6810,TEXT("taura_platform"),1},{6934,TEXT("taura_bridge"),2},{6967,TEXT("taura_brick"),1},
                {6999.9,TEXT("door_cut"),0},{7113,TEXT("out_of_taura"),1},{7640,TEXT("valley"),1},
                {7977,TEXT("numama"),1},{8709,TEXT("blue_bridge"),1},{9050,TEXT("cutting"),2},
                {9309,TEXT("residential"),1},{9779,TEXT("higashi_zushi"),1},{10008,TEXT("street"),1},
                {10444,TEXT("open_line"),3},{11170,TEXT("sidings"),1},{11515,TEXT("ladder"),1},
                {11772,TEXT("zushi"),1},{11938,TEXT("station_curve"),2}
            };
            static const FPlace Flora[]={
                {0,TEXT("cab"),0},{8,TEXT("fence"),4},{8,TEXT("fence_again"),4},
                {24,TEXT("sedge"),5},{65,TEXT("meadow"),1},{110,TEXT("gravel"),4},
                {305,TEXT("lot"),9},{488,TEXT("field"),5},{1622,TEXT("street"),1},
                {2413,TEXT("cutting"),6},{2748,TEXT("platform"),1},{2874,TEXT("forest"),7},
                {3675,TEXT("portal"),1},{3711,TEXT("crown"),8},{5654,TEXT("ivy"),8},
                {6651,TEXT("triple"),8},{6934,TEXT("taura"),2},{6967,TEXT("arch"),1},
                {7640,TEXT("valley"),1},{7977,TEXT("numama"),1},{9031,TEXT("ferns"),6},
                {9050,TEXT("overlook"),2},{9309,TEXT("residential"),1}
            };
            static const FPlace North[]={
                {11930,TEXT("zushi_home"),0},{12041,TEXT("departure"),1},{12192,TEXT("ladder"),2},
                {12472,TEXT("curve"),1},{12888,TEXT("houses"),1},{13225,TEXT("crossing"),1},
                {13529,TEXT("portal"),1},{13745,TEXT("south_bore"),1},{13955,TEXT("slope"),1},
                {14355,TEXT("village"),1},{14876,TEXT("town"),1},{15145,TEXT("approach"),1},
                {15268,TEXT("kamakura_island"),1},{15442,TEXT("island_end"),2},{15508,TEXT("deck"),1},
                {15790,TEXT("green"),1},{15948,TEXT("road"),1},{16342,TEXT("north_portal"),1},
                {16565,TEXT("north_bore"),1},{16682,TEXT("trees"),1},{16952,TEXT("kita_kamakura"),1},
                {17162,TEXT("platform_tail"),2},{17233,TEXT("gate"),1},{17610,TEXT("valley"),1},
                {18039,TEXT("crossing_north"),1},{18338,TEXT("yard"),1},{18604,TEXT("tenements"),1},
                {18874,TEXT("right_bend"),1},{19154,TEXT("ofuna"),1},{19344,TEXT("viaduct"),1},
                {19429,TEXT("ofuna_home"),2},{19487,TEXT("terminal"),0}
            };
            const bool Northbound=D.TestMode==TEXT("kamakura");
            const bool Botanical=D.TestMode==TEXT("plants");
            const FPlace* Points=Botanical?Flora:Northbound?North:Journey;
            const int Count=Botanical?int(UE_ARRAY_COUNT(Flora)):Northbound?int(UE_ARRAY_COUNT(North)):int(UE_ARRAY_COUNT(Journey));
            if (D.TestTicks==1) {
                if(!D.Switch(Northbound?8:1,!Northbound)) {D.FinishTestAndExit(TEXT("switch_failed_report.json"));return;}
                if(Northbound)D.Run->setAutomatic(true);
                D.HudPref.load(1);D.World.Quiet=true;D.PassIndex=0;
            }
            if (D.PassIndex>=Count && D.SettleFrames==0) {
                D.FinishTestAndExit(Botanical?TEXT("plants_report.json"):TEXT("cabride_report.json"));return;
            }
            const auto& Sim=D.Run->state();
            if (D.SettleFrames>0) {
                if (--D.SettleFrames==3)RequestShot(*D.PendingPhoto);
            } else {
                const auto& Point=Points[D.PassIndex];
                for (int i=0;i<810 && Sim.currentSnapshot().pathM<Point.M;++i) {
                    auto C=ComputeAutopilot(Sim);
                    const auto& Prev=Sim.currentSnapshot();
                    if (Prev.phase==ot::sim::RunPhase::Failed || D.TestTicks>5000) {
                        D.FinishTestAndExit(TEXT("cabride_failed_report.json"));return;
                    }
                    if (Prev.phase==ot::sim::RunPhase::Running && Prev.callIndex+1<Sim.service().calls.size()) {
                        const double Rem=Sim.resolvedPath().cumulativeM[Sim.service().calls[Prev.callIndex+1].vertex]-Prev.pathM;
                        const double V=Prev.speedMps;
                        C={};
                        if(Rem<=1.2)C.brake=1.;
                        else if(Rem<=V*V/1.90+15.)C.brake=std::clamp(V*V/(2.1*Rem),.15,1.);
                        else if(V<20.)C.throttle=.85;
                        else if(V>21.)C.brake=.2;
                    }
                    D.Run->advance(1./60.,Northbound?ot::sim::Command{}:C);
                    D.LastThrottle=float(D.Run->controls().throttle);D.LastBrake=float(D.Run->controls().brake);
                    if(Sim.currentSnapshot().activeDoorCut)D.DoorCutObserved=true;
                }
                const auto& S=Sim.currentSnapshot();
                if(S.pathM>=Point.M) {
                    D.HideHud=Point.Camera!=0 || D.TestMode==TEXT("sightlines");
                    D.World.PlantCamera=Point.Camera>=4?Point.Camera-4:-1;
                    D.View=Point.Camera>=3?1:0;
                    D.World.Cab.mode=Point.Camera==2?ot::game::CabMode::Zoom:
                        Point.Camera==1?ot::game::CabMode::Clear:ot::game::CabMode::Normal;
                    D.PendingPhoto=FString::Printf(TEXT("%02d_%s.png"),D.PassIndex,Point.Key);
                    D.EventLogJson.Add(FString::Printf(TEXT("{\"shot\":\"%s\",\"pathM\":%.3f,\"tick\":%llu,\"camera\":%d}"),
                        *D.PendingPhoto,S.pathM,static_cast<unsigned long long>(S.tick),Point.Camera));
                    D.SettleFrames=Botanical?23:16;++D.PassIndex;
                }
            }
            ot::present::UpdateContext(Sim.currentSnapshot().pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            D.World.Update(Camera,Sim,D.Run->pack().get(),D.Generation,D.View,D.Gallery,
                           D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
            return;
        }
