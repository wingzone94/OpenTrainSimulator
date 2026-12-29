#pragma once
#include "Sim/OTSimTypes.h"
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace ot::game {
// The driver's own pointing and calling. The words and the places where they
// are spoken are simplified for the game; each railway has rules of its own.
// Nothing here touches the run: it only looks at the state and names clips.
class PointCall {
public:
    using List=std::vector<std::string>;
    static constexpr const char* Words[]={"Time","Doors","Go","CabGo","NextStop","NextPass","NextLast","Stop","Pass","OnTime","Mark"};
    static constexpr double TimeS=12.,DoorsS=4.,NextM=160.,StopM=600.,PassM=350.,MarkM=1.5,OnTimeS=20.;
    void reset(){*this=PointCall{};}
    // cab: the signal is shown in the cab instead of beside the line.
    List step(uint64_t session,const sim::Snapshot& s,const data::Service& train,const data::ResolvedPath& path,bool cab) {
        const auto& calls=train.calls;
        if(session!=run || s.tick<tick || calls.empty())reset();
        const bool fresh=!known;
        run=session;tick=s.tick;known=true;
        List out;
        if(s.phase!=sim::RunPhase::Running && s.phase!=sim::RunPhase::Stopped && s.phase!=sim::RunPhase::Ready){last=s.phase;return out;}
        const auto say=[&](const char* what){out.push_back(std::string("SayD_Point_")+what);};
        const size_t at=std::min(s.callIndex,calls.size()-1);
        const double clock=double(s.tick)/60.+calls.front().depS;
        const auto metre=[&](size_t vertex){return path.cumulativeM[std::min(vertex,path.cumulativeM.size()-1)];};
        if(s.phase!=sim::RunPhase::Running) {
            if(at+1<calls.size()) {
                const double left=calls[at].depS-clock;
                if(at!=standing){standing=at;time=doors=false;}
                if(!time && left<=TimeS && left>DoorsS){time=true;if(!fresh)say("Time");}
                if(!doors && left<=DoorsS){doors=true;if(!fresh)say("Doors");}
            }
            if(last==sim::RunPhase::Running && !fresh && std::abs(s.pathM-metre(calls[at].vertex))<=MarkM)say("Mark");
            last=s.phase;
            return out;
        }
        if(last!=sim::RunPhase::Running || leg!=at) {
            if(!fresh && last!=sim::RunPhase::Running && std::abs(s.pathM-metre(calls[at].vertex))<30.)say(cab?"CabGo":"Go");
            last=s.phase;leg=at;told=stop=false;
            vertex=size_t(std::upper_bound(path.cumulativeM.begin(),path.cumulativeM.end(),s.pathM+1.)-path.cumulativeM.begin());
            passed=vertex;named=fresh?vertex:size_t(-1);
        }
        if(at+1>=calls.size())return out;
        const size_t target=calls[at+1].vertex;
        // The place after next is named once the train is clear of the last one.
        vertex=size_t(std::upper_bound(path.cumulativeM.begin(),path.cumulativeM.end(),s.pathM)-path.cumulativeM.begin());
        if(vertex>target)return out;
        const double behind=vertex?s.pathM-metre(vertex-1):0.,ahead=metre(vertex)-s.pathM;
        if(named!=vertex && behind>=NextM) {
            named=vertex;
            if(vertex<target){if(ahead>PassM+250.)say("NextPass");}
            else if(ahead>StopM+250.)say(at+2==calls.size()?"NextLast":"NextStop");
        }
        if(vertex<target && passed!=vertex+1 && ahead<=PassM && ahead>40.){passed=vertex+1;say("Pass");}
        if(vertex==target && !stop && ahead<=StopM){stop=true;if(ahead>120.)say("Stop");}
        return out;
    }
private:
    uint64_t run=0,tick=0;
    sim::RunPhase last=sim::RunPhase::Ready;
    size_t standing=size_t(-1),leg=size_t(-1),vertex=0,named=size_t(-1),passed=0;
    bool known=false,time=false,doors=false,told=false,stop=false;
};
} // namespace ot::game
