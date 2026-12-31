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
// log, fixed 60 Hz integrator, train protection and replay path. The chosen
// speed stays until the player changes it, also through station stops.
struct TravelRate {
    int factor=1;
    double noticeSeconds=0.;

    void reset() { *this=TravelRate{}; }
    static bool terminal(const sim::Snapshot& s){
        return s.phase==sim::RunPhase::Joining || s.phase==sim::RunPhase::Failed ||
               s.phase==sim::RunPhase::Completed || s.joinPrompt || s.detachBlackout;
    }
    void change(const sim::Simulation& model,int direction){
        if(terminal(model.currentSnapshot())){reset();return;}
        constexpr int rates[]={1,2,4,8,12};
        const int i=int(std::find(rates,rates+5,factor)-rates);
        factor=rates[(i+(direction<0?4:1))%5];
        noticeSeconds=2.4;
    }
    int advance(RunSession& session,double seconds,const sim::Command& cmd,bool manualJoin){
        const auto& model=session.state();
        const auto& s=model.currentSnapshot();
        // An ordinary intermediate station can receive a long presentation
        // frame while stopped. Keep the player's chosen pace, but still send
        // the ORIGINAL, unscaled interval to RunSession: the normal timing
        // fault pause, no-tick guarantee and explicit resume remain intact.
        const bool stoppedFrameDelay=std::isfinite(seconds) && seconds>sim::kMaxFrameDelayS &&
            s.phase==sim::RunPhase::Stopped && s.callIndex>0 &&
            s.callIndex+1<model.service().calls.size() && !session.replaying() &&
            !cmd.pauseToggle && !manualJoin && !cmd.joinInput && !cmd.retryJoin && !terminal(s);
        if(!std::isfinite(seconds) || seconds<0. || seconds>sim::kMaxFrameDelayS ||
           cmd.pauseToggle || manualJoin || cmd.joinInput || cmd.retryJoin || terminal(s)){
            if(!stoppedFrameDelay)reset();
            return session.advance(seconds,cmd,manualJoin);
        }
        if(s.phase==sim::RunPhase::Paused)return 0;
        noticeSeconds=std::max(0.,noticeSeconds-seconds);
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
        }
        return steps;
    }
};
} // namespace ot::game
