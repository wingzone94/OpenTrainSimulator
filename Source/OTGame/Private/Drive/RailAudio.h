#pragma once
#include "CoreMinimal.h"
#include "Announcement.h"
struct FStreamableHandle;

class UAudioComponent;
class USoundWave;
class AActor;

// One concurrent motor, one opposing consist and reusable wheel/atmosphere
// layers. All values are estimates for a fictional mix, not equipment specs.
class FOTRailAudio {
public:
    void Init(AActor* Scene);
    void Tick(float Speed,float Power,float Brake,int Family,bool Cabin,bool Wet,bool Tunnel,
              float Doors,int Direction,float Distance,float OtherLength,float OtherSpeed,int OtherTone,
              bool Muted);
    void SetHorn(bool On);
    void NextStop(uint64 Generation,size_t Call,const ot::audio::Sentence* Row,double Distance,
                  bool Moving,bool Audible);
    void StopSpeech();
    int VoiceRequests=0,VoiceReady=0,VoiceStarts=0,VoiceMissing=0;
    bool Speaking() const;
    bool HornRequested() const { return HornOn; }
    void Close();
    int Missing=0;
    int Playing() const;
    float PassGain=0.f;
private:
    enum Layer { Idle, Wheel, Air, Motor, Crawl, DriveTone, Friction, Rain, Pass, Shock, Door, Horn, Announcement, Count };
    enum Clip { Fan, Rail, Wind, DC, Early, Latest, Squeal, Drops, Old, Induction, Modern, Express, Open, Shut,
                CrawlDC, CrawlEarly, CrawlLatest, Brush, Carrier217, Carrier235, HornLoop, Num };
    UAudioComponent* Channels[Count]={};
    // A registered component holds every sound even between changes of train.
    UAudioComponent* Bank[Num]={};
    USoundWave* Sounds[Num]={};
    float PreviousDoors=0.f;
    float Gains[Count]={};
    ot::audio::Announcer Schedule;
    TSharedPtr<FStreamableHandle> Preload;
    bool VoiceResolved=false;
    bool HornOn=false;
    int Dir=0;
    double LastTime=0;
};
