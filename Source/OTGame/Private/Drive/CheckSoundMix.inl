// Capture the master submix of a driving session, never a microphone or a
// hardware stream. UE 4.27 -DeterministicAudio selects NonRealtimeAudioRenderer.
// This probe is isolated from the performance and real-time driving paths.
if(D.TestMode==TEXT("soundmix")){
    FAudioDevice* MixDevice=GEngine?GEngine->GetMainAudioDeviceRaw():nullptr;
    IConsoleVariable* MixKind=IConsoleManager::Get().FindConsoleVariable(TEXT("au.IsUsingAudioMixer"));
    if(!FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")) || !MixDevice || !MixDevice->IsNonRealtime() || !MixKind || MixKind->GetInt()!=2){
        D.World.Quiet=true;
        D.FinishTestAndExit(TEXT("soundmix_device_failed_report.json"));return;
    }
    int SlotMix=52,ModeMix=0;
    FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),SlotMix);
    FParse::Value(FCommandLine::Get(),TEXT("OTVoice="),ModeMix);
    if(D.TestTicks==1){
        if(SlotMix<0 || SlotMix>ot::game::expansion::Last || ModeMix<0 || ModeMix>3 ||
           !D.Switch(SlotMix) || !D.Run->setAutomatic(true)){
            D.FinishTestAndExit(TEXT("soundmix_start_failed_report.json"));return;
        }
        D.View=0;D.HideHud=true;D.AnnouncementMode=ModeMix;D.World.AnnouncementMode=ModeMix;
        D.World.Quiet=false;
        D.CheckIndex=0;D.PassIndex=D.World.Audio.VoiceStarts;D.SettleFrames=0;
        if(!D.World.Audio.OpenOfflineTest(MixDevice)){
            D.FinishTestAndExit(TEXT("soundmix_codec_failed_report.json"));return;
        }
        D.TestStartSec=Now;
        D.MixBeginSec=MixDevice->GetAudioTime();
        D.MixElapsedTicks=0;
        MixDevice->StartRecording(nullptr,22.f);
    }
    // UE4.27's non-realtime device snapshots its own render delta on
    // initialization. The throttled viewport clock can be several times slower.
    const double AudioAt=MixDevice->GetAudioTime()-D.MixBeginSec;
    if(!FMath::IsFinite(AudioAt) || AudioAt<0. || Now-D.TestStartSec>210.){
        D.FinishTestAndExit(TEXT("soundmix_clock_failed_report.json"));return;
    }
    const auto& MixState=D.Run->state();
    const auto& MixSnap=MixState.currentSnapshot();
    const auto& MixCalls=MixState.service().calls;
    if(MixCalls.size()<2){
        D.FinishTestAndExit(TEXT("soundmix_schedule_failed_report.json"));return;
    }
    const double FirstRun=MixState.resolvedPath().cumulativeM[size_t(MixCalls[1].vertex)];
    const double BeforeArrival=ot::audio::approachAt(FirstRun)-49.;
    // Skip only the centre of the section. Keep both actual PA triggers and
    // the braking interval, allowing the sound waves to stream in normally.
    const int RenderedTicks=FMath::RoundToInt(float(AudioAt*60.));
    const int Ordinary=FMath::Clamp(RenderedTicks-D.MixElapsedTicks,0,15);
    D.MixElapsedTicks=RenderedTicks;
    const bool MoveUp=AudioAt>=.7 && MixSnap.pathM<7.;
    const bool MoveOn=AudioAt>=7.3 && MixSnap.pathM<BeforeArrival;
    const int Steps=MoveUp?1400:MoveOn?2500:Ordinary;
    const double ToM=MoveUp?7.:MoveOn?FMath::Min(BeforeArrival,MixSnap.pathM+390.):FirstRun-4.;
    if(AudioAt>=.7 && (AudioAt<7.3 || D.CheckIndex<2)){
        for(int n=0;n<Steps && MixSnap.pathM<ToM;++n){
            if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || MixSnap.phase==ot::sim::RunPhase::Failed){
                D.FinishTestAndExit(TEXT("soundmix_run_failed_report.json"));return;
            }
        }
    }
    if(AudioAt>=7.3 && MixSnap.pathM>=BeforeArrival && D.CheckIndex==0){
        D.CheckIndex=1;D.WarmupSec=AudioAt;
    }
    if(D.CheckIndex==1 && AudioAt-D.WarmupSec>=9.5)D.CheckIndex=2;
    // Leave a silent tail for checking the mute operation.
    D.World.Quiet=D.CheckIndex==2;
    D.LastThrottle=float(D.Run->controls().throttle);
    D.LastBrake=float(D.Run->controls().brake);
    D.World.UpdateOfflineAudio(MixState,D.Generation,D.LastThrottle,D.LastBrake);
    auto& AudioMix=D.World.Audio;
    D.MaxPathRecorded=FMath::Max(D.MaxPathRecorded,MixSnap.pathM);
    if(AudioMix.VoiceStarts>D.PassIndex+D.SettleFrames || D.TestTicks==1 || D.TestTicks%5==0){
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"mix_tick\",\"s\":%.4f,\"m\":%.3f,\"channels\":%d,\"starts\":%d,\"talk\":%d,\"mute\":%d,\"elapsed\":%.4f,\"master\":%.4f,\"app\":%.4f}"),
            AudioAt,MixSnap.pathM,AudioMix.Playing(),AudioMix.VoiceStarts-D.PassIndex,int(AudioMix.Speaking()),int(D.World.Quiet),Now-D.TestStartSec,MixDevice->GetMasterVolume(),FApp::GetVolumeMultiplier()));
        D.SettleFrames=AudioMix.VoiceStarts-D.PassIndex;
    }
    if((D.CheckIndex==2 && AudioAt-D.WarmupSec>=11.) || AudioAt>27.){
        float MixChannels=0.f,MixRate=0.f;
        auto& Samples=MixDevice->StopRecording(nullptr,MixChannels,MixRate);
        bool Written=false;
        if(Samples.Num()>0 && Samples.Num()<12000000){
            const auto FloatFile=FPaths::Combine(D.TestOutDir,TEXT("master.f32"));
            TUniquePtr<FArchive> OutMix(IFileManager::Get().CreateFileWriter(*FloatFile));
            if(OutMix){
                OutMix->Serialize(Samples.GetData(),int64(Samples.Num())*int64(sizeof(float)));
                Written=OutMix->Close() && !OutMix->IsError();
            }
        }
        const int ExpectedStarts=ModeMix==3?0:2;
        float MixPeak=0.f;
        for(float Value:Samples)MixPeak=FMath::Max(MixPeak,FMath::Abs(Value));
        const bool MixPass=D.CheckIndex==2 && Written && MixChannels>=1 && MixRate>0 && !AudioMix.Missing &&
                    MixPeak>1.e-5f && Samples.Num()>=13.f*MixRate*MixChannels &&
                    !AudioMix.VoiceMissing && AudioMix.VoiceStarts-D.PassIndex==ExpectedStarts;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"soundmix\",\"service\":\"%s\",\"slot\":%d,\"voice\":%d,\"samples\":%d,\"channels\":%d,\"hz\":%d,\"starts\":%d,\"clock_s\":%.4f,\"render_peak\":%.6f,\"offline_decoded\":%d,\"nullrhi\":%d,\"render\":%d,\"valid\":%d}"),
            UTF8_TO_TCHAR(MixState.service().id.c_str()),SlotMix,ModeMix,Samples.Num(),int(MixChannels),int(MixRate),AudioMix.VoiceStarts-D.PassIndex,AudioAt,MixPeak,AudioMix.OfflineDecoded,int(GUsingNullRHI),int(FApp::CanEverRender()),int(MixPass)));
        D.FinishTestAndExit(MixPass?TEXT("soundmix_report.json"):TEXT("soundmix_failed_report.json"));
    }
    return;
}
