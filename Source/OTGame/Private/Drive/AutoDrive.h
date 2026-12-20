#pragma once
#include "Sim/OTSimulation.h"
#include "Sim/OfunaProfile.h"

#include <algorithm>
#include <cmath>

namespace ot::game {
// Player assistance for the simulation only. All motion, dwell events, failure
// checks and couplings go through the same 60 Hz simulation as manual controls.
inline double waitForDeparture(const sim::Simulation& run) {
    const auto& s=run.currentSnapshot();
    if (s.phase!=sim::RunPhase::Stopped || run.stopRecords().empty())return 0.;
    const auto& calls=run.service().calls;
    // Use relative times for both absolute timetables and schedules starting at 0.
    const double toSchedule=double(calls.at(s.callIndex).depS)-double(calls.front().depS)-double(s.tick)/60.;
    const double minDwell=6.-double(s.tick-run.stopRecords().back().tick)/60.;
    return std::max({0.,toSchedule,minDwell});
}
inline sim::Command automaticInput(const sim::Simulation& run,const sim::Command* previous=nullptr) {
    using sim::RunPhase;
    sim::Command input;
    const auto& s=run.currentSnapshot();
    if (s.detachBlackout)return input;
    if (s.phase==RunPhase::Joining && s.joinPrompt) {
        const auto& join=*s.joinPrompt;
        const auto step=static_cast<int64_t>(s.tick-join.startTick)+1;
        input.joinInput=step>=join.targetTick && step<=join.targetTick+join.halfWindowTicks;
        input.retryJoin=step>join.targetTick+join.halfWindowTicks;
        return input;
    }
    if (s.phase!=RunPhase::Ready && s.phase!=RunPhase::Stopped && s.phase!=RunPhase::Running)return input;
    const auto& service=run.service();
    if (s.callIndex+1>=service.calls.size() || waitForDeparture(run)>1.e-6)return input;
    const auto& goal=service.calls[s.callIndex+1];
    const auto& route=run.resolvedPath();
    const double left=route.cumulativeM.at(size_t(goal.vertex))-s.pathM;
    const double v=s.speedMps;
    if (left<=.22) {
        input.brake=1.;
        return input;
    }
    auto margin=[](double speed) {return std::max(0.,speed-std::min(.34,.06*speed));};
    double ceiling=margin(s.limitMps.value_or(22.22));
    if (s.mode==sim::SignalMode::Atc && s.commandMps)
        ceiling=std::min(ceiling,margin(*s.commandMps));
    if (ceiling<=0.) {
        input.brake=1.;
        return input;
    }
    // Look through short intervening bands too. A late or missing HUD speed
    // notice cannot cause an acceleration into a lower speed section.
    const double currentLimit=ceiling;
    double lowestAhead=currentLimit;
    for (const auto& band:service.speedBands) {
        const double ahead=band.startM-s.pathM;
        if (ahead<=0. || ahead>=left)continue;
        lowestAhead=std::min(lowestAhead,band.limitMps);
        if (band.limitMps>ceiling)continue;
        const double target=margin(band.limitMps);
        ceiling=std::min(ceiling,std::sqrt(target*target+1.08*std::max(0.,ahead-6.)));
    }
    // Use the timetable as a soft target. Account for braking time so a
    // lightly loaded service coasts rather than waiting at a station for minutes.
    const double time=double(goal.arrS)-double(service.calls.front().depS)-double(s.tick)/60.;
    const double average=left/std::max(1.,time);
    // Budget for the time lost on the final braking ramp. A second
    // fixed deduction would make a lightly loaded trip arrive early.
    const double slack=time-.5*std::max(v,std::min(ceiling,average))/.73;
    double cruise=std::min(ceiling,std::max(3.8,left/std::max(1.,slack)));
    // Reserve travel time for slower sections before the next stop. This
    // changes only the soft target, never the limit, signal or braking curve.
    // The second pass includes any newly limiting sections after the first.
    if (cruise<ceiling && lowestAhead<cruise) {
        for (int pass=0;pass<2 && cruise<ceiling;++pass) {
            double metres=left,seconds=slack;
            for (const auto& band:service.speedBands) {
                if (band.startM<=s.pathM || band.startM>=s.pathM+left || band.limitMps>=cruise)continue;
                const double length=std::min(band.endM,s.pathM+left)-band.startM;
                metres-=length;
                seconds-=length/band.limitMps;
            }
            cruise=std::min(ceiling,std::max(cruise,metres/std::max(1.,seconds)));
        }
    }
    const double gravity=sim::ofuna::acceleration(route,run.resolvedFormation(),s.pathM);
    const double stopSpeed=std::sqrt(1.46*std::max(0.,left-.12));
    // Do not chatter between notches near cruise. Re-evaluate enforced limits
    // each tick. The final station approach and coupling always run at 60 Hz.
    if (previous && s.phase==RunPhase::Running && s.tick%12 && v>.6 &&
        left>30. && v<stopSpeed-.35 && v<ceiling-.04 && v<cruise+.1) {
        input.throttle=previous->throttle;
        input.brake=previous->brake;
        return input;
    }
    // Quantize the requested effort, keeping the recorded input tape compact.
    auto notch=[](double command) {return std::round(32.*std::clamp(command,0.,1.))/32.;};
    if (v>=stopSpeed-.08 && v>.12) {
        input.brake=notch(.625+1.32*(v-stopSpeed));
    } else if (gravity>.035 && v>cruise-.08) {
        input.brake=notch(std::max(0.,.82*(gravity-.032)+.74*(v-cruise)));
    } else if (v>ceiling+.03) {
        // Ask for deceleration while the approach envelope itself falls.
        // Waiting for speed error alone can overshoot on the boundary tick.
        const double base=ceiling<currentLimit ? .32 : .12;
        input.brake=notch(base+.87*(v-ceiling));
    } else if (v<cruise-.10 && v<stopSpeed-.14) {
        input.throttle=notch(.12+std::max(0.,-gravity)+.44*std::min({cruise-v,stopSpeed-v,1.73}));
    }
    return input;
}
} // namespace ot::game
