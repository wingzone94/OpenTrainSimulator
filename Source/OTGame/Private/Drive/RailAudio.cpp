#include "RailAudio.h"
#include "Misc/App.h"
#include "MotorWave.h"
#include "UnoCoupling.h"
#include "LinkSound.h"
#include "FleetSound.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "TractionMix.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "GameFramework/Actor.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#if PLATFORM_MAC
#include "Interfaces/IAudioFormat.h"
#include "VorbisAudioInfo.h"
#endif

// Mac's UE4.27 CoreAudio mixer implements the Vorbis decoder. Its optional
// NonRealtimeAudioRenderer can lack that factory, leaving a native buffer
// with no PCM. Feed only this isolated device from the exact cooked wave.
// No new assets, no volume override and no PCM work on the playback path.
bool FOTRailAudio::DecodeOffline(USoundWave* Wave) {
    if (!Wave) return false;
    if (!NeedOfflineDecoder) return true;
    // A newly requested wave can still have the device's PostLoad precache
    // command in flight. Let that command finish before installing decoded
    // PCM, otherwise a late DTYPE_Native transition can strand InProgress.
    // Never fence the real-time device or touch its precache state.
    if(Wave->GetPrecacheState()==ESoundWavePrecacheState::InProgress){
        FAudioCommandFence Fence;
        Fence.BeginFence();Fence.Wait();
    }
    if(Wave->ResourceID || Wave->RawPCMData)return Wave->GetPrecacheState()==ESoundWavePrecacheState::Done;
#if PLATFORM_MAC && WITH_OGGVORBIS
    static const FName Codec(TEXT("OGG"));
    if(Wave->IsStreaming(nullptr) || Wave->AudioDecompressor || !Wave->HasCompressedData(Codec) ||
       !Wave->InitAudioResource(Codec) || !Wave->ResourceData || Wave->ResourceSize<=0)return false;
    FVorbisAudioInfo Reader;
    FSoundQualityInfo Info{};
    if(!Reader.ReadCompressedInfo(Wave->ResourceData,uint32(Wave->ResourceSize),&Info) ||
       Info.NumChannels!=uint32(Wave->NumChannels) || Info.NumChannels!=2 || Info.SampleRate<8000 ||
       !Info.SampleDataSize || Info.SampleDataSize>8u*1024u*1024u || (Info.SampleDataSize%4)!=0)return false;
    auto* PCM=static_cast<uint8*>(FMemory::Malloc(Info.SampleDataSize));
    Reader.ExpandFile(PCM,&Info);
    Wave->RawPCMDataSize=int32(Info.SampleDataSize);
    Wave->RawPCMData=PCM;
    Wave->DecompressionType=DTYPE_Native;
    Wave->SetPrecacheState(ESoundWavePrecacheState::Done);
    ++OfflineDecoded;
    return true;
#else
    return false;
#endif
}
bool FOTRailAudio::OpenOfflineTest(FAudioDevice* Device) {
    if(!Device || !Device->IsNonRealtime() || !Sounds[Fan])return false;
    NeedOfflineDecoder=!Device->HasCompressedAudioInfoClass(Sounds[Fan]);
    for(auto* ClipWave:Sounds)if(!DecodeOffline(ClipWave))return false;
    return true;
}

void FOTRailAudio::Init(AActor* Scene) {
    const TCHAR* Names[]={
        TEXT("Idle"),TEXT("Wheel"),TEXT("Air"),TEXT("Run113"),TEXT("RunE217"),TEXT("RunE235"),
        TEXT("Brake"),TEXT("Rain"),TEXT("PassDc"),TEXT("PassInduction"),TEXT("PassModern"),
        TEXT("PassExpress"),TEXT("OnceOpen"),TEXT("OnceClose"),
        TEXT("Crawl113"),TEXT("CrawlE217"),TEXT("CrawlE235"),
        TEXT("Drive113"),TEXT("DriveE217"),TEXT("DriveE235"),TEXT("Horn"),
        TEXT("MechPump"),TEXT("MechFlange"),TEXT("MechTunnel"),TEXT("MechOncePoint"),TEXT("MechOnceRelease"),
        TEXT("AtsBell"),TEXT("OnceAtsConfirm"),TEXT("OnceDoor_ChimeEast"),TEXT("OnceDoor_ChimeMetro"),TEXT("OnceDoor_ChimeWest"),
        TEXT("OnceDoor_ChimeNew"),TEXT("OnceDoor_ChimeTriple"),TEXT("OnceDoor_ChimeTokyu"),TEXT("OnceDoor_ChimeCentral"),
        TEXT("OnceDoor_Latch"),TEXT("OnceDoor_Buzzer")};
    static_assert(UE_ARRAY_COUNT(Names)==Num,"sound bank");
    auto Make=[&](){
        auto* C=NewObject<UAudioComponent>(Scene);
        C->SetupAttachment(Scene->GetRootComponent());
        C->bAutoActivate=false;C->bAutoDestroy=false;
        C->bAllowSpatialization=false;
        C->bIsUISound=true; // 2D cab mix. Simulation pause and mute are applied in Tick.
        C->SetVolumeMultiplier(.001f);
        C->RegisterComponent();
        return C;
    };
    for (int Index=0;Index<Num;++Index) {
        const auto Path=FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),Names[Index],Names[Index]);
        Sounds[Index]=LoadObject<USoundWave>(nullptr,*Path);
        if (!Sounds[Index]) ++Missing;
        Bank[Index]=Make();
        Bank[Index]->SetSound(Sounds[Index]);
    }
    for (auto& Chan:Channels) Chan=Make();
    for (auto& Holder:StockBank) Holder=Make();
    MotorTone=NewObject<UOTMotorWave>(Scene);
    Channels[Traction]->SetSound(MotorTone);
}

bool FOTRailAudio::Speaking() const {
    return Channels[Announcement] && Channels[Announcement]->IsPlaying();
}
void FOTRailAudio::StopSpeech() {
    SpeechLeft.Reset();
    if(Speaking())Channels[Announcement]->Stop();
}
void FOTRailAudio::ReadLimit(const std::vector<std::string>& Names,bool After) {
    if(!After || !LimitPending){
        if(auto* C=Channels[LimitVoice])C->Stop();
        LimitClips.Reset();LimitAt=0;
    }
    for(const auto& Name:Names) {
        const FString Asset=UTF8_TO_TCHAR(Name.c_str());
        LimitClips.Add(FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),*Asset,*Asset)));
    }
    LimitPending=UAssetManager::GetStreamableManager().RequestAsyncLoad(LimitClips);
    if(!LimitPending)++VoiceMissing;
}
void FOTRailAudio::RadioTick(const std::vector<std::string>& Names,const std::string& Clip,int Number,
                             bool Talking,bool Paused,bool Muted) {
    auto* C=Channels[RadioVoice];
    if(!C)return;
    RadioBusy=Talking && !Muted;
    const auto PathOf=[](const std::string& Name) {
        const FString Asset=UTF8_TO_TCHAR(Name.c_str());
        return FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),*Asset,*Asset));
    };
    if(Muted || Names.empty()) {
        if(C->IsPlaying())C->Stop();
        C->SetPaused(false);
        if(Number)RadioNumber=Number; // a sentence begun in silence stays silent
        if(Names.empty()){RadioClips.Reset();RadioPending.Reset();}
        return;
    }
    TArray<FSoftObjectPath> Wanted;
    for(const auto& Name:Names)Wanted.Add(PathOf(Name));
    if(Wanted!=RadioClips) {
        RadioClips=MoveTemp(Wanted);
        RadioPending=UAssetManager::GetStreamableManager().RequestAsyncLoad(RadioClips);
        SpeechLeft.Reset(); // the present announcement ends with its sentence
    }
    C->SetPaused(Paused);
    if(Paused || !Number || Number==RadioNumber || !RadioPending || !RadioPending->HasLoadCompleted())return;
    RadioNumber=Number;
    auto* Wave=Cast<USoundWave>(PathOf(Clip).ResolveObject());
    if(!Wave || (NeedOfflineDecoder && !DecodeOffline(Wave))){++RadioMissing;return;}
    Wave->bLooping=false;
    C->Stop();C->SetSound(Wave);C->SetVolumeMultiplier(.48f);C->Play();
    ++RadioStarts;
}
void FOTRailAudio::LimitTick(bool Muted) {
    auto* C=Channels[LimitVoice];
    if(!C)return;
    if(Muted) {
        if(C->IsPlaying())C->Stop();
        LimitAt=0;LimitClips.Reset();LimitPending.Reset();
    } else if(LimitPending && LimitPending->HasLoadCompleted() && !C->IsPlaying() && (LimitAt || !RadioBusy)) {
        USoundWave* Wave=LimitAt<LimitClips.Num()?Cast<USoundWave>(LimitClips[LimitAt].ResolveObject()):nullptr;
        if(Wave && NeedOfflineDecoder && !DecodeOffline(Wave))Wave=nullptr;
        if(Wave) {
            if(!LimitAt)++LimitReads;
            Wave->bLooping=false;
            C->SetSound(Wave);C->SetVolumeMultiplier(.92f);C->Play();
            ++LimitAt;
        } else {
            if(LimitAt<LimitClips.Num())++VoiceMissing;
            C->SetSound(nullptr);LimitClips.Reset();LimitPending.Reset();LimitAt=0;
        }
    }
    if(Speaking())Channels[Announcement]->SetVolumeMultiplier(SpeechGain*(C->IsPlaying() || RadioBusy?.35f:1.f));
}
void FOTRailAudio::NextStop(uint64 Generation,size_t Call,const ot::audio::ServiceTalk* Service,
                            const ot::audio::StationTalk* Row,bool Terminal,
                            double Distance,double Length,int Mode,bool Moving,bool Audible,bool Solo,bool Shortened,bool CutHere,int Variant) {
    auto* C=Channels[Announcement];
    if(!C)return;
    if(!Audible)StopSpeech();
    if(SpeechLeft.Num() && !C->IsPlaying()) {
        C->SetSound(SpeechLeft[0]);
        SpeechLeft.RemoveAt(0);
        C->SetVolumeMultiplier(SpeechGain);
        C->Play();
    }
    for(int Stage=0;Stage<2;++Stage) {
        auto& Cue=SpeechQueue[Stage];
        const bool Near=Stage==1;
        const double Trigger=Near?(CutHere?std::max(6.,Length-std::min(840.,Length*.65)):ot::audio::approachAt(Length)):12.;
        const double Latest=Near?Length-(CutHere?2.:45.):std::clamp(ot::audio::approachAt(Length)-120.,70.,230.);
        const auto* Entry=Near && !CutHere && Length<285.?nullptr:Row;
        if(Cue.Schedule.select(Generation*4+uint64(Shortened)*2+uint64(CutHere),Call,Entry,Near && CutHere && Distance<Latest?std::min(Distance,Trigger-.01):Distance,Mode,Trigger,Latest)){
            if(!Near){StopSpeech();C->SetSound(nullptr);}
            if(Cue.Pending)Cue.Pending->CancelHandle();
            Cue.Pending.Reset();
            Cue.Clips.Reset();
            Cue.Resolved=Cue.Ready=false;
            if(Entry && Cue.Schedule.pending())
                for(const auto& Name:ot::audio::talk(Service,Entry,Call,Terminal,Near,Length,Mode,Solo,Shortened,CutHere,Variant)) {
                    const FString Asset=UTF8_TO_TCHAR(Name.c_str());
                    Cue.Clips.Add(FSoftObjectPath(FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),*Asset,*Asset)));
                }
            if(Cue.Clips.Num()) {
                ++VoiceRequests;
                Cue.Pending=UAssetManager::GetStreamableManager().RequestAsyncLoad(Cue.Clips);
                if(!Cue.Pending)++VoiceMissing;
            }
        }
        // Each handle retains its sentences until both cues are retired at a
        // leg boundary. An old asynchronous completion has no callback.
        if(!Cue.Schedule.pending())continue;
        if(Cue.Pending && !Cue.Resolved && Cue.Pending->HasLoadCompleted()){
            Cue.Resolved=true;
            Cue.Ready=true;
            for(const auto& Path:Cue.Clips) {
                auto* Wave=Cast<USoundWave>(Path.ResolveObject());
                if(!Wave || (NeedOfflineDecoder && !DecodeOffline(Wave)))Cue.Ready=false;
                // A sentence plays once. A looping one would hold up the rest.
                else Wave->bLooping=false;
            }
            if(Cue.Ready)++VoiceReady;
            else {++VoiceMissing;Cue.Pending.Reset();}
        }
        // The arrival replaces whatever is left of a long departure call.
        if(Near && Cue.Ready && Distance>=Trigger)SpeechLeft.Reset();
        if(Cue.Schedule.take(Distance,Moving,Audible,Cue.Ready && !C->IsPlaying() && !RadioBusy)) {
            ++VoiceStarts;
            SpeechLeft.Reset();
            for(const auto& Path:Cue.Clips)if(auto* Wave=Cast<USoundWave>(Path.ResolveObject()))SpeechLeft.Add(Wave);
            SpeechGain=Near?.87f:.85f;
            if(SpeechLeft.Num()) {
                C->SetSound(SpeechLeft[0]);
                SpeechLeft.RemoveAt(0);
                C->SetVolumeMultiplier(SpeechGain);
                C->Play();
            }
        }
    }
}

void FOTRailAudio::SetStock(int Row){
    if(Row<0 || Row>=int(std::size(ot::audio::soundList)) || Row==StockRow || !Channels[Door])return;
    SetHorn(false);
    Channels[Door]->Stop();
    StockRow=Row;
    const auto& RowInfo=ot::audio::soundList[Row];
    const FString Doors=UTF8_TO_TCHAR(RowInfo.door),Bell=UTF8_TO_TCHAR(RowInfo.horn);
    const FString Names[]={TEXT("FleetFXOnceOpen")+Doors,TEXT("FleetFXOnceShut")+Doors,TEXT("FleetFXHorn")+Bell};
    const Clip Initial[]={Open,Shut,HornLoop};
    for(int i=0;i<3;++i){
        USoundWave* Wave=Sounds[Initial[i]];
        if((i==2?Bell:Doors)!=TEXT("Classic")){
            const auto Name=FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),*Names[i],*Names[i]);
            Wave=LoadObject<USoundWave>(nullptr,*Name);
        }
        if(!Wave || bool(Wave->bLooping)!=(i==2) || !DecodeOffline(Wave)){++Missing;Wave=nullptr;}
        StockBank[i]->SetSound(Wave);
    }
}
void FOTRailAudio::Feel(FTouch::EKind Kind,const USoundWave* Wave,float Gain,float Pitch) {
    if(Touch.Num()>=16 || (Kind!=FTouch::Knock && !Wave))return;
    FTouch Item;
    Item.Kind=Kind;Item.Gain=Gain;Item.Pitch=Pitch;
    if(Wave)Item.Clip=Wave->GetName().RightChop(5); // S_OT_
    Touch.Add(MoveTemp(Item));
}
// Stock with a chime over the doors. Older cars have the air and panels only.
int FOTRailAudio::DoorChime() const {
    if(StockRow<0)return -1;
    switch(ot::audio::doorBell(ot::audio::soundList[StockRow].door)){
    case ot::audio::DoorBell::East:return ChimeEast;
    case ot::audio::DoorBell::New:return ChimeNew;
    case ot::audio::DoorBell::Metro:return ChimeMetro;
    case ot::audio::DoorBell::Triple:return ChimeTriple;
    case ot::audio::DoorBell::Tokyu:return ChimeTokyu;
    case ot::audio::DoorBell::West:return ChimeWest;
    case ot::audio::DoorBell::Central:return ChimeCentral;
    default:return -1;
    }
}
void FOTRailAudio::SetHorn(bool On) {
    auto* C=Channels[Horn];
    if(!C || HornOn==On)return;
    if(!On){HornOn=false;Feel(FTouch::Release,C->Sound?Cast<USoundWave>(C->Sound):nullptr,0.f,1.f);C->FadeOut(.075f,0.f);return;}
    auto* Sound=StockRow>=0?StockBank[2]->Sound:Sounds[HornLoop];
    if(!Sound)return;
    C->Stop();
    C->SetSound(Sound);
    C->SetPitchMultiplier(StockRow>=0?ot::audio::soundList[StockRow].pitch:1.f);
    C->SetVolumeMultiplier(.30f);
    C->FadeIn(.032f,1.f);
    HornOn=true;++HornStarts;
    Feel(FTouch::Play,Cast<USoundWave>(Sound),.8f,StockRow>=0?ot::audio::soundList[StockRow].pitch:1.f);
}
void FOTRailAudio::PlayDoor(bool IsOpening,float Pitch,float Level){
    auto* C=Channels[Door];
    if(!C || StockRow<0)return;
    auto* Sound=StockBank[IsOpening?0:1]->Sound;
    if(!Sound)return;
    C->Stop();C->SetSound(Sound);C->SetPitchMultiplier(Pitch);
    C->SetVolumeMultiplier(Level);C->Play();
    Feel(FTouch::Play,Cast<USoundWave>(Sound),.7f,Pitch);
    if(IsOpening)++Opens;else ++Shuts;
}
void FOTRailAudio::StockPreview(int Row,int DoorAction,bool HornKey,bool Muted){
    if(Row<0 || Muted){
        SetHorn(false);
        for(auto Id:{Door,Chime})if(Channels[Id])Channels[Id]->Stop();
        return;
    }
    SetStock(Row);
    if(Row!=StockRow)return;
    SetHorn(HornKey);
    if(DoorAction){
        PlayDoor(DoorAction>0,ot::audio::soundList[Row].pitch,.44f);
        // The chime of the class as well, as it is heard at a platform.
        if(const int Bell=DoorChime();Bell>=0 && Sounds[Bell] && Channels[Chime]){
            auto* C=Channels[Chime];
            C->Stop();C->SetSound(Sounds[Bell]);C->SetPitchMultiplier(1.f);C->SetVolumeMultiplier(.30f);C->Play();
        }
    }
}

uint32 FOTRailAudio::TractionMade(bool Heard) const {
    return !MotorTone?0u:Heard?MotorTone->Synth.heard.load():MotorTone->Synth.made.load();
}
int FOTRailAudio::TractionVoice() const {
    return MotorTone && Channels[Traction] && Channels[Traction]->IsPlaying()?MotorTone->Synth.voice.load():-1;
}
int FOTRailAudio::Playing() const {
    int N=0;
    for (const auto* Chan:Channels) if (Chan && Chan->IsPlaying()) ++N;
    return N;
}
void FOTRailAudio::Tick(float V,float Power,float Brake,const ot::audio::Mechanical& Context,bool Cabin,EOTWeather Weather,float Rumble,bool Tunnel,
                        float Doors,int Direction,float Distance,float OtherLength,float OtherSpeed,int OtherTone,
                        bool Muted) {
    if (!Channels[0])return;
    // An offline film runs on its own fixed clock, not on the wall clock.
    const auto Now=FApp::UseFixedTimeStep()?FApp::GetCurrentTime():FPlatformTime::Seconds();
    const float Dt=FMath::Clamp(float(Now-LastTime),.001f,.116f);
    LastTime=Now;
    const float Running=FMath::Clamp(V/25.f,0.f,1.275f);
    const float Motion=FMath::Clamp(V/1.2f,0.f,1.f);
    const float Level=Cabin?.68f:1.f;
    const float Echo=Tunnel?1.224f:1.f;
    const bool Speech=Speaking() || (Channels[RadioVoice] && Channels[RadioVoice]->IsPlaying() && !Muted);
    auto Loop=[&](Layer L,int Id,float Volume,float Pitch,float Smooth=13.f) {
        auto* C=Channels[L];
        if (!Sounds[Id]) return;
        if (Muted) { if(C->IsPlaying()) C->Stop(); Gains[L]=0;return; }
        // Short attack during the recorded lead-in, slower release. Keep the
        // driver horn and door sounds on independent channels.
        if(Speech){Volume*=.337f;Smooth=39.f;}
        const float Gain=FMath::Lerp(Gains[L],Volume,1.f-FMath::Exp(-Smooth*Dt));
        Gains[L]=Gain;
        if (Gain<.0008f && Volume<.0008f) {if(C->IsPlaying()) C->Stop();return;}
        if (C->Sound!=Sounds[Id]) {C->Stop();C->SetSound(Sounds[Id]);}
        C->SetPitchMultiplier(FMath::Clamp(Pitch,.225f,2.1f));
        C->SetVolumeMultiplier(Gain);
        if (!C->IsPlaying()) C->Play();
    };
    if(!Muted)SetStock(ot::audio::driverSound(Context.stock));
    const auto& SoundProfile=ot::audio::voice(Context.stock);
    const auto Cues=Hardware.step(Context,V,Brake,Tunnel,Muted);
    if(Cues.reset){
        for(auto Id:{ImpactA,ImpactB,Pressure,Door,Chime,Lock})
            if(Channels[Id]->IsPlaying())Channels[Id]->Stop();
        Dir=0;PreviousDoors=Doors;ChimeWarned=DoorWarning;
    }
    auto PlayMoment=[&](Layer Index,Clip Cue,float Gain,float Pitch){
        if(!Sounds[Cue] || Muted)return;
        auto* Component=Channels[Index];
        Component->Stop();
        Component->SetSound(Sounds[Cue]);
        Component->SetPitchMultiplier(Pitch);
        Component->SetVolumeMultiplier(Gain*(Speech?.36f:1.f));
        Component->Play();
    };
    if(Cues.vent)PlayMoment(Pressure,Release,Cabin?.209f:.39f,SoundProfile.squeal);
    if(Cues.strikes>0){
        ImpactIndex=1-ImpactIndex;
        const float Hit=(.154f+.34f*FMath::Min(1.f,Running))*Level*(Cues.strikes>1?1.14f:1.f);
        PlayMoment(ImpactIndex?ImpactA:ImpactB,Points,Hit,.82f+.223f*Running);
        Feel(FTouch::Knock,nullptr,.35f+.5f*FMath::Min(1.f,Running),1.f);
    }
    // The bell is not lowered under an announcement.
    Loop(Ats,AtsBell,AtsOn?(Speech?1.f:.337f):0.f,1.f,60.f);
    if(AtsAnswer && !Muted){
        PlayMoment(Chime,AtsAnswered,.36f,1.f);
        Feel(FTouch::Play,Sounds[AtsAnswered],.55f,1.f);
    }
    AtsAnswer=false;
    Loop(Pump,Compressor,Cues.pump*Level,SoundProfile.fan,7.f);
    Loop(Curve,Flange,Cues.curve*Level*Echo,.934f+.126f*Running,8.f);
    Loop(Reverb,TunnelBed,Cues.tunnel*Level,.76f+.439f*Running,Tunnel?9.f:5.f);
    Loop(Idle,Fan,Cabin?.092f:.039f,.976f*SoundProfile.fan);
    Loop(Wheel,Rail,Motion*(.069f+.421f*FMath::Sqrt(Running))*Echo*Level,Running);
    // Gusts are heard at a stand as well. A tunnel shuts them out.
    const float Blow=Tunnel?0.f:ot::weather::gust(Weather,double(Context.tick)/60.)*(Cabin?.105f:.19f);
    Loop(Air,Wind,FMath::Max(.217f*Running*Running,Blow)*Level,FMath::Max(.63f+.447f*Running,.58f+1.1f*Blow));
    const int Series=SoundProfile.family;
    auto Bands=ot::audio::tuned(SoundProfile,V,Power,Brake,Cabin,Tunnel);
    const int Tone=ot::audio::motorVoice(Context.stock);
    if(MotorTone && Tone>=0){
        // Measured lines replace the shared loops of this family.
        Bands.runGain=Bands.crawlGain=Bands.driveGain=0.f;
        auto& Synth=MotorTone->Synth;
        // The oldest cars brake with air alone. The others also use their motors.
        const float Regen=ot::audio::airOnly(Context.stock)?0.f:Brake*FMath::Clamp((V-1.6f)/1.4f,0.f,1.f);
        Synth.voice=Tone;
        Synth.kmh=V*3.6f;
        Synth.torque=FMath::Clamp(FMath::Max(Power,Regen),0.f,1.f);
        Synth.cabin=Cabin;
        Synth.level=Muted?0.f:(Cabin?.74f:1.f)*(Tunnel?1.12f:1.f)*(Speech?.42f:1.f)*.8f;
        auto* C=Channels[Traction];
        if(Muted){if(C->IsPlaying())C->Stop();}
        else{
            C->SetVolumeMultiplier(1.f);
            if(!C->IsPlaying())C->Play();
        }
    }
    Loop(Motor,DC+Series,Bands.runGain,Bands.runRate);
    Loop(Crawl,CrawlDC+Series,Bands.crawlGain,Bands.crawlRate);
    Loop(DriveTone,Brush+Series,Bands.driveGain,Bands.driveRate,21.f);
    Loop(Friction,Squeal,Motion*Brake*(.27f-.122f*Running),(.802f+.228f*Running)*SoundProfile.squeal);
    const auto& Sky=ot::weather::get(Weather);
    Loop(Rain,Drops,Tunnel?0.f:Sky.rainGain,Weather==EOTWeather::Thunderstorm || Sky.drops>90?1.12f:1.f);
    // Re-pitch the existing broadband ambience under a separate delayed
    // envelope. Nothing is decoded or allocated on a lightning event.
    Loop(Thunder,TunnelBed,Tunnel?0.f:Rumble*.33f*Level,.39f+.084f*Rumble,12.f);
    const float Along=FMath::Clamp(-Distance,0.f,OtherLength);
    const float Nearest=Distance+Along;
    const float Radius=Direction==1?4.f:8.f;
    const float Range=FMath::Sqrt(Nearest*Nearest+Radius*Radius);
    const float Relative=FMath::Abs(V+OtherSpeed);
    const float Rate=Relative*Nearest/Range;
    const float Doppler=343.f/FMath::Clamp(343.f-Rate,249.f,433.f);
    const float Wake=Direction && Relative>.05f?FMath::Min(1.f,6.5f/Range):0.f;
    PassGain=Wake*(Cabin?.574f:.766f)*(1.f-.14f*FMath::Cos(Along*.31415926f));
    Loop(Pass,Old+FMath::Clamp(OtherTone,0,3),PassGain,Relative/40.f*Doppler,36.f);
    const float EndPressure=FMath::Min(FMath::Abs(Distance),FMath::Abs(Distance+OtherLength));
    Loop(Shock,Wind,.385f*Wake*FMath::Exp(-.022f*EndPressure*EndPressure),.843f*Doppler,33.f);
    const int NewDir=Doors>PreviousDoors+.0001f?1:Doors<PreviousDoors-.0001f?-1:0;
    auto* DoorChan=Channels[Door];
    if (Muted) {if(DoorChan->IsPlaying())DoorChan->Stop();}
    else if(NewDir && NewDir!=Dir)
        PlayDoor(NewDir>0,SoundProfile.door,(Cabin?.58f:.72f)*(Speech?.52f:1.f));
    auto DoorMoment=[&](Layer Index,int Cue,float Gain,float Hand){
        PlayMoment(Index,Clip(Cue),Gain,1.f);
        if(!Muted)Feel(FTouch::Play,Sounds[Cue],Hand,1.f);
    };
    const int Bell=DoorChime();
    const bool OpensNow=NewDir>0 && Dir!=1,Warns=DoorWarning && !ChimeWarned && Doors>.5f;
    if(Bell>=0 && (OpensNow || Warns))DoorMoment(Chime,Bell,Cabin?.30f:.42f,.45f);
    ChimeWarned=DoorWarning;
    if(PreviousDoors>0.f && Doors<=0.f) {
        DoorMoment(Lock,DoorLatch,Cabin?.52f:.6f,.8f);
        // Bell code from the guard: every door is shut.
        if(Cabin && V<.05f)DoorMoment(Chime,DoorBuzzer,.27f,.6f);
    }
    if (NewDir)Dir=NewDir;
    PreviousDoors=Doors;
}
void FOTRailAudio::EndCoupling(){
    if(LinkKey<0)return;
    for(auto Id:{Latch,Rebound}){
        if(auto* C=Channels[Id]){
            C->Stop();C->SetSound(nullptr);
        }
    }
    LinkKey=-1;LinkStruck=false;
}
void FOTRailAudio::CouplingTick(const ot::game::UnoCoupling& Link,uint64 Session,float Power,float Brake,bool Contact,bool Muted) {
    using Effect=ot::game::LinkSound;
    ot::audio::Mechanical Data{};
    Data.stock=ot::game::expansion::Drivers[Link.movingModel()==ot::game::UnoCoupling::Banker?ot::game::UnoCoupling::g115:Link.movingModel()].series;
    Data.session=Session;Data.tick=Link.motion.ticks;Data.m=8.-Link.motion.metres();
    const bool Silent=Muted || Link.paused() || Link.selecting();
    Tick(Link.ended()?0.f:float(Link.motion.kmh()/3.6),Power,Brake,Data,false,EOTWeather::Clear,0.f,
         false,0.f,0,0.f,0.f,0.f,0,Silent);
    if(!Channels[Latch] || !Channels[Rebound])return;
    // Hold only two short non-looping waves, on registered components. Fetch
    // them at selection/ready, before the first power notch or contact.
    const int Key=Link.movingModel()*ot::game::expansion::StockCount+Link.waitingModel();
    if(LinkKey!=Key){
        EndCoupling();LinkKey=Key;
        for(auto Id:{Latch,Rebound}){
            const auto Cue=Effect::cue(Link,Id==Rebound);
            const FString Name=UTF8_TO_TCHAR(Cue.c_str());
            const FString Path=FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),*Name,*Name);
            auto* Sound=LoadObject<USoundWave>(nullptr,*Path);
            if(!Sound || Sound->bLooping || !DecodeOffline(Sound)){++Missing;continue;}
            Channels[Id]->SetSound(Sound);
        }
    }
    if(Silent || !Link.ended()){
        if(LinkStruck)for(auto Id:{Latch,Rebound})Channels[Id]->Stop();
        LinkStruck=false;
    }
    if(!LinkStruck && Effect::contact(Link,Contact,Muted)){
        auto* C=Channels[Link.motion.failed()?Rebound:Latch];
        if(!C->Sound)return;
        C->SetPitchMultiplier(Effect::rate(Link.motion));
        C->SetVolumeMultiplier(Effect::gain(Link.motion));
        C->Play();
        LinkStruck=true;
        ++LinkPlays;
    }
}
void FOTRailAudio::Close() {
    EndCoupling();
    SpeechLeft.Reset();
    LimitClips.Reset();LimitPending.Reset();LimitAt=0;
    RadioClips.Reset();RadioPending.Reset();RadioNumber=0;RadioBusy=false;
    for(auto& Cue:SpeechQueue) {
        if(Cue.Pending)Cue.Pending->CancelHandle();
        Cue.Pending.Reset();
    }
    for (auto*& C:Channels) {if(C) C->Stop();C=nullptr;}
    for (auto*& C:Bank) C=nullptr;
    for (auto*& C:StockBank) C=nullptr;
    MotorTone=nullptr;
    StockRow=-1;HornOn=AtsOn=AtsAnswer=false;
    Touch.Reset();
    for (auto*& S:Sounds) S=nullptr;
}
