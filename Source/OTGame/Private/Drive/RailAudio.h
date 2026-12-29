#pragma once
#include "CoreMinimal.h"
#include "Announcement.h"
#include "EquipmentMix.h"
#include "TrainWeather.h"
struct FStreamableHandle;

namespace ot::game { struct UnoCoupling; }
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
    // The next Tick rings or stops the bell. It follows mute and pause.
    void SetAts(bool Alarm) { AtsOn=Alarm; }
    void AtsConfirmed() { AtsAnswer=true; }
    bool DoorWarning=false; // set before Tick, shortly before the doors shut
    // One-shot sounds of this frame for a controller. Drained by the game.
    struct FTouch {
        enum EKind { Play, Release, Knock } Kind;
        FString Clip;
        float Gain=1.f,Pitch=1.f;
    };
    TArray<FTouch> Touch;
    void StockPreview(int Row,int DoorAction,bool HornKey,bool Muted);
    int HornStarts=0,Opens=0,Shuts=0;
    int LinkPlays=0;
    void EndCoupling();
    void CouplingTick(const ot::game::UnoCoupling& Link,uint64 Session,float Power,float Brake,bool Contact,bool Muted);
    void NextStop(uint64 Generation,size_t Call,const ot::audio::ServiceTalk* Service,
                  const ot::audio::StationTalk* Row,bool Terminal,double Distance,
                  double Length,int Mode,bool Moving,bool Audible,bool Solo,bool Shortened,bool CutHere,int Variant);
    void StopSpeech();
    // Speed limits have their own channel; an announcement goes on below them.
    void ReadLimit(const std::vector<std::string>& Names,bool After=false); // After: once the present words end
    void LimitTick(bool Muted);
    // The incident talk: every clip of the exchange, the one due now with its
    // number, and whether the exchange goes on. Announcements wait for its end.
    void RadioTick(const std::vector<std::string>& Names,const std::string& Clip,int Number,bool Talking,bool Paused,bool Muted);
    int RadioStarts=0,RadioMissing=0;
    int LimitReads=0;
    int VoiceRequests=0,VoiceReady=0,VoiceStarts=0,VoiceMissing=0;
    bool Speaking() const;
    bool HornRequested() const { return HornOn; }
    void Close();
    int Missing=0;
    int Playing() const;
    int TractionVoice() const;
    uint32 TractionMade(bool Heard) const;
    float PassGain=0.f;
private:
    void SetStock(int Row);
    void PlayDoor(bool IsOpening,float Pitch,float Level);
    int DoorChime() const;
    void Feel(FTouch::EKind Kind,const USoundWave* Wave,float Gain,float Pitch);
    bool AtsOn=false,AtsAnswer=false,ChimeWarned=false;
    bool DecodeOffline(USoundWave* Wave);
    int StockRow=-1;
    UAudioComponent* StockBank[3]={};
    bool NeedOfflineDecoder=false;
    enum Layer { Idle, Wheel, Air, Motor, Crawl, DriveTone, Friction, Rain, Pass, Shock, Door, Horn, Announcement, Pump, Curve, Reverb, ImpactA, ImpactB, Pressure, Thunder, Latch, Rebound, Ats, Chime, Lock, Traction, LimitVoice, RadioVoice, Count };
    enum Clip { Fan, Rail, Wind, DC, Early, Latest, Squeal, Drops, Old, Induction, Modern, Express, Open, Shut,
                CrawlDC, CrawlEarly, CrawlLatest, Brush, Carrier217, Carrier235, HornLoop, Compressor, Flange, TunnelBed, Points, Release,
                AtsBell, AtsAnswered, ChimeEast, ChimeMetro, ChimeWest, ChimeNew, ChimeTriple, ChimeTokyu, ChimeCentral, DoorLatch, DoorBuzzer, Num };
    UAudioComponent* Channels[Count]={};
    // A registered component holds every sound even between changes of train.
    UAudioComponent* Bank[Num]={};
    USoundWave* Sounds[Num]={};
    ot::audio::Equipment Hardware;
    class UOTMotorWave* MotorTone=nullptr; // kept alive by its component
    int LinkKey=-1;
    bool LinkStruck=false;
    int ImpactIndex=0;
    float PreviousDoors=0.f;
    float Gains[Count]={};
    struct FSpeechCue {
        ot::audio::Announcer Schedule;
        TSharedPtr<FStreamableHandle> Pending;
        TArray<FSoftObjectPath> Clips;
        bool Resolved=false,Ready=false;
    };
    FSpeechCue SpeechQueue[2];
    // Sentences still to come. The handle of the cue keeps them loaded.
    TArray<class USoundWave*> SpeechLeft;
    float SpeechGain=.85f;
    TArray<FSoftObjectPath> LimitClips;
    TSharedPtr<FStreamableHandle> LimitPending;
    int LimitAt=0;
    TArray<FSoftObjectPath> RadioClips;
    TSharedPtr<FStreamableHandle> RadioPending;
    int RadioNumber=0;
    bool RadioBusy=false;
    bool HornOn=false;
    int Dir=0;
    double LastTime=0;
};
