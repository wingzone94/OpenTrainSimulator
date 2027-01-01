#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

// Traction sound built from lines: the pitch of every audible tone against
// speed. The numbers in MotorVoices.inl were read off spectrograms of public
// videos of the real trains. No recording is stored or played. Speeds follow
// from the pitch of the rotor and an assumed gear ratio, so they are estimates.
namespace ot::audio {
struct TonePoint { float kmh,hz,level; };           // level: 0..1, linear
struct ToneLine { int first,count; bool rotor; };   // rotor: still heard while coasting
struct MotorVoice { const char* name; int first,count; bool direct; float gain; };
#include "MotorVoices.inl"

inline constexpr int VoiceCount=int(sizeof(motorVoices)/sizeof(*motorVoices));
constexpr bool sameName(const char* a,const char* b){while(*a && *a==*b){++a;++b;}return *a==*b;}
constexpr int motorVoice(const char* name){
    for(int i=0;i<VoiceCount;++i)if(sameName(motorVoices[i].name,name))return i;
    return -1;
}
// Six-cylinder underfloor diesel with a torque converter. Computed from the
// firing order and engine speed alone, not measured from a recording.
inline constexpr int DieselVoice=VoiceCount;
inline float dieselRpm(float kmh,float power){
    if(power<.04f)return 640.f;
    const float slip=1180.f+640.f*power+6.f*std::min(kmh,45.f);
    // The converter locks at 45 km/h and engine speed follows the wheels.
    return kmh<45.f?std::min(1980.f,slip):std::clamp(1210.f+15.6f*(kmh-45.f),900.f,2050.f);
}
constexpr int motorVoice(data::TrainSeries s){
    using T=data::TrainSeries;
    switch(s){
    case T::Series113:case T::Series413:case T::Series475:case T::Series415_800:case T::Series113_Okayama:return motorVoice("R113");
    case T::Series115_Okayama:case T::Series115_Shinano:case T::Series115_Nagano:case T::Series115_Shonan:return motorVoice("R115");
    case T::Series485:case T::Series489:case T::SeriesEF81_24:case T::Series189:return motorVoice("R189");
    case T::SeriesE217:return motorVoice("E217");
    case T::SeriesE235_1000:return motorVoice("E235");
    case T::SeriesE233_7000:return motorVoice("E2337");
    case T::SeriesE233_5000:case T::SeriesE233_1000:case T::SeriesE233_6000:return motorVoice("E233");
    case T::Sotetsu12000:return motorVoice("S12000");
    case T::Sotetsu20000:return motorVoice("S20000");
    case T::Series521_Hokuriku:case T::Series521:return motorVoice("R521");
    case T::Tokyu3020:return motorVoice("T3020");
    case T::Tokyu5050_4000:return motorVoice("T5050");
    case T::Tokyu3000:case T::Tokyu3000Renewal:return motorVoice("T3000");
    case T::Tokyu5080:return motorVoice("T5080");
    case T::Series313_3000:return motorVoice("R313");
    case T::Series211_5000:return motorVoice("R211");
    case T::Series315_3000:return motorVoice("R315");
    case T::Series205_Keiyo:case T::Series205_Musashino:case T::Series205_Yokohama:return motorVoice("R205");
    case T::Series223_5000:case T::Series223_0:return motorVoice("R223");
    case T::Series227_500:case T::Series227_500_L:return motorVoice("R227");
    case T::SeriesE131_0:return motorVoice("E131");
    case T::SeriesSR1:return motorVoice("SR1");
    case T::SeriesET127:return motorVoice("E127");
    // No recording study of their own yet: the nearest relative speaks.
    case T::Series113_Shonan:return motorVoice("R113");
    case T::Series185:return motorVoice("R189");
    case T::SeriesE257_2000:return motorVoice("E233");
    case T::Series211_3000:return motorVoice("R211");
    case T::Series215:return motorVoice("R211");
    case T::Series311:return motorVoice("R211");
    case T::Series313_5000:return motorVoice("R313");
    case T::Series113_Kansai:return motorVoice("R113");
    case T::Series207:return motorVoice("E217");
    case T::Series221:return motorVoice("R211");
    case T::Series223_2000:return motorVoice("R223");
    case T::Series225_0:return motorVoice("R227");
    case T::Series321:return motorVoice("R227");
    case T::SeriesE231_1000:case T::SeriesE231_1000_Ten:return motorVoice("E233");
    case T::SeriesE233_3000:case T::SeriesE233_3000_Ten:return motorVoice("E233");
    case T::SeriesE131_500:return motorVoice("E131");
    case T::SeriesE131_1000:return motorVoice("E131");
    case T::Series373:return motorVoice("R313");
    case T::Series681:case T::Series683_8000:case T::Series383:return motorVoice("R313");
    case T::SeriesHC85:return motorVoice("R315");
    // Diesels: an engine model of their own, see DieselVoice.
    case T::SeriesHOT7000:case T::SeriesKiHa120:case T::SeriesKiHa52:case T::SeriesKiHa75:case T::SeriesKiHa11_300:return DieselVoice;
    case T::Series285:return motorVoice("R223");
    // The nearest relative again; none of these has a study of its own.
    case T::Series209_Keihin:return motorVoice("E217");
    case T::Series209_500_Keihin:return motorVoice("E217");
    case T::Series209_Keiyo:case T::Series209_Musashino:case T::Series209_500:return motorVoice("E217");
    case T::Series205_Yamanote:return motorVoice("R205");
    case T::SeriesE231_500:return motorVoice("E233");
    case T::SeriesE235_0:return motorVoice("E235");
    case T::Series201_Keiyo:case T::Series201_Yamatoji:case T::Series201:return motorVoice("R211");
    case T::SeriesE233_0:return motorVoice("E233");
    case T::SeriesE233_0_Four:return motorVoice("E233");
    case T::SeriesE257_0:return motorVoice("E233");
    case T::SeriesE353:return motorVoice("E235");
    case T::SeriesE231_Musashino:case T::SeriesE231_0:return motorVoice("E233");
    case T::SeriesE231_900:return motorVoice("E233");
    case T::SeriesE235_Sobu:return motorVoice("E235");
    case T::SeriesE231_800:return motorVoice("E233");
    case T::Metro05:return motorVoice("E217");
    case T::Metro07:return motorVoice("T3000");
    case T::Metro15000:return motorVoice("E233");
    case T::Toyo2000:return motorVoice("E233");
    case T::Series103_Keiyo:case T::Series103_Tsurumi:return motorVoice("R113");
    case T::Series205_1100:return motorVoice("R205");
    case T::Series101_Nambu:return motorVoice("R113");
    case T::Series205_1000:return motorVoice("R205");
    case T::SeriesHK100:case T::SeriesE127_100:case T::SeriesE127_0:return motorVoice("E127");
    case T::SeriesE131_200:return motorVoice("E131");
    case T::Series211_Nagano:return motorVoice("R211");
    case T::Series183:return motorVoice("R189");
    case T::Series251:return motorVoice("R211");
    case T::SeriesE257_2500:return motorVoice("E233");
    case T::Odakyu4000:return motorVoice("E233");
    case T::Odakyu3000:return motorVoice("E233");
    case T::Metro16000:return motorVoice("E233");
    case T::SeriesE233_2000:return motorVoice("E233");
    case T::SeriesE231_Joban:return motorVoice("E233");
    case T::Odakyu60000:return motorVoice("T3000");
    case T::Tokyu5050_Renewal:return motorVoice("T5050");
    case T::Tokyu5050:return motorVoice("T5050");
    case T::Metro10000:return motorVoice("E233");
    case T::Metro17000:return motorVoice("E233");
    case T::Metro17000_8:return motorVoice("E233");
    case T::Seibu6000:return motorVoice("E233");
    case T::Seibu40000:return motorVoice("E233");
    case T::Tobu9000:return motorVoice("E233");
    case T::Tobu50070:return motorVoice("E233");
    case T::Count:break;
    }
    return -1;
}

// Cars whose brakes never load the motors.
constexpr bool airOnly(data::TrainSeries s){
    const int v=motorVoice(s);
    if(v==DieselVoice)return true;
    return v>=0 && (sameName(motorVoices[v].name,"R113") || sameName(motorVoices[v].name,"R115") || sameName(motorVoices[v].name,"R189"));
}

// Pitch and level of one line at a speed. Zero outside its measured range,
// except that lines reaching the lowest or highest measured speed go on.
struct ToneNow { float hz=0.f,level=0.f; };
inline ToneNow toneAt(const ToneLine& line,float kmh,float low,float high){
    const TonePoint* p=tonePoints+line.first;
    const int n=line.count;
    const float edge=2.4f; // km/h over which a line enters and leaves
    if(kmh<=p[0].kmh){
        const bool on=p[0].kmh<=low+.6f;
        const float slope=n>1?(p[1].hz-p[0].hz)/std::max(.1f,p[1].kmh-p[0].kmh):0.f;
        const float hz=line.rotor?p[0].hz*std::max(0.f,kmh)/p[0].kmh:p[0].hz+slope*(kmh-p[0].kmh);
        return {std::max(20.f,hz),on?p[0].level*std::clamp(kmh/6.f,0.f,1.f):p[0].level*std::clamp(1.f-(p[0].kmh-kmh)/edge,0.f,1.f)};
    }
    if(kmh>=p[n-1].kmh){
        const bool on=p[n-1].kmh>=high-.6f;
        const float slope=n>1?(p[n-1].hz-p[n-2].hz)/std::max(.1f,p[n-1].kmh-p[n-2].kmh):0.f;
        const float hz=line.rotor?p[n-1].hz*kmh/p[n-1].kmh:p[n-1].hz+slope*(kmh-p[n-1].kmh);
        return {hz,on?p[n-1].level:p[n-1].level*std::clamp(1.f-(kmh-p[n-1].kmh)/edge,0.f,1.f)};
    }
    int i=0;
    while(i+2<n && p[i+1].kmh<=kmh)++i;
    const float t=(kmh-p[i].kmh)/std::max(.01f,p[i+1].kmh-p[i].kmh);
    return {p[i].hz+(p[i+1].hz-p[i].hz)*t,p[i].level+(p[i+1].level-p[i].level)*t};
}

class MotorSynth {
public:
    static constexpr int Rate=44100,MaxLines=72,Block=128;
    // Written by the game thread, read by the thread that fills the buffers.
    std::atomic<int> voice{-1};
    std::atomic<float> kmh{0.f},torque{0.f},level{0.f};
    std::atomic<bool> cabin{true};
    // Read by checks: samples made and samples that were not silence.
    std::atomic<uint32_t> made{0},heard{0};

    void render(int16_t* out,int samples){
        while(samples>0){
            const int n=std::min(samples,Block);
            block(out,n);
            made+=uint32_t(n);
            if(out[n/2]>40 || out[n/2]<-40)heard+=uint32_t(n);
            out+=n;samples-=n;
        }
    }
private:
    int playing=-1;
    float v=0.f,q=0.f,master=0.f,filter=0.f;
    float phase[MaxLines]={},twin[MaxLines]={},gain[MaxLines]={},wander[MaxLines]={};
    uint32_t seed=427271;
    float random(){seed=seed*1664525u+1013904223u;return float(seed>>8)*(1.f/16777216.f);}
    // Sine of a phase in turns.
    static float wave(float x){
        x-=std::floor(x+.5f);
        const float y=x*(8.f-16.f*std::abs(x));
        return y*(.775f+.225f*std::abs(y));
    }
    float rpm=640.f,load=0.f,breath=0.f;
    void diesel(int16_t* out,int n,float dt,float before){
        v+=(kmh.load(std::memory_order_relaxed)-v)*(1.f-std::exp(-dt*14.f));
        q+=(std::clamp(torque.load(std::memory_order_relaxed),0.f,1.f)-q)*(1.f-std::exp(-dt*3.f));
        const float aim=dieselRpm(v,q);
        rpm+=(aim-rpm)*(1.f-std::exp(-dt*(aim>rpm?1.7f:1.1f)));
        load+=(q-load)*(1.f-std::exp(-dt*2.2f));
        const bool inside=cabin.load(std::memory_order_relaxed);
        // Multiples of the firing rate (three per turn) and their weight.
        struct Order{float ratio,idle,drive;};
        static constexpr Order orders[]={{1.f/3.f,.10f,.10f},{.5f,.16f,.15f},{1.f,.30f,.42f},{1.5f,.09f,.16f},{2.f,.14f,.24f},
                                         {3.f,.06f,.13f},{4.f,.035f,.08f},{6.f,.015f,.04f}};
        const float fire=rpm/60.f*3.f,ramp=(master-before)/n;
        const float open=(inside?.055f:.16f)*(.35f+.65f*load)*rpm/2000.f;
        wander[0]+=(random()-.5f-wander[0])*std::min(1.f,dt*9.f);
        const float rough=1.f+.35f*wander[0];
        float m=before;
        for(int s=0;s<n;++s){
            float x=0.f;int i=0;
            for(const auto& o:orders){
                phase[i]+=fire*o.ratio*rough/Rate;if(phase[i]>=1.f)phase[i]-=1.f;
                const float hz=fire*o.ratio,mute=inside?1.f/(1.f+hz*hz/(420.f*420.f)):1.f;
                x+=(o.idle+(o.drive-o.idle)*load)*mute*wave(phase[i]);++i;
            }
            // Intake and exhaust breath pulses with the firing strokes.
            breath+=(random()-.5f-breath)*(inside?.06f:.16f);
            x+=open*breath*(5.f+3.f*wave(phase[2]));
            m+=ramp;x*=.42f*m;
            out[s]=int16_t(std::clamp(x/(1.f+std::abs(x)*.35f),-1.f,1.f)*32000.f);
        }
    }
    void block(int16_t* out,int n){
        const int want=voice.load(std::memory_order_relaxed);
        const float dt=float(n)/Rate;
        // A change of train fades out first.
        const float aim=want==playing?std::clamp(level.load(std::memory_order_relaxed),0.f,1.f):0.f;
        const float before=master;
        master+=(aim-master)*(1.f-std::exp(-dt*28.f));
        if(want!=playing && master<.002f){
            playing=want;master=0.f;
            v=kmh.load(std::memory_order_relaxed);
            for(int i=0;i<MaxLines;++i){phase[i]=random();twin[i]=random();gain[i]=0.f;wander[i]=0.f;}
        }
        if(playing==DieselVoice){diesel(out,n,dt,before);return;}
        if(playing<0 || playing>=VoiceCount){std::fill(out,out+n,int16_t(0));return;}
        // Game frames come unevenly. The pitch glides between them.
        v+=(kmh.load(std::memory_order_relaxed)-v)*(1.f-std::exp(-dt*14.f));
        q+=(std::clamp(torque.load(std::memory_order_relaxed),0.f,1.f)-q)*(1.f-std::exp(-dt*7.f));
        const auto& set=motorVoices[playing];
        const bool inside=cabin.load(std::memory_order_relaxed);
        const float standing=std::clamp(v/.7f,0.f,1.f);
        const float drawn=std::sqrt(q),rolling=set.direct?.42f+.58f*drawn:.30f+.70f*drawn;
        float mix[Block]={};
        const int count=std::min(set.count,MaxLines);
        for(int i=0;i<count;++i){
            const auto& line=toneLines[set.first+i];
            const auto tone=toneAt(line,v,lowest[playing],highest[playing]);
            float to=tone.level*(line.rotor || set.direct?rolling:drawn)*standing;
            if(tone.hz>9000.f)to=0.f;
            if(inside)to*=1.f/(1.f+tone.hz*tone.hz*(1.f/(3400.f*3400.f)));
            wander[i]+=(random()-.5f-wander[i])*std::min(1.f,dt*5.f);
            to*=1.f+.9f*wander[i];
            const float from=gain[i];gain[i]=to;
            if(from<1.e-5f && to<1.e-5f)continue;
            // Several motors never turn at quite the same rate.
            const float step=tone.hz/Rate,other=step*1.0031f,rise=(to-from)/n;
            float a=phase[i],b=twin[i],g=from;
            for(int s=0;s<n;++s){
                a+=step;b+=other;g+=rise;
                mix[s]+=g*(wave(a)+.46f*wave(b));
            }
            phase[i]=a-std::floor(a);twin[i]=b-std::floor(b);
        }
        const float ramp=(master-before)/n;
        float m=before;
        for(int s=0;s<n;++s){
            m+=ramp;
            const float x=mix[s]*set.gain*m;
            // Soft limit. Ordinary levels stay in the straight part.
            const float y=x/(1.f+std::abs(x)*.35f);
            out[s]=int16_t(std::clamp(y,-1.f,1.f)*32000.f);
        }
    }
};
} // namespace ot::audio
