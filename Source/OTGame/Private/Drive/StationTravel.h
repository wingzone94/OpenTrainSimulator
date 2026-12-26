#pragma once
#include "RunSession.h"
#include <algorithm>
#include <cmath>

namespace ot::game {
// Transactional seek. The source session (including an unfinished manual
// coupling) is never stepped by this class. Cancelling just drops the branch.
class StationTravel {
public:
    enum class Step { Busy, Arrived, Failed };
    bool busy() const {return bool(branch);}
    void cancel() {branch.reset();}
    int current() const {return branch?int(branch->state().currentSnapshot().callIndex):-1;}
    double progress() const {
        if(!branch || finish<=begin)return 0.;
        const auto& s=branch->state().currentSnapshot();
        return std::clamp(((back?double(s.tick):s.pathM)-begin)/(finish-begin),0.,1.);
    }
    bool start(const RunSession& src,int call) {
        if (busy() || call<0 || size_t(call)>=src.state().service().calls.size())return false;
        const auto& sim=src.state();
        auto state=sim.exportSaveState();
        auto next=RunSession::start(src.bundle,src.packHash,sim.service().id,state.runId,sim.controlResponse());
        if (!next)return false;
        target=size_t(call);
        back=target<=state.callIndex;
        wasAuto=src.automatic();
        if (back) {
            // Replay exactly the log prefix that arrived here, including
            // manual coupling, signals and earlier stops. Discard later input.
            uint64_t end=0;
            if (target) {
                const auto& records=sim.stopRecords();
                if (target>records.size() || records[target-1].callIndex!=target)return false;
                end=records[target-1].tick;
            }
            for (const auto& ev:src.log) {
                if (ev.tick>=end)break;
                next->log.push_back(ev);
            }
            next->endTick=end;
            next->playing=true;
            if(!next->apply())return false;
            begin=0.;finish=double(end);
        } else {
            std::vector<data::Diagnostic> errors;
            // A slow draw can leave more than one pending wall-clock step.
            // Seek from the last committed tick, independent of display cadence.
            // The source keeps its full remainder if this transaction is cancelled.
            state.accumulatorS=0.;
            // An earlier end applies to the branch too, before its first call.
            if(src.cut>=0){if(!next->simulation.curtail(size_t(src.cut)))return false;next->cut=src.cut;}
            if (!next->simulation.restoreSaveState(state,errors))return false;
            next->held=src.held;next->heldDistance=src.heldDistance;
            next->heldAssist=src.heldAssist;next->marks=src.marks;
            next->approach=src.approach;
            const size_t count=src.playing?src.cursor:src.log.size();
            next->log.assign(src.log.begin(),src.log.begin()+count);
            if (state.phase==sim::RunPhase::Paused) {
                sim::Command unpause;unpause.pauseToggle=true;
                next->advance(0.,unpause);
            }
            if (state.phase==sim::RunPhase::Failed)next->retry();
            if (!next->setAutomatic(true))return false;
            begin=state.pathM;
            finish=sim.resolvedPath().cumulativeM[size_t(sim.service().calls[target].vertex)];
        }
        branch=std::move(next);
        return true;
    }
    Step step(int budget) {
        using namespace sim;
        if (!branch)return Step::Failed;
        const auto& s=branch->state().currentSnapshot();
        while (budget-->0 && (back?s.tick<branch->endTick:s.callIndex<target)) {
            if (s.tick>=4000000 || (back?!branch->consume():branch->advance(kFixedDt,{})!=1)) {
                cancel();return Step::Failed;
            }
            if (!back && (s.phase==RunPhase::Failed || s.phase==RunPhase::Paused ||
                (s.phase==RunPhase::Running && !s.speedMps && s.mode==SignalMode::Atc &&
                 s.commandMps && *s.commandMps==0))) {
                cancel();return Step::Failed;
            }
        }
        if (back?s.tick<branch->endTick:s.callIndex<target)return Step::Busy;
        if (s.callIndex!=target || (back && !branch->finished()) ||
            (s.phase!=RunPhase::Ready && s.phase!=RunPhase::Stopped &&
             s.phase!=RunPhase::Joining && s.phase!=RunPhase::Completed)) {
            cancel();return Step::Failed;
        }
        return Step::Arrived;
    }
    std::unique_ptr<RunSession> take() {
        if(!branch || step(0)!=Step::Arrived)return {};
        branch->playing=false;
        branch->pending={};
        branch->setAutomatic(wasAuto);
        return std::move(branch);
    }
private:
    std::unique_ptr<RunSession> branch;
    size_t target=0;
    bool back=false,wasAuto=false;
    double begin=0.,finish=0.;
};
}
