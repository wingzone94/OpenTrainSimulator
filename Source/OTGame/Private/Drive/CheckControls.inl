        // Scripted input and image runs are deliberately separate from profiling.
        if (D.TestMode==TEXT("controls") || D.TestMode==TEXT("ridefilm")) {
            const bool Movie=D.TestMode==TEXT("ridefilm");
            const auto& State=D.Run->state().currentSnapshot();
            D.ScriptKey=EKeys::Invalid;
            D.World.Quiet=true;
            if (Movie || D.TestTicks>12) {
                if (!D.WarmupDone) {
                    if (!D.Run->automatic()) D.Run->setAutomatic(true);
                    for (int i=0;i<1800 && !(Movie?State.pathM>=443.:bool(State.joinPrompt));++i) {
                        if (D.Run->advance(1./60.,{})!=1 || State.tick>150000 ||
                            State.phase==ot::sim::RunPhase::Failed || State.phase==ot::sim::RunPhase::Completed) {
                            D.FinishTestAndExit(TEXT("setup_failed_report.json"));return;
                        }
                    }
                    if (!(Movie?State.pathM>=443.:bool(State.joinPrompt))) return;
                    D.WarmupDone=true;
                    D.Run->setAutomatic(Movie);
                    D.JoinPromptObserved=bool(State.joinPrompt);
                }
                if (Movie) {
                    D.HideHud=true;
                    if (D.CheckIndex>=100) { D.FinishTestAndExit(TEXT("film_report.json"));return; }
                    D.Run->advance(3./60.,{});
                    D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius,
                        float(D.Run->controls().throttle),float(D.Run->controls().brake));
                    if (D.CheckIndex>=4)RequestShot(*FString::Printf(TEXT("frame_%03d.png"),D.CheckIndex-4));
                    ++D.CheckIndex;
                    return;
                }
                ++D.CheckIndex;
                if (!State.joinPrompt || D.CheckIndex>235) {
                    const auto& Contact=D.Run->coupling();
                    D.JoinSucceeded=State.phase==ot::sim::RunPhase::Completed && State.carCount==15 && Contact.score()>0;
                    D.EventLogJson.Add(FString::Printf(
                        TEXT("{\"event\":\"contact\",\"ticks\":%d,\"kmh\":%.5f,\"gap\":%d,\"score\":%d}"),
                        Contact.ticks,Contact.kmh(),Contact.gap,Contact.score()));
                    D.FinishTestAndExit(TEXT("controls_report.json"));return;
                }
                switch (D.CheckIndex) {
                case 3:D.ScriptKey=EKeys::SpaceBar;break;
                case 4:D.ScriptKey=EKeys::Right;break;
                case 5:D.ScriptKey=EKeys::Enter;break;
                case 6:D.ScriptKey=EKeys::Gamepad_FaceButton_Bottom;break;
                case 7:D.ScriptKey=EKeys::Up;break;
                case 25:RequestShot(TEXT("coupling.png"));break;
                case 82:D.ScriptKey=EKeys::Down;break;
                case 165:RequestShot(TEXT("approach.png"));break;
                default:break;
                }
            } else {
                if (D.TestTicks==2 || D.TestTicks==4)D.ScriptKey=EKeys::Up;
                if (D.TestTicks==6 || D.TestTicks==8 || D.TestTicks==9)D.ScriptKey=EKeys::Down;
                if (D.TestTicks==11)D.ScriptKey=EKeys::Up;
            }
        }
