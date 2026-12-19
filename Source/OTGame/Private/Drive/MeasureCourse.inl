        // Never score an unsafe run, a covered window, a capture with photos
        // or a changed render target. Keep these as raw diagnostics only.
        if(!B.driving())return;
        if(Now-B.lastFrame>=2. || !B.poll(Now) || D.Monitor.Thermal>1) {
            Invalid(TEXT("保護停止   負荷とOS応答を確認してください"),true);return;
        }
        B.lastFrame=Now;
        if(!Client->Viewport->HasFocus() && (!Scripted || B.sampleChoice>=0)) {
            Invalid(TEXT("測定中にフォーカスが外れました"));return;
        }
        auto Paint=[&](){
            auto* Run=B.course.session();
            D.World.Update(Camera,Run->state(),Run->pack().get(),D.Generation+1,0,-1,-.75f,1730.f);
        };
        auto Missing=[&](){
            return D.World.Fleet.Missing+D.World.Traffic.Missing+D.World.FastLine.Missing+
                D.World.CityLine.Missing+D.World.CrossLine.Missing+D.World.CommuterLine.Missing;
        };
        const auto Target=FOTMenuBenchmark::outer(B.index);
        const auto Internal=FOTMenuBenchmark::inner(B.index);
        if(B.phase==Phase::Approach) {
            if(Now-B.changed>30.) {Invalid(TEXT("出力先または列車の準備がタイムアウトしました"));return;}
            const auto State=B.course.seek(5400);
            if(State==Course::Step::Failed){Invalid(TEXT("武蔵小杉の出発位置を確定できません"));return;}
            if(State==Course::Step::Ready && B.sampled && D.OutputPx==Target) {
                Paint();
                B.phase=Phase::Warm;B.changed=Now;
                B.frames=D.Monitor.SampleCount.load();
                B.missing=Missing();
            }
            return;
        }
        if(B.phase==Phase::Warm) {
            if(Now-B.changed>16.) {Invalid(TEXT("内部描画サイズ、車両またはシェーダーの準備が終わりません"));return;}
            Paint();
            const bool Fast=D.World.FastLine.PrepareFamily(ot::traffic::N700A);
            const bool Local=D.World.CityLine.PrepareFamily(ot::traffic::Sotetsu);
            const bool Crossing=D.World.CrossLine.PrepareFamily(ot::traffic::N700S);
            if(!Fast || !Local || !Crossing || D.World.AssetWaits || Missing() ||
               D.OutputPx!=Target || D.Monitor.Inner()!=Internal || D.Monitor.SampleCount.load()<=B.frames ||
               FShaderPipelineCache::NumPrecompilesRemaining() || FScreenshotRequest::IsScreenshotRequested()) {
                B.warmFrames=0;B.readyTime=0.;
                return;
            }
            if(!B.readyTime){B.readyTime=Now;Cap(0);return;}
            if(++B.warmFrames<24 || Now-B.readyTime<1.25)return;
            if(!FOTMenuBenchmark::effective(Option)) {Invalid(TEXT("フレーム上限または描画方式を確認できません"));return;}
            FlushRenderingCommands();
            D.Monitor.ConsumeGC();
            D.Monitor.Watch(Internal.X,Internal.Y);
            D.Frames.Begin(D.World.TileSwapCount());
            B.evidence.prepared=true;
            B.evidence.assetsReady=true;
            B.evidence.start=B.course.position();
            B.evidence.innerW=Internal.X;B.evidence.innerH=Internal.Y;
            B.log.Reset();B.sensors=0;
            D.TestCaptureArmed=ot::present::StartCapture();
            if(!D.TestCaptureArmed){Invalid(TEXT("実提示時刻を取得できません"));return;}
            B.armed=true;
            B.start=FPlatformTime::Seconds();
            B.lastFrame=B.start;
            B.phase=Phase::Measure;
            ot::present::UpdateContext(B.course.position(),D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            return;
        }
        if(B.phase==Phase::Measure) {
            auto& E=B.evidence;
            if(D.OutputPx!=Target || D.Monitor.Inner()!=Internal ||
               D.Monitor.Mismatch.load() || Client->Viewport->GetWindowMode()!=EWindowMode::Windowed) {
                E.resized=true;Invalid(TEXT("測定中にウィンドウまたは内部解像度が変わりました"));return;
            }
            if(FScreenshotRequest::IsScreenshotRequested()) {
                E.photo=true;Invalid(TEXT("撮影と採点は別々の走行で行ってください"));return;
            }
            if(Now-B.start>2.5 && ot::present::PresentedCount()<2) {
                Invalid(TEXT("実提示の記録が不足しています"));return;
            }
            const auto State=B.course.advance(Now-B.start-E.duration);
            E.duration=Now-B.start;
            if(State==Course::Step::Failed || E.duration>244.){Invalid(TEXT("走行を完了できませんでした"));return;}
            Paint();
            if(Missing()!=B.missing || D.World.AssetWaits)E.assetsReady=false;
            if(Elapsed>.1 || D.World.LastTileSwapMs()>100.)E.stalled=true;
            D.RecordFrame(E.duration,B.course.position());
            ot::present::UpdateContext(B.course.position(),D.LastGtMs,D.LastRtMs,D.LastGpuMs);
            if(B.sampleLength>0. && E.duration>=B.sampleLength) {
                Invalid(TEXT("短時間の確認走行   採点対象外"));return;
            }
            if(State!=Course::Step::Arrived)return;
            if(!StopRecording(true)) {Invalid(TEXT("提示、表示領域または読込記録が不完全でした"));return;}
            if(B.sampleChoice>=0) {
                ReturnToDriver(Phase::Off);
                return;
            }
            if(++B.repetition<ot::bench::Repeats) {BeginCase();return;}
            B.board.results[B.index]=ot::bench::summarize(Option.fps(),B.passes[B.index]);
            if(!B.board.results[B.index]) {Invalid(TEXT("有効な3走行分の比較結果がありません"));return;}
            if(B.index+1<ot::bench::Count) {
                ++B.index;B.repetition=0;
                BeginCase();return;
            }
            ReturnToDriver(Phase::Review);
        }
