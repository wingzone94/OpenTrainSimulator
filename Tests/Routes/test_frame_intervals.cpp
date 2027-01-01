#include "FrameIntervals.h"
#include <vector>
#include <iostream>
int main(){
    using namespace ot::game;
    std::vector<IntervalRow> out;
    FrameIntervals times;
    auto log=[&](auto r){out.push_back(r);};
    for(int i=0;i<=300;++i)times.sample(i/30.,0,-1,log);
    times.sample(10.4,1,30,log);
    times.sample(10.4,1,30,log);
    times.sample(10.42,1,30,log);
    times.sample(10.56,1,30,log);
    times.flush(log);
    if(out.size()!=3 || out[0].count!=300 || std::abs(out[0].fps-30.)>.001 ||
       std::abs(out[0].p95Ms-1000./30.)>.001 || out[1].screen!=-1 ||
       out[1].over100!=1 || std::abs(out[1].maxMs-400.)>.001 ||
       out[2].count!=2 || std::abs(out[2].medianMs-80.)>.001 ||
       out[2].over50!=1 || std::abs(out[2].lowFps-1000./140.)>.001)return 1;
    std::cout<<"PASS frame intervals: fixed pace, transitions, duplicate timestamp, partial window\n";
}
