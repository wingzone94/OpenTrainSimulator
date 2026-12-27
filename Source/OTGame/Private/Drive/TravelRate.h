#pragma once
#include "RunSession.h"
#include <algorithm>
#include <cmath>

namespace ot::game {
// Starting a new trip replaces the menu preview with several route tiles.
// Frame one submits the cab, frame two may wait for those buffers on Metal.
// Those two intervals belong to loading, before the first simulation tick.
// SamplePerf and the host watchdog always receive the full wall time.
class DepartureClock {
    int awaiting=0;
public:
    void begin(){awaiting=2;}
    int pending()const{return awaiting;}
    double sample(double seconds){
        if(!awaiting)return seconds;
        --awaiting;
        return 0.;
    }
};
// Only the presentation clock changes. Each extra slice uses the normal input
// log, fixed 60 Hz integrator, train protection and replay path.
struct TravelRate {
    int factor=1;
    double noticeSeconds=0.;
    enum class Notice { None, Approach, Normal } notice=Notice::None;

    bool question=false;
    size_t offered=size_t(-1);
    void reset() { *this=TravelRate{}; }
    bool ask(const sim::Simulation& model){
        const auto& s=model.currentSnapshot();
        if(factor>1 && s.phase==sim::RunPhase::Running && offered!=s.callIndex && approach(model)){
            offered=s.callIndex;
            question=true;
            noticeSeconds=0.;
        }
        return question;
    }
    void answer(bool yes){
        if(question && yes)normal(Notice::Approach);
        question=false;
    }
    static bool terminal(const sim::Snapshot& s){
        return s.phase==sim::RunPhase::Joining || s.phase==sim::RunPhase::Failed ||
               s.phase==sim::RunPhase::Completed || s.joinPrompt || s.detachBlackout;
    }
    static double returnMetres(double speedMps){
        // A viewing aid, independent of the traction and brake model.
        const double v=std::max(0.,speedMps);
        return std::max(600.,v*v/(2.*.55)+v*4.+80.);
    }
    static bool approach(const sim::Simulation& model){
        const auto& s=model.currentSnapshot();
        const auto& calls=model.service().calls;
        if(s.callIndex+1>=calls.size())return true;
        const size_t index=size_t(calls[s.callIndex+1].vertex);
        const auto& path=model.resolvedPath();
        return index>=path.cumulativeM.size() ||
            path.cumulativeM[index]-s.pathM<=returnMetres(s.speedMps);
    }
    void normal(Notice reason) {
        factor=1;
        notice=reason;
        noticeSeconds=2.4;
    }
    void change(const sim::Simulation& model,int direction){
        if(terminal(model.currentSnapshot())){reset();return;}
        constexpr int rates[]={1,2,4,8,12};
        const int i=int(std::find(rates,rates+5,factor)-rates);
        const int next=rates[(i+(direction<0?4:1))%5];
        if(next==1)normal(Notice::Normal);
        else {factor=next;notice=Notice::None;noticeSeconds=2.4;}
    }
    int advance(RunSession& session,double seconds,const sim::Command& cmd,bool manualJoin){
        const auto& model=session.state();
        const auto& s=model.currentSnapshot();
        if(!std::isfinite(seconds) || seconds<0. || seconds>sim::kMaxFrameDelayS ||
           cmd.pauseToggle || manualJoin || cmd.joinInput || cmd.retryJoin || terminal(s)){
            reset();
            return session.advance(seconds,cmd,manualJoin);
        }
        if(s.phase==sim::RunPhase::Paused)return 0;
        noticeSeconds=std::max(0.,noticeSeconds-seconds);
        if(ask(model))return 0;
        if(factor==1 && seconds<=sim::kFixedDt*sim::kMaxSubstepsPerFrame)return session.advance(seconds,cmd,manualJoin);

        // The base simulation allows four ticks per invocation. Bound the
        // slices instead of scaling a tick or growing the catch-up debt.
        const double duration=seconds*factor;
        const double sliceLimit=sim::kFixedDt*sim::kMaxSubstepsPerFrame;
        const int slices=std::max(1,int(std::ceil(duration/sliceLimit)));
        int steps=0;
        for(int i=0;i<slices;++i){
            steps+=session.advance(duration/slices,cmd,false);
            if(terminal(s) || s.phase==sim::RunPhase::Paused || session.finished()){reset();break;}
            if(ask(model))break;
        }
        return steps;
    }
};
} // namespace ot::game
