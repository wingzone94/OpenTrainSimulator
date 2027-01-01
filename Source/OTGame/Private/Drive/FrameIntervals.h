#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>

namespace ot::game {
struct IntervalRow {
    double seconds=0.,medianMs=0.,p95Ms=0.,maxMs=0.,fps=0.,lowFps=0.;
    int screen=0,slot=0,count=0,over50=0,over100=0;
};
// Monotonic game-thread intervals, not GPU times or presented frames. Keep
// transitions separate and include them even if input resets the sim clock.
class FrameIntervals {
    std::array<double,300> ms{};
    double last=-1.;
    int previous=0,train=0,n=0;
public:
    template<class Emit> void flush(Emit emit){
        if(!n)return;
        std::sort(ms.begin(),ms.begin()+n);
        IntervalRow r;
        r.screen=previous;r.slot=train;r.count=n;
        r.medianMs=(ms[(n-1)/2]+ms[n/2])*.5;
        r.p95Ms=ms[(n*95+99)/100-1];r.maxMs=ms[n-1];
        const int slow=(n+99)/100;
        double sum=0.,bottom=0.;
        for(int i=0;i<n;++i){
            sum+=ms[i];
            if(i>=n-slow)bottom+=ms[i];
            if(ms[i]>50.)++r.over50;
            if(ms[i]>100.)++r.over100;
        }
        r.seconds=sum*.001;r.fps=n/r.seconds;r.lowFps=1000.*slow/bottom;
        emit(r);n=0;
    }
    template<class Emit> void sample(double now,int screen,int slot,Emit emit){
        if(!std::isfinite(now) || now<=last)return;
        if(last>=0.){
            const bool change=previous!=screen || train!=slot;
            if(change){flush(emit);previous=-1;train=slot;}
            ms[n++]=(now-last)*1000.;
            if(change || n==int(ms.size()))flush(emit);
        }
        last=now;previous=screen;train=slot;
    }
};
}
