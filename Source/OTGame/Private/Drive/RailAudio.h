#pragma once
#include "CoreMinimal.h"
#include "Announcement.h"
#include "EquipmentMix.h"
#include "TrainWeather.h"
struct FStreamableHandle;

class FAudioDevice;
class UAudioComponent;
class USoundWave;
class AActor;

// One concurrent motor, one opposing consist and reusable wheel/atmosphere
// layers. All values are estimates for a fictional mix, not equipment specs.
class FOTRailAudio {
public:
    void Init(AActor* Scene);
    bool OpenOfflineTest(FAudioDevice* Device);
    int OfflineDecoded=0;
    void Tick(float Speed,float Power,float Brake,const ot::audio::Mechanical& Motion,bool Cabin,EOTWeather Weather,float Rumble,bool Tunnel,
              float Doors,int Direction,float Distance,float OtherLength,float OtherSpeed,int OtherTone,
              bool Muted);
    void SetHorn(bool On);
    void NextStop(uint64 Generation,size_t Call,const ot::audio::Sentence* Row,double Distance,
                  double Length,int Mode,bool Moving,bool Audible);
    void StopSpeech();
    int VoiceRequests=0,VoiceReady=0,VoiceStarts=0,VoiceMissing=0;
    bool Speaking() const;
    bool HornRequested() const { return HornOn; }
    void Close();
    int Missing=0;
    int Playing() const;
    float PassGain=0.f;
private:
    bool DecodeOffline(USoundWave* Wave);
    bool NeedOfflineDecoder=false;
    enum Layer { Idle, Wheel, Air, Motor, Crawl, DriveTone, Friction, Rain, Pass, Shock, Door, Horn, Announcement, Pump, Curve, Reverb, ImpactA, ImpactB, Pressure, Thunder, Count };
    enum Clip { Fan, Rail, Wind, DC, Early, Latest, Squeal, Drops, Old, Induction, Modern, Express, Open, Shut,
                CrawlDC, CrawlEarly, CrawlLatest, Brush, Carrier217, Carrier235, HornLoop, Compressor, Flange, TunnelBed, Points, Release, Num };
    UAudioComponent* Channels[Count]={};
    // A registered component holds every sound even between changes of train.
    UAudioComponent* Bank[Num]={};
    USoundWave* Sounds[Num]={};
    ot::audio::Equipment Hardware;
    int ImpactIndex=0;
    float PreviousDoors=0.f;
    float Gains[Count]={};
    struct FSpeechCue {
        ot::audio::Announcer Schedule;
        TSharedPtr<FStreamableHandle> Pending;
        bool Resolved=false;
    };
    FSpeechCue SpeechQueue[2];
    bool HornOn=false;
    int Dir=0;
    double LastTime=0;
};
