        if(D.TestMode==TEXT("menubench")) {
            D.ScriptKey=EKeys::Invalid;
            auto& Bench=D.Benchmark;
            using Phase=FOTMenuBenchmark::Phase;
            if(D.TestTicks==1) {
                D.World.Quiet=true;
                D.Run->setAutomatic(true);
                for(int i=0;i<295;++i)D.Run->advance(ot::sim::kFixedDt,{});
                D.ScriptKey=EKeys::Enter;
            } else if(D.TestTicks==2) {
                D.BeforeBench=D.Run->save();
                D.BenchSettings=ot::settings::Record{D.Graphics,int(D.HudPref.active)}.encode();
                D.BenchOuter=D.OutputPx;
                D.ScriptKey=EKeys::O;
            } else if(D.TestTicks==3)D.SettingsRow=ot::settings::Measure;
            else if(D.TestTicks==4)RequestShot(TEXT("01_settings.png"));
            else if(D.TestTicks==5)D.ScriptKey=EKeys::Enter;
            else if(D.TestTicks==6)RequestShot(TEXT("02_offer.png"));
            else if(D.TestTicks==7)D.ScriptKey=EKeys::Enter;
            else if(Bench.phase==Phase::Warm && Bench.sampleChoice<0) {
                if(!D.CheckIndex) {
                    RequestShot(TEXT("03_course.png"));
                    D.CheckIndex=1;
                } else D.ScriptKey=EKeys::Escape;
            } else if(Bench.phase==Phase::Invalid && D.SettleFrames==0) {
                RequestShot(TEXT("03_unscored.png"));
                D.BenchFailed=Bench.reason;
                D.SettleFrames=1;
            } else if(Bench.phase==Phase::Invalid)D.ScriptKey=EKeys::Escape;
            else if(D.TestTicks>7 && !Bench.active()) {
                if(D.SettleFrames<2) {RequestShot(TEXT("04_returned.png"));D.SettleFrames=2;}
                else {
                    const auto After=ot::settings::Record{D.Graphics,int(D.HudPref.active)}.encode();
                    const bool Exact=After==D.BenchSettings && D.BeforeBench==D.Run->save() &&
                        D.BenchOuter==D.OutputPx && !IFileManager::Get().FileExists(*D.GraphicsPath());
                    const bool Same=Exact && D.Run->automatic() && D.SettingsOpen && D.PauseOpen &&
                        D.Index==ot::game::ChibaSlot+1 && !D.TestCaptureArmed && !D.Monitor.Installed() &&
                        FMath::IsNearlyEqual(GEngine->GetMaxFPS(),float(D.Graphics.MaxFps),.001f) &&
                        D.Graphics.MaxFps==9 && FMath::IsNearlyEqual(Bench.previousCap,9.f,.001f);
                    const bool Result=Bench.sampleChoice<0?(D.CheckIndex==1 && D.BenchFailed.IsEmpty()):
                        Bench.sampleLength>0?D.BenchFailed.StartsWith(TEXT("短時間")):
                        bool(Bench.passes[Bench.sampleChoice][0]);
                    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"bench_return\",\"identical\":%d,\"case\":%d,\"reason\":\"%s\",\"protected\":%d,\"score_available\":%d}"),
                        int(Same),Bench.sampleChoice,*JsonEscape(D.BenchFailed),int(Bench.protectedStop),int(Bench.board.results[0].has_value())));
                    D.GraphicsSaveRestoreOk=Same;
                    D.FinishTestAndExit(Same && Result?TEXT("menu_bench_report.json"):TEXT("menu_bench_failed_report.json"));
                    return;
                }
            }
            if(Now-D.TestStartSec>320.) {D.FinishTestAndExit(TEXT("menu_bench_timeout_report.json"));return;}
        }
