#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

// Touch for game controllers. Platform code owns the devices; everything that
// decides how the train feels is here and is tested without hardware.
namespace ot::pad {

// Recordings reduced to the band an actuator can reproduce, from the same
// WAV files as the audible sounds. Written by Tools/RailArt/pad_bank.py.
class Bank {
public:
    static constexpr double Rate=6000.;
    struct Clip { std::string name; uint32_t first=0,length=0; bool loop=false; };
    bool read(const uint8_t* data,size_t size) {
        clips.clear();pcm.clear();
        auto u32=[&](size_t at){uint32_t v;std::memcpy(&v,data+at,4);return v;};
        if(!data || size<12 || std::memcmp(data,"OTPB",4) || u32(4)!=1)return false;
        const size_t count=u32(8),head=12+count*44;
        if(count>256 || size<head || (size-head)%2)return false;
        const size_t samples=(size-head)/2;
        std::vector<Clip> found;
        for(size_t i=0;i<count;++i) {
            const size_t at=12+i*44;
            Clip c;
            c.name.assign(reinterpret_cast<const char*>(data+at),strnlen(reinterpret_cast<const char*>(data+at),32));
            c.first=u32(at+32);c.length=u32(at+36);c.loop=u32(at+40)!=0;
            if(c.name.empty() || c.length<2 || size_t(c.first)+c.length>samples)return false;
            found.push_back(std::move(c));
        }
        pcm.resize(samples);
        std::memcpy(pcm.data(),data+head,samples*2);
        clips=std::move(found);
        return true;
    }
    int find(std::string_view name) const {
        for(size_t i=0;i<clips.size();++i)if(clips[i].name==name)return int(i);
        return -1;
    }
    std::vector<Clip> clips;
    std::vector<int16_t> pcm;
};

// What the driver should feel now. All values describe the running train.
struct Feel {
    float speed=0,power=0,brake=0;
    float ideal=-1; // brake for a stop on the mark, or -1 without a target
    bool live=false,alarm=false,emergency=false;
};

// Constant-deceleration estimate of the brake needed for a stop on the mark.
// The strength of this train is learnt from its own braking.
struct BrakeAim {
    float full=1.f;
    float update(double speed,double left,double applied,double accel) {
        if(applied>.15 && accel<-.05)
            full+=(std::clamp(float(-accel/applied),.4f,2.f)-full)*.03f;
        if(speed<.8 || left<=.3 || left>1600.)return -1.f;
        const float want=float(speed*speed/(2.*left))/full;
        return want<.12f?-1.f:std::min(1.f,want);
    }
};

// Left and right waveforms, in [-1,1]. One producer (the game) and one
// consumer (an audio callback, or the game itself for pads without a
// waveform input). No allocation and no lock in render().
class Synth {
public:
    static constexpr int Voices=6;
    explicit Synth(const Bank& b):bank(b) {}
    void set(const Feel& f) {
        speed=f.live?f.speed:0.f;power=f.live?f.power:0.f;brake=f.live?f.brake:0.f;
        ideal=f.live?f.ideal:-1.f;
        alarm=f.live && (f.alarm || f.emergency);
    }
    bool play(int clip,float gain,float pitch=1.f) { return push({Event::Play,clip,gain,pitch}); }
    bool release(int clip) { return push({Event::Release,clip,0,1}); }
    bool knock(float gain) { return push({Event::Knock,0,gain,1}); }
    bool silence() { return push({Event::Silence,0,0,1}); }
    void render(float* left,float* right,int count,int stride,double rate) {
        Event e;
        while(pop(e))accept(e);
        const double dt=1./rate;
        const float v=speed.load(),p=power.load(),b=brake.load(),aim=ideal.load();
        const bool ring=alarm.load();
        const float moving=std::min(1.f,v/4.f);
        const float miss=aim>=0.f && b>.02f?std::clamp(b-aim,-1.f,1.f):0.f;
        // Within one brake step the grip is steady. Outside it a pulse grows
        // with the error: in the left hand for too little, right for too much.
        const float off=std::clamp((std::abs(miss)-.06f)/.3f,0.f,1.f);
        const float brakeTo=moving*b*.30f,motorTo=moving*p*.13f,trackTo=.045f*std::min(1.f,v/25.f);
        const float smooth=float(1.-std::exp(-dt/.03));
        for(int i=0;i<count;++i) {
            brakeAmp+=(brakeTo-brakeAmp)*smooth;motorAmp+=(motorTo-motorAmp)*smooth;
            trackAmp+=(trackTo-trackAmp)*smooth;offAmp+=(off-offAmp)*smooth;
            turn(brakePhase,58.+14.*b,dt);turn(motorPhase,46.+1.6*v,dt);turn(pulsePhase,4.+9.*off,dt);
            const float hum=brakeAmp*wave(brakePhase);
            const float beat=pulsePhase<.35?1.f:0.f;
            pulse+=(beat-pulse)*float(1.-std::exp(-dt/.006));
            const float strong=hum*(1.f+1.9f*offAmp*pulse),weak=hum*(1.f-.65f*offAmp);
            seed=seed*1664525u+1013904223u;
            noise+=(float(int32_t(seed))/2147483648.f-noise)*float(1.-std::exp(-dt*2.*Pi*70.));
            const float bed=motorAmp*wave(motorPhase)+trackAmp*4.f*noise;
            float l=bed+(miss<=0.f?strong:weak),r=bed+(miss>=0.f?strong:weak);
            if(ring) {
                turn(alarmPhase,7.,dt);turn(bellPhase,150.,dt);
                const float hit=float(std::exp(-alarmPhase*3.2))*.5f*wave(bellPhase);
                l+=hit;r+=hit;
            } else alarmPhase=0.;
            if(knockAmp>.001f) {
                turn(knockPhase,74.,dt);
                const float k=knockAmp*wave(knockPhase);
                l+=k;r+=k;knockAmp*=float(std::exp(-dt/.034));
            }
            for(auto& voice:voices)if(voice.clip>=0) {
                const float s=sample(voice,dt);l+=s;r+=s;
            }
            left[i*stride]=limit(l);right[i*stride]=limit(r);
        }
    }
private:
    static constexpr double Pi=3.14159265358979323846;
    struct Event { enum Kind { Play,Release,Knock,Silence } kind; int clip; float gain,pitch; };
    struct Voice { int clip=-1; double at=0; float gain=0,pitch=1,fade=1; bool ending=false; };
    static void turn(double& phase,double hz,double dt) { phase+=hz*dt;phase-=std::floor(phase); }
    static float wave(double phase) { return float(std::sin(2.*Pi*phase)); }
    static float limit(float x) { return x/std::sqrt(1.f+x*x*.35f)*1.f>1.f?1.f:std::max(-1.f,x/std::sqrt(1.f+x*x*.35f)); }
    bool push(const Event& e) {
        const uint32_t w=head.load(std::memory_order_relaxed);
        if(w-tail.load(std::memory_order_acquire)>=queue.size())return false;
        queue[w%queue.size()]=e;head.store(w+1,std::memory_order_release);return true;
    }
    bool pop(Event& e) {
        const uint32_t r=tail.load(std::memory_order_relaxed);
        if(r==head.load(std::memory_order_acquire))return false;
        e=queue[r%queue.size()];tail.store(r+1,std::memory_order_release);return true;
    }
    void accept(const Event& e) {
        if(e.kind==Event::Knock){knockAmp=std::min(1.f,std::max(knockAmp,e.gain));knockPhase=0.;return;}
        if(e.kind==Event::Silence){for(auto& v:voices)v.ending=true;knockAmp=0.f;return;}
        if(e.clip<0 || e.clip>=int(bank.clips.size()))return;
        if(e.kind==Event::Release){for(auto& v:voices)if(v.clip==e.clip)v.ending=true;return;}
        Voice* slot=&voices[0];
        for(auto& v:voices) {
            if(v.clip==e.clip){slot=&v;break;}
            if(v.clip<0)slot=&v;
        }
        *slot={e.clip,0.,e.gain,std::clamp(e.pitch,.25f,4.f),1.f,false};
    }
    float sample(Voice& v,double dt) {
        const auto& c=bank.clips[size_t(v.clip)];
        if(v.at>=c.length) {
            if(!c.loop){v.clip=-1;return 0.f;}
            v.at=std::fmod(v.at,double(c.length));
        }
        const uint32_t i=uint32_t(v.at),j=i+1<c.length?i+1:(c.loop?0:i);
        const float t=float(v.at-i);
        const float s=(bank.pcm[c.first+i]*(1.f-t)+bank.pcm[c.first+j]*t)/32768.f*v.gain*v.fade;
        v.at+=dt*Bank::Rate*v.pitch;
        if(v.ending && (v.fade-=float(dt/.06))<=0.f)v.clip=-1;
        return s;
    }
    const Bank& bank;
    std::atomic<float> speed{0},power{0},brake{0},ideal{-1};
    std::atomic<bool> alarm{false};
    std::array<Event,32> queue{};
    std::atomic<uint32_t> head{0},tail{0};
    std::array<Voice,Voices> voices{};
    double brakePhase=0,motorPhase=0,pulsePhase=0,alarmPhase=0,bellPhase=0,knockPhase=0;
    float brakeAmp=0,motorAmp=0,trackAmp=0,offAmp=0,pulse=0,noise=0,knockAmp=0;
    uint32_t seed=0x7a11u;
};

// DualSense trigger programs: ten zones along the travel, strengths 0 to 8.
// Apple's GCDualSenseAdaptiveTrigger accepted these calls without changing
// the state reported by the pad, so the platform layer sends them itself.
struct Trigger {
    using Bytes=std::array<uint8_t,11>;
    using Zones=std::array<int,10>;
    static Bytes off() { return {5}; }
    static Bytes pack(uint8_t mode,const Zones& zones,int hz=0) {
        uint32_t active=0,force=0;
        for(int i=0;i<10;++i)if(zones[size_t(i)]>0) {
            active|=1u<<i;
            force|=uint32_t(std::min(8,zones[size_t(i)])-1)<<(3*i);
        }
        if(!active)return off();
        Bytes b{mode,uint8_t(active),uint8_t(active>>8),uint8_t(force),uint8_t(force>>8),
                uint8_t(force>>16),uint8_t(force>>24)};
        b[9]=uint8_t(std::clamp(hz,0,255));
        return b;
    }
    static Bytes resist(const Zones& z) { return pack(0x21,z); }
    static Bytes vibrate(const Zones& z,int hz) { return pack(0x26,z,hz); }
    // A light spring that turns into a wall at the brake needed for the mark.
    static Bytes brakeSide(const Feel& f) {
        Zones z{};
        if(!f.live)return off();
        if(f.alarm){z.fill(5);return vibrate(z,14);}
        if(f.emergency){z.fill(8);return resist(z);}
        const int base=1+int(std::round(2.f*std::min(1.f,f.speed/25.f)));
        const int wall=f.ideal>=0.f?std::clamp(int(std::lround(.92f*f.ideal*10.f+.8f)),1,9):10;
        for(int i=0;i<10;++i)z[size_t(i)]=i>=wall?7:std::min(5,base+i/4);
        return resist(z);
    }
    static Bytes powerSide(const Feel& f) {
        Zones z{};
        if(!f.live)return off();
        if(f.emergency){z.fill(8);return resist(z);}
        // Five power steps: a small detent at each of them.
        for(int i=0;i<10;++i)z[size_t(i)]=i%2?3:1;
        return resist(z);
    }
};

// Digital triggers (Switch Pro, Joy-Con) work the notches one at a time.
struct NotchKeys {
    float held=0;
    int side=0;
    int step(bool power,bool brakeKey,float dt) {
        const int now=int(power)-int(brakeKey);
        if(now!=side){side=now;held=0;return now;}
        if(!now)return 0;
        held+=dt;
        if(held<.42f)return 0;
        held-=.16f;
        return now;
    }
};
}
