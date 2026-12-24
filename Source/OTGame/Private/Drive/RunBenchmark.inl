    if (D.Benchmark.active()) {
        auto& B=D.Benchmark;
        using Phase=FOTMenuBenchmark::Phase;
        using Course=ot::bench::Course;
        const auto& Option=B.option();
        auto Cap=[](int Fps) {
            if(auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
                C->Set(float(Fps),ECVF_SetByGameSetting);
        };
        auto File=[](const FString& Folder,const TCHAR* Name,const FString& Text) {
            return FFileHelper::SaveStringToFile(Text,*FPaths::Combine(Folder,Name),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        };
        auto WriteBoard=[&](){
            FString Csv=TEXT("mode,aa,output_width,output_height,internal_width,internal_height,baked_only,mean,low,p95,p99,peak,over33,over100,gpu,score,mean_ok,low_ok,p95_ok,p99_ok,stable,visual_mask,eligible,recommended\n");
            for(int j=0;j<ot::bench::Count;++j) {
                const auto& C=ot::bench::Choices[j];
                if(!B.board.results[j])return false;
                const auto& Result=*B.board.results[j];
                const auto& R=Result.median;
                Csv+=FString::Printf(TEXT("%s,%s,%d,%d,%d,%d,%d,%.5f,%.5f,%.6f,%.6f,%.6f,%d,%d,%.5f,%.3f,%d,%d,%d,%d,%d,%d,%d,%d\n"),
                    UTF8_TO_TCHAR(OTQualityModes[C.mode].Label),C.temporal?TEXT("TAAU"):TEXT("TAA"),
                    C.width(),C.height(),C.internal(C.width()),C.internal(C.height()),int(B.baked),
                    R.mean,R.low,R.p95,R.p99,R.peak,R.over33,R.over100,R.gpu,Result.score,int(Result.mean),
                    int(Result.low),int(Result.p95),int(Result.p99),int(Result.stable),int(B.checked[j]),
                    int(B.board.eligible(j)),int(j==B.board.best()));
            }
            return File(B.root,TEXT("results.csv"),Csv);
        };
        auto StopRecording=[&](bool Completed) {
            if(!B.armed)return false;
            B.armed=false;D.TestCaptureArmed=false;
            ot::present::CaptureStats Stats;
            auto Presents=ot::present::StopAndDrain(Stats);
            auto& E=B.evidence;
            E.duration=Now-B.start;
            E.end=B.course.position();
            E.complete=Completed;
            E.resized|=D.Monitor.Mismatch.load();
            E.rendered=D.Frames.Rows.Num();
            E.guardStop|=B.protectedStop;
            E.interrupted|=D.Frames.Omitted>0;
            E.uncapped=FOTMenuBenchmark::effective(Option);
            E.photo|=FScreenshotRequest::IsScreenshotRequested();
            auto Score=ot::bench::evaluate(Option,E,Stats,Presents);
            Cap(18);
            D.Monitor.Watch(0,0);
            WritePresentsCsv(B.folder,Presents);
            FString Receipt=TEXT("complete,valid,prepared,uncapped,photo,guard_stop,resized,interrupted,assets_ready,stall,wall_s,start_m,end_m,frames,inner_x,inner_y,output_x,output_y,backend,hardware,callback,dropped,unpresented,window_samples,hidden,inactive,scale_pct,baked_only,dynamic_shadows\n");
            Receipt+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.6f,%.5f,%.5f,%d,%d,%d,%u,%u,%s,%llu,%llu,%llu,%llu,%u,%u,%u,%u,%d,%d\n"),
                int(E.complete),int(bool(Score)),int(E.prepared),int(E.uncapped),int(E.photo),int(E.guardStop),int(E.resized),
                int(E.interrupted),int(E.assetsReady),int(E.stalled),E.duration,E.start,E.end,E.rendered,E.innerW,E.innerH,
                Stats.lastDrawableWidth,Stats.lastDrawableHeight,*U(Stats.source),
                static_cast<unsigned long long>(Stats.hwTimestampCount),static_cast<unsigned long long>(Stats.callbackTimestampCount),
                static_cast<unsigned long long>(Stats.droppedCount),static_cast<unsigned long long>(Stats.unpresentedCount),
                Stats.windowSamples,Stats.windowHidden,Stats.appInactive,Stats.backingScale100,int(B.baked),int(D.World.DynamicShadows()));
            const bool Written=File(B.folder,TEXT("measurement.csv"),Receipt) && WriteRawCallbacks(B.folder,Stats) &&
                IFileManager::Get().FileSize(*FPaths::Combine(B.folder,TEXT("presents.csv")))>0 &&
                D.Frames.Write(B.folder) && B.saveHealth();
            if(!Score || !Written)return false;
            B.passes[B.index][B.repetition]=Score;
            return true;
        };
        auto ReturnToDriver=[&](Phase After) {
            if(B.armed)StopRecording(false);
            D.Monitor.Close();
            B.course.clear();
            D.World.Cab=B.camera;
            D.World.Traffic.Inspect=B.inspect;
            D.World.TitleCamera=B.title;
            D.World.Quiet=B.quiet;
            D.World.ApplyQuality(B.previous);
            if(auto* MaxFPS=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
                MaxFPS->Set(B.previousCap,ECVF_SetByGameSetting);
            D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
            if(B.output.X>0 && B.output.Y>0 && (D.OutputPx!=B.output || Client->Viewport->GetWindowMode()!=B.window))
                UGameUserSettings::RequestResolutionChange(B.wanted.X>0?B.pane.X:B.output.X,B.wanted.X>0?B.pane.Y:B.output.Y,B.window,false);
            if(B.wanted.X>0)D.WantOutput(B.wanted);
            if(D.Home.active())D.DisplayTrain(Camera);
            else if(D.Run)D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,D.View,D.Gallery,
                                          D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
            B.afterRestore=After;
            B.phase=Phase::Restore;
            B.changed=FPlatformTime::Seconds();
            B.steady=0;
            D.FrameTimes.Reset();D.FrameIndex=0;
            PC->FlushPressedKeys();
            D.LastTime=FPlatformTime::Seconds();
        };
        auto Invalid=[&](const FString& Why,bool Stop=false) {
            B.reason=Why;B.protectedStop=Stop;
            B.board={};
            if(!B.root.IsEmpty())File(B.root,TEXT("invalid.txt"),Why+FString::Printf(
                TEXT("\ncase=%d run=%d last_m=%.3f last_tick=%llu protected=%d\n"),
                B.index,B.repetition+1,B.course.position(),static_cast<unsigned long long>(B.course.tick()),int(Stop)));
            ReturnToDriver(Phase::Invalid);
        };
        auto BeginCase=[&]() {
            B.folder=FPaths::Combine(B.root,FString::Printf(TEXT("%s_%s_%d"),
                B.option().mode==0?TEXT("standard"):B.option().mode==1?TEXT("ultra"):TEXT("prime"),
                B.option().temporal?TEXT("taau"):TEXT("taa"),B.repetition+1));
            if(!IFileManager::Get().MakeDirectory(*B.folder,true) || !B.course.restart()) {
                Invalid(TEXT("コースまたは出力先を準備できません"));return;
            }
            B.log.Reset();B.log.Reserve(640);
            B.phase=Phase::Approach;B.changed=Now;B.start=Now;B.lastFrame=Now;
            B.readyTime=0.;B.steady=0;B.warmFrames=0;
            B.evidence={};B.sampled=false;
            B.frames=0;
            auto Temp=B.option().settings(false);
            Temp.MaxFps=Scripted?9:24;
            D.World.ApplyQuality(Temp);
            // Isolate one variable in an unscored, command-line-only sample.
            // Restoring the operating preset resets all three values.
            if(D.TestMode==TEXT("menubench") && B.sampleChoice>=0 && B.sampleLength>0.) {
                const TCHAR* Args=FCommandLine::Get();
                float Instance=0.f,Mesh=0.f;
                FParse::Value(Args,TEXT("OTInstanceScale="),Instance);
                FParse::Value(Args,TEXT("OTMeshScale="),Mesh);
                const bool BloomOff=FParse::Param(Args,TEXT("OTWithoutBloom"));
                const int Changes=int(Instance>0.f)+int(Mesh>0.f)+int(BloomOff);
                if(Changes>1 || (Instance!=0.f && (Instance<.32f || Instance>1.4f)) ||
                   (Mesh!=0.f && (Mesh<.5f || Mesh>1.5f)) ||
                   !FMath::IsFinite(Instance) || !FMath::IsFinite(Mesh)) {
                    Invalid(TEXT("検証項目を一つだけ指定してください"));return;
                }
                D.World.ApplyDiagnostic(0,Instance,Mesh,BloomOff);
                auto Setting=[](const TCHAR* Key) {
                    const auto* V=IConsoleManager::Get().FindConsoleVariable(Key);
                    return V?V->GetFloat():-1.f;
                };
                const FString Detail=FString::Printf(TEXT("instance_scale,mesh_scale,bloom,variables\n%.4f,%.4f,%.0f,%d\n"),
                    Setting(TEXT("foliage.LODDistanceScale")),Setting(TEXT("r.StaticMeshLODDistanceScale")),
                    Setting(TEXT("r.BloomQuality")),Changes);
                if(!File(B.folder,TEXT("diagnostic.csv"),Detail)) {
                    Invalid(TEXT("検証設定を記録できません"));return;
                }
            }
            const auto Target=FOTMenuBenchmark::outer(B.index);
            if(D.OutputPx!=Target || Client->Viewport->GetWindowMode()!=EWindowMode::Windowed)
                UGameUserSettings::RequestResolutionChange(Target.X,Target.Y,EWindowMode::Windowed,false);
        };
        if(B.phase==Phase::Offer) {
            if(Cancel || SystemKey) {B.phase=Phase::Off;return;}
            if(!Confirm)return;
            B.previous=D.Graphics;
            B.wanted=D.WantedOutput;
            if(const auto Pane=Client->GetWindow())B.pane=FIntPoint(Pane->GetClientSizeInScreen().X,Pane->GetClientSizeInScreen().Y);
            D.FollowWindow(Client);
            B.previousCap=GEngine->GetMaxFPS();
            B.output=D.OutputPx;
            B.window=Client->Viewport->GetWindowMode();
            B.camera=D.World.Cab;
            B.quiet=D.World.Quiet;
            B.inspect=D.World.Traffic.Inspect;
            B.title=D.World.TitleCamera;
            B.baked=D.World.UsesBakedShadows();
            B.root=FPaths::Combine(D.TestMode.IsEmpty()?FPaths::ProjectSavedDir():D.TestOutDir,
                TEXT("Performance"),FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+
                FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(6));
            TArray<uint8> BytesRead;
            if(!FFileHelper::LoadFileToArray(BytesRead,*FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Routes/yokosuka_local.json"))) ||
               !B.course.load(Bytes(BytesRead))) {
                Invalid(TEXT("武蔵小杉発の検証用運行を作成できません"));return;
            }
            if(GIsEditor || D.TestCaptureArmed || D.OutputPx.X<1 || D.OutputPx.Y<1) {
                Invalid(TEXT("この画面では実提示を測定できません"));return;
            }
            if(D.TestMode==TEXT("menubench")) {
                int Choice=-1;
                FParse::Value(FCommandLine::Get(),TEXT("OTBenchChoice="),Choice);
                if(Choice>=0 && Choice<ot::bench::Count) {
                    B.index=B.sampleChoice=Choice;
                    float Sec=0.;
                    FParse::Value(FCommandLine::Get(),TEXT("OTBenchSampleSec="),Sec);
                    B.sampleLength=FMath::Clamp(Sec,0.f,30.f);
                }
            }
            D.World.Audio.StopSpeech();
            D.World.Quiet=true;
            D.World.TitleCamera=false;
            D.World.Traffic.Inspect=-1;
            D.World.Cab={};
            D.World.ApplyEnvironment(EOTTimeOfDay::Day,EOTWeather::Clear);
            D.Monitor.Open();
            BeginCase();
            return;
        }
        if(B.phase==Phase::Restore) {
            // KeepOutput waits while a measurement is open.
            if(B.wanted.X>0 && Now-B.changed>.6 && D.OutputPx!=B.wanted)if(auto* Scene=Client->GetGameViewport())Scene->SetViewportSize(B.wanted.X,B.wanted.Y);
            if(D.OutputPx==B.output && Client->Viewport->GetWindowMode()==B.window &&
               FMath::IsNearlyEqual(GEngine->GetMaxFPS(),B.previousCap,.01f))++B.steady;
            else B.steady=0;
            if(B.steady>=2 || Now-B.changed>5.) {
                if(B.steady<2) {
                    B.afterRestore=Phase::Invalid;
                    B.reason=TEXT("元の出力サイズまたは上限への復帰を確認できませんでした");
                    B.board={};
                }
                B.phase=B.afterRestore;
                if(B.phase==Phase::Review && !WriteBoard()) {
                    B.phase=Phase::Invalid;
                    B.board={};B.reason=TEXT("測定表を保存できません");
                }
                D.LastTime=FPlatformTime::Seconds();
            }
            return;
        }
        if(B.phase==Phase::Invalid) {
            if(Cancel || Confirm || SystemKey){B.phase=Phase::Off;D.LastTime=Now;}
            return;
        }
        if(B.result()) {
            if(B.phase==Phase::Visual) {
                if(Cancel){B.phase=Phase::Review;return;}
                if(Up())B.question=(B.question+4)%5;
                if(Down())B.question=(B.question+1)%5;
                if(Confirm || Left() || Right()) {
                    B.checked[B.row]^=uint8(1u<<B.question);
                    B.board.quality[B.row]=B.checked[B.row]==31;
                    if(B.board.quality[B.row])B.phase=Phase::Review;
                    else if(Confirm)B.question=(B.question+1)%5;
                    if(!WriteBoard())B.reason=TEXT("確認表の保存に失敗しました");
                }
                return;
            }
            if(Cancel || SystemKey) {B.phase=Phase::Off;D.LastTime=Now;return;}
            if(Up())B.row=(B.row+ot::bench::Count-1)%ot::bench::Count;
            if(Down())B.row=(B.row+1)%ot::bench::Count;
            if((Press(EKeys::Q) || Press(EKeys::Gamepad_FaceButton_Top)) && B.board.measured(B.row)) {
                B.phase=Phase::Visual;B.question=0;return;
            }
            if(Confirm && B.board.eligible(B.row)) {
                auto Proposed=ot::bench::Choices[B.row].settings(false);
                if(!D.WriteSettings(Proposed,int(D.HudPref.active))) {
                    B.reason=TEXT("設定を保存できません。現在の設定を保持しました");return;
                }
                D.Graphics=Proposed;D.DraftGraphics=Proposed;
                D.World.ApplyQuality(D.Graphics);
                D.ApplyResolution();
                D.Status=TEXT("選択した測定構成を保存しました");
                B.phase=Phase::Off;
                D.LastTime=FPlatformTime::Seconds();
            }
            return;
        }
        if(Cancel || SystemKey) {
            ReturnToDriver(Phase::Off);
            return;
        }
#include "MeasureCourse.inl"
        return;
    }
