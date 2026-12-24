#pragma once
#include "Sim/OTSimulation.h"
#include <cmath>
#include <cstdint>

namespace ot::game {
// Warning, acknowledgement and emergency brake before each scheduled stop.
// A game rule with tuned distances, not a model of railway equipment. The
// intervention goes through the ordinary brake input, so a saved tape already
// contains it and a replay needs no knowledge of this class.
class AtsConfirm {
public:
    enum class State : uint8_t { Clear, Alarm, Confirmed, Tripped };
    static constexpr uint64_t AnswerTicks=300, ChimeTicks=78;
    State state=State::Clear;
    bool cutPower=false; // answered with the power handle still open

    static double warningMetres(double v) { return 60.+5.*v+v*v/(2.*.62); }
    static double distance(const sim::Simulation& run) {
        const auto& s=run.currentSnapshot();
        const auto& calls=run.service().calls;
        if(s.callIndex+1>=calls.size())return -1.;
        return run.resolvedPath().cumulativeM.at(size_t(calls[s.callIndex+1].vertex))-s.pathM;
    }
    void reset() { *this=AtsConfirm{}; }
    // supervised: automatic drive or a replay, which answer for themselves.
    void step(const sim::Simulation& run,bool button,double power,bool supervised) {
        const auto& s=run.currentSnapshot();
        if(s.tick<seen || s.callIndex!=call)reset();
        seen=s.tick;call=s.callIndex;
        if(s.phase==sim::RunPhase::Paused)return;
        if(s.phase!=sim::RunPhase::Running || s.joinPrompt){state=State::Clear;return;}
        const double left=distance(run),v=s.speedMps;
        if(!warned && left>=0. && v>25./3.6 && left<=warningMetres(v)) {
            warned=true;
            since=s.tick;
            state=supervised?State::Clear:State::Alarm;
        }
        if(supervised){if(state==State::Alarm || state==State::Tripped)state=State::Clear;return;}
        if(state==State::Alarm) {
            if(button){
                cutPower=power>0.;
                if(!cutPower){state=State::Confirmed;since=s.tick;return;}
            }
            if(s.tick-since>=AnswerTicks)state=State::Tripped;
        } else if(state==State::Tripped) {
            if(button && v<.05){state=State::Confirmed;since=s.tick;}
        } else if(state==State::Confirmed && s.tick-since>=ChimeTicks)state=State::Clear;
    }
    bool emergency() const { return state==State::Tripped; }
    double secondsLeft() const {
        return state==State::Alarm?double(AnswerTicks-std::min(AnswerTicks,seen-since))/60.:0.;
    }
private:
    uint64_t seen=0,since=0;
    size_t call=0;
    bool warned=false;
};
}
