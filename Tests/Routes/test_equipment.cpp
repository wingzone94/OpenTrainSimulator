#include "EquipmentMix.h"
#include <iostream>
#include <set>
#include <cmath>
#define VERIFY(q) do{if(!(q)){std::cerr<<"Failed at "<<__LINE__<<" "<<#q<<"\n";return 1;}}while(false)
int main(){
    using namespace ot::audio;
    std::set<int> styles;
    int index=0;
    for(const auto& style:voices){
        VERIFY(int(style.series)==index++ && &voice(style.series)==&style);
        VERIFY(style.family>=0 && style.family<=2);
        const auto rolling=tuned(style,12.f,.7f,0.f,true,false);
        styles.insert(int(std::lround(rolling.driveRate*100000.f))+1000000*style.family);
        for(int i=-10;i<=345;++i)for(int sign:{-1,0,1}){
            const float v=.125f*i;
            auto a=tuned(style,v,float(sign),float(-sign),true,true);
            for(auto x:{a.runRate,a.driveRate,a.crawlRate})VERIFY(x>=.225f && x<=2.1f && std::isfinite(x));
            for(auto x:{a.runGain,a.driveGain,a.crawlGain})VERIFY(x>=0 && x<.66f && (v>0 || x==0));
        }
    }
    VERIFY(index==int(Vehicle::Series227_500_L)+1 && styles.size()>=21);
    // The 227 formation change retains the same drive. The two Uno
    // substitutions must not fall back to the old stock's carrier.
    const auto carrier=[](Vehicle v){
        return tuned(voice(v),12.f,.7f,0.f,true,false).driveRate;
    };
    VERIFY(carrier(Vehicle::Series113_Okayama)!=carrier(Vehicle::Series115_Okayama));
    VERIFY(carrier(Vehicle::Series223_5000)!=carrier(Vehicle::Series223_0));
    VERIFY(carrier(Vehicle::Series227_500)==carrier(Vehicle::Series227_500_L));
    int sum=0;
    for(int pace:{1,2,4}){
        Equipment e;
        Mechanical frame{Vehicle::Series313_3000,1,1000,40.,50.,.08f};
        VERIFY(e.step(frame,14,.45f,false,false).reset);
        bool release=false;
        int strikes=0;
        for(int i=1;i<401;++i){
            frame.m+=.226*pace;
            frame.tick+=pace;
            auto tick=e.step(frame,13.f,0.f,true,false);
            VERIFY(!tick.vent && tick.tunnel>0 && tick.curve>0);
            strikes+=tick.strikes;
            auto repeat=e.step(frame,13.f,0.f,true,false);
            VERIFY(!repeat.strikes && !repeat.vent);
        }
        VERIFY(strikes==4);
        sum+=strikes;
        frame.tick+=7;
        e.step(frame,.1f,.73f,false,false);
        frame.tick+=10;
        const auto open=e.step(frame,0,0,false,false);
        release=open.vent;
        VERIFY(release && open.pump>0 && open.tunnel==0 && open.curve==0);
        frame.tick+=7;
        VERIFY(!e.step(frame,0,0,false,false).vent);
        for(int i=0;i<9;++i){frame.tick+=65;e.step(frame,0,0,false,false);}
        VERIFY(e.step(frame,0,0,false,false).pump==0);
        ++frame.session;
        frame.m=52.1;
        auto seek=e.step(frame,18.,.5f,false,false);
        VERIFY(seek.reset && !seek.strikes && !seek.vent);
        frame.m=55.;++frame.tick;
        VERIFY(!e.step(frame,18.,.5f,true,true).strikes);
        frame.m=65.77;++frame.tick;
        VERIFY(!e.step(frame,18.,0,true,false).strikes);
        frame.tick-=1200;
        VERIFY(e.step(frame,0.,0,false,false).reset);
    }
    std::cout<<"PASS "<<index<<" stock profiles, "<<styles.size()<<" carrier pairs, "<<sum
             <<" unscored axle crossings and no repeated cues on pause, mute, jump or rewinding\n";
}
