#pragma once
#include <algorithm>
#include <cstdint>

namespace ot::game {
// Game detents, shared by the three cabs. Preserve the continuous physics API.
struct MasterController {
    int notch=0;
    struct Output {
        double power, brake;
        bool join, retry;
    };
    Output input(bool up,bool down,bool joining,double power,double brake) {
        if (joining) {
            notch=0;
            return {0.,0.,up && !down,down && !up};
        }
        if (brake>0. || power>0.) {
            notch=0;
            return {brake>0.?0.:power,brake,false,false};
        }
        if (up && down) notch=0;
        else notch=std::clamp(notch+int(up)-int(down),-8,5);
        return {std::max(notch,0)/5.,std::max(-notch,0)/8.,false,false};
    }
};

// RhythmJoin has no moving second consist. Convert the existing 60 Hz
// approach to a simulated gap at 0.50 m/s. The command takes effect next tick.
struct CouplingGauge {
    double metres;
    double fraction;
    double zone;
    bool ready;
    static CouplingGauge at(uint64_t elapsed,int64_t target,int64_t tolerance) {
        const double remain=double(target)-double(elapsed)-1.;
        const double span=std::max(1.,double(target));
        return {std::max(0.,remain)/120.,std::clamp(remain/span,0.,1.),
                std::clamp(double(tolerance)/span,0.,1.),
                remain>=-double(tolerance) && remain<=double(tolerance)};
    }
};
}
