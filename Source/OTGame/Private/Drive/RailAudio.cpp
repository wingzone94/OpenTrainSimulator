#include "RailAudio.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "TractionMix.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "GameFramework/Actor.h"

void FOTRailAudio::Init(AActor* Scene) {
    const TCHAR* Names[]={
        TEXT("Idle"),TEXT("Wheel"),TEXT("Air"),TEXT("Run113"),TEXT("RunE217"),TEXT("RunE235"),
        TEXT("Brake"),TEXT("Rain"),TEXT("PassDc"),TEXT("PassInduction"),TEXT("PassModern"),
        TEXT("PassExpress"),TEXT("OnceOpen"),TEXT("OnceClose"),
        TEXT("Crawl113"),TEXT("CrawlE217"),TEXT("CrawlE235"),
        TEXT("Drive113"),TEXT("DriveE217"),TEXT("DriveE235"),TEXT("Horn")};
    static_assert(UE_ARRAY_COUNT(Names)==Num,"sound bank");
    auto Make=[&](){
        auto* C=NewObject<UAudioComponent>(Scene);
        C->SetupAttachment(Scene->GetRootComponent());
        C->bAutoActivate=false;C->bAutoDestroy=false;
        C->bAllowSpatialization=false;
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
}

bool FOTRailAudio::Speaking() const {
    return Channels[Announcement] && Channels[Announcement]->IsPlaying();
}
void FOTRailAudio::StopSpeech() {
    if(Speaking())Channels[Announcement]->Stop();
}
void FOTRailAudio::NextStop(uint64 Generation,size_t Call,const ot::audio::Sentence* Row,
                            double Distance,bool Moving,bool Audible) {
    auto* C=Channels[Announcement];
    if(!C)return;
    if(Schedule.select(Generation,Call,Row,Distance)) {
        StopSpeech();
        C->SetSound(nullptr);
        if(Preload)Preload->CancelHandle();
        Preload.Reset();
        VoiceResolved=false;
        if(Row && Schedule.pending()) {
            ++VoiceRequests;
            const FString Asset=UTF8_TO_TCHAR(Row->asset);
            const FSoftObjectPath Path(FString::Printf(TEXT("/Game/OT/Audio/S_OT_%s.S_OT_%s"),*Asset,*Asset));
            Preload=UAssetManager::GetStreamableManager().RequestAsyncLoad(Path);
            if(!Preload)++VoiceMissing;
        }
    }
    if(Preload && !VoiceResolved && Preload->HasLoadCompleted()) {
        VoiceResolved=true;
        if(auto* Wave=Cast<USoundWave>(Preload->GetLoadedAsset())) {
            C->SetSound(Wave);++VoiceReady;
        } else ++VoiceMissing;
    }
    if(!Audible)StopSpeech();
    if(Schedule.take(Distance,Moving,Audible,VoiceResolved && C->Sound!=nullptr)) {
        ++VoiceStarts;
        C->SetVolumeMultiplier(.83f);
        C->Play();
    }
}

void FOTRailAudio::SetHorn(bool On) {
    auto* C=Channels[Horn];
    if (!C || !Sounds[HornLoop] || HornOn==On) return;
    HornOn=On;
    if (!On) { C->FadeOut(.075f,0.f); return; }
    C->Stop();
    C->SetSound(Sounds[HornLoop]);
    C->SetVolumeMultiplier(.30f);
    C->FadeIn(.032f,1.f);
}

int FOTRailAudio::Playing() const {
    int N=0;
    for (const auto* Chan:Channels) if (Chan && Chan->IsPlaying()) ++N;
    return N;
}
void FOTRailAudio::Tick(float V,float Power,float Brake,int Family,bool Cabin,bool Wet,bool Tunnel,
                        float Doors,int Direction,float Distance,float OtherLength,float OtherSpeed,int OtherTone,
                        bool Muted) {
    if (!Channels[0])return;
    const auto Now=FPlatformTime::Seconds();
    const float Dt=FMath::Clamp(float(Now-LastTime),.001f,.116f);
    LastTime=Now;
    const float Running=FMath::Clamp(V/25.f,0.f,1.275f);
    const float Motion=FMath::Clamp(V/1.2f,0.f,1.f);
    const float Level=Cabin?.68f:1.f;
    const float Echo=Tunnel?1.224f:1.f;
    const bool Speech=Speaking();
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
    Loop(Idle,Fan,Cabin?.092f:.039f,.976f);
    Loop(Wheel,Rail,Motion*(.069f+.421f*FMath::Sqrt(Running))*Echo*Level,Running);
    Loop(Air,Wind,.217f*Running*Running*Level,.63f+.447f*Running);
    const int Series=FMath::Clamp(Family,0,2);
    const auto Bands=ot::audio::mix(Series,V,Power,Brake,Cabin,Tunnel);
    Loop(Motor,DC+Series,Bands.runGain,Bands.runRate);
    Loop(Crawl,CrawlDC+Series,Bands.crawlGain,Bands.crawlRate);
    Loop(DriveTone,Brush+Series,Bands.driveGain,Bands.driveRate,21.f);
    Loop(Friction,Squeal,Motion*Brake*(.27f-.122f*Running),.802f+.228f*Running);
    Loop(Rain,Drops,Wet?.136f:0.f,1.f);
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
    else if (NewDir!=0 && NewDir!=Dir && Sounds[NewDir>0?Open:Shut]) {
        DoorChan->Stop();
        DoorChan->SetSound(Sounds[NewDir>0?Open:Shut]);
        DoorChan->SetVolumeMultiplier(Cabin?.317f:.471f);
        DoorChan->Play();
    }
    if (NewDir)Dir=NewDir;
    PreviousDoors=Doors;
}
void FOTRailAudio::Close() {
    if(Preload)Preload->CancelHandle();
    Preload.Reset();
    for (auto*& C:Channels) {if(C) C->Stop();C=nullptr;}
    for (auto*& C:Bank) C=nullptr;
    for (auto*& S:Sounds) S=nullptr;
}
