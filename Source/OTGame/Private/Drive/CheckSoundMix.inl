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
    int SlotMix=52,ModeMix=0,LinkPair=-1;
    FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),SlotMix);
    FParse::Value(FCommandLine::Get(),TEXT("OTVoice="),ModeMix);
    FParse::Value(FCommandLine::Get(),TEXT("OTLinkPair="),LinkPair);
    if(D.TestTicks==1){
        const auto* Job=ot::game::expansion::atSlot(SlotMix);
        using Exercise=ot::game::UnoCoupling;
        if(LinkPair>=0 && (LinkPair>=Exercise::total || ModeMix!=3 || !Job ||
           (LinkPair<Exercise::combinations?Job->model!=Exercise::types[LinkPair/3]:
                Exercise::task(Job->id)!=LinkPair-Exercise::combinations))){
            D.FinishTestAndExit(TEXT("soundmix_pair_failed_report.json"));return;
        }
        if(SlotMix<0 || SlotMix>ot::game::expansion::LastTrial || ModeMix<0 || ModeMix>3 ||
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
    if(!FMath::IsFinite(AudioAt) || AudioAt<0. || Now-D.TestStartSec>480.){
        D.FinishTestAndExit(TEXT("soundmix_clock_failed_report.json"));return;
    }
    const auto& MixState=D.Run->state();
    auto& AudioMix=D.World.Audio;
    auto FinishMix=[&](){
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
        // A successful Play call or a single loud clip cannot certify an
        // entire fleet. Validate the middle of every scheduled 400 ms block.
        int TestBank=-1,VerifiedClips=0;
        const bool SeriesTest=FParse::Value(FCommandLine::Get(),TEXT("OTListenGroup="),TestBank);
        if(SeriesTest && Written && MixChannels>=1 && MixRate>0){
            for(int Block=0;Block<39;++Block){
                const int A=int((Block*.4+.18)*MixRate)*int(MixChannels);
                const int B=int((Block*.4+.38)*MixRate)*int(MixChannels);
                if(A>=B || B>Samples.Num())break;
                double Sum=0.;
                for(int i=A;i<B;++i)Sum+=double(Samples[i])*Samples[i];
                if(Sum>(B-A)*1.e-10)++VerifiedClips;
            }
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"stock_check\",\"group\":%d,\"audible\":%d}"),TestBank,VerifiedClips));
        }
        const bool MixPass=(!SeriesTest || VerifiedClips==39) && D.CheckIndex==2 && (LinkPair<0 || AudioMix.LinkPlays==1) && Written && MixChannels>=1 && MixRate>0 && !AudioMix.Missing &&
                    MixPeak>1.e-5f && Samples.Num()>=(LinkPair>=0?12.1f:13.f)*MixRate*MixChannels &&
                    !AudioMix.VoiceMissing && AudioMix.VoiceStarts-D.PassIndex==ExpectedStarts;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"soundmix\",\"service\":\"%s\",\"slot\":%d,\"voice\":%d,\"pair\":%d,\"samples\":%d,\"channels\":%d,\"hz\":%d,\"starts\":%d,\"clock_s\":%.4f,\"render_peak\":%.6f,\"link_plays\":%d,\"offline_decoded\":%d,\"nullrhi\":%d,\"render\":%d,\"valid\":%d}"),
            UTF8_TO_TCHAR(MixState.service().id.c_str()),SlotMix,ModeMix,LinkPair,Samples.Num(),int(MixChannels),int(MixRate),AudioMix.VoiceStarts-D.PassIndex,AudioAt,MixPeak,AudioMix.LinkPlays,AudioMix.OfflineDecoded,int(GUsingNullRHI),int(FApp::CanEverRender()),int(MixPass)));
        D.FinishTestAndExit(MixPass?TEXT("soundmix_report.json"):TEXT("soundmix_failed_report.json"));
    };
    int BankGroup=-1;
    if(FParse::Value(FCommandLine::Get(),TEXT("OTListenGroup="),BankGroup)){
        // Short real UE mixer takes. The test reads back each segment, not
        // merely the existence of the source files or the call to Play().
        constexpr int Size=13;
        constexpr int Rows=int(std::size(ot::audio::soundList));
        const int First=BankGroup*Size;
        if(BankGroup<0 || BankGroup>=Rows/Size || ModeMix!=3 || LinkPair!=-1){
            D.FinishTestAndExit(TEXT("soundmix_group_failed_report.json"));return;
        }
        const int Block=int(AudioAt/.4);
        if(Block<Size*3 && Block>=D.MixElapsedTicks){
            D.MixElapsedTicks=Block+1;
            const int Row=First+Block/3;
            AudioMix.StockPreview(-1,0,false,true);
            AudioMix.StockPreview(Row,Block%3==0?1:Block%3==1?-1:0,Block%3==2,false);
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"stock_sound\",\"s\":%.5f,\"row\":%d,\"part\":%d,\"key\":\"%s\"}"),
                AudioAt,Row,Block%3,UTF8_TO_TCHAR(ot::audio::soundList[Row].mesh)));
        }
        if(Block>=Size*3){
            AudioMix.StockPreview(-1,0,false,true);
            if(AudioAt>Size*1.2+.42){
                if(AudioMix.Opens==Size && AudioMix.Shuts==Size && AudioMix.HornStarts==Size &&
                   !AudioMix.HornRequested())D.CheckIndex=2;
                FinishMix();
            }
        }
        return;
    }
    int RadioKind=-1;
    if(FParse::Value(FCommandLine::Get(),TEXT("OTRadioKind="),RadioKind)){
        // The talk of one stop with its captions, through the game's own
        // radio channel. Nothing else sounds, so each line can be measured.
        static ot::incident::Captions Talk;
        if(D.TestTicks==1){
            Talk=ot::incident::Captions();
            Talk.begin(ot::audio::radioTalk(RadioKind,ot::audio::RadioStage::Hold,"yokohama",600.),1.,"横浜");
        }
        const auto* Cue=Talk.cue(AudioAt);
        const int Before=AudioMix.RadioStarts;
        AudioMix.RadioTick(Talk.clips(),Cue?Cue->clip:std::string(),Cue?Cue->number:0,Talk.talking(AudioAt),false,false);
        if(AudioMix.RadioStarts!=Before)D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"radio_sound\",\"s\":%.4f,\"clip\":\"%s\"}"),
            AudioAt,UTF8_TO_TCHAR(Cue->clip.c_str())));
        if(AudioAt>2. && !Talk.talking(AudioAt-1.)){
            const int Lines=int(Talk.clips().size());
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"radio_talk\",\"kind\":%d,\"clips\":%d,\"starts\":%d,\"missing\":%d}"),
                RadioKind,Lines,AudioMix.RadioStarts,AudioMix.RadioMissing));
            if(Lines>0 && AudioMix.RadioStarts==Lines && !AudioMix.RadioMissing)D.CheckIndex=2;
            FinishMix();
        }
        else if(AudioAt>150.)FinishMix();
        return;
    }
    if(LinkPair>=0){
#include "CheckLinkMix.inl"
    }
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
    // The departure announcement has several sentences. Let it finish first.
    const bool DepartureTalk=D.CheckIndex==0 && AudioMix.Speaking() && AudioAt<44.;
    const bool MoveUp=AudioAt>=.7 && MixSnap.pathM<7.;
    const bool MoveOn=AudioAt>=7.3 && MixSnap.pathM<BeforeArrival && !DepartureTalk;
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
    // Give a long first departure clip time to finish before checking the mute tail.
    // Keep the two-start assertion and the hard failure limit in FinishMix.
    if(D.CheckIndex==1 && AudioAt-D.WarmupSec>=9.5 &&
       (ModeMix==3 || AudioMix.VoiceStarts-D.PassIndex>=2 || AudioAt-D.WarmupSec>=24.))D.CheckIndex=2;
    // Leave a silent tail for checking the mute operation.
    D.World.Quiet=D.CheckIndex==2;
    D.LastThrottle=float(D.Run->controls().throttle);
    D.LastBrake=float(D.Run->controls().brake);
    D.World.UpdateOfflineAudio(MixState,D.Generation,D.LastThrottle,D.LastBrake);
    D.MaxPathRecorded=FMath::Max(D.MaxPathRecorded,MixSnap.pathM);
    if(AudioMix.VoiceStarts>D.PassIndex+D.SettleFrames || D.TestTicks==1 || D.TestTicks%5==0){
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"mix_tick\",\"s\":%.4f,\"m\":%.3f,\"channels\":%d,\"starts\":%d,\"talk\":%d,\"mute\":%d,\"elapsed\":%.4f,\"master\":%.4f,\"app\":%.4f}"),
            AudioAt,MixSnap.pathM,AudioMix.Playing(),AudioMix.VoiceStarts-D.PassIndex,int(AudioMix.Speaking()),int(D.World.Quiet),Now-D.TestStartSec,MixDevice->GetMasterVolume(),FApp::GetVolumeMultiplier()));
        D.SettleFrames=AudioMix.VoiceStarts-D.PassIndex;
    }
    if((D.CheckIndex==2 && AudioAt-D.WarmupSec>=11.) || AudioAt>62.)FinishMix();
    return;
}
