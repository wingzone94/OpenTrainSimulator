#pragma once
#include "AutoDrive.h"

namespace ot::game {
// Presentation of the doors at a station. They shut before the departure
// time, not under the noise of a train that is already moving. A driver who
// leaves early still shuts them by departing. Never read by the simulation.
struct DoorCycle {
    static constexpr double ShutS=3.1, ChimeS=4.6;
    static double untilDeparture(const sim::Simulation& run) {
        const auto& s=run.currentSnapshot();
        if(s.phase!=sim::RunPhase::Stopped || s.joinPrompt || s.detachBlackout || s.activeDoorCut ||
           s.callIndex+1>=run.service().calls.size())return -1.;
        return waitForDeparture(run);
    }
    static bool closing(const sim::Simulation& run) {
        const double wait=untilDeparture(run);
        return wait>=0. && wait<=ShutS;
    }
    static bool warning(const sim::Simulation& run) {
        const double wait=untilDeparture(run);
        return wait>ShutS && wait<=ChimeS;
    }
};
}
