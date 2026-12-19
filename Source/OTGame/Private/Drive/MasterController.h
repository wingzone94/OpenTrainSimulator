#pragma once
#include <algorithm>

namespace ot::game {
// Game detents, shared by the three cabs. Preserve the continuous physics API.
struct MasterController {
    int notch=0;
    struct Output {
        double power, brake;
    };
    Output input(bool up,bool down,bool joining,double power,double brake) {
        if (!joining && (brake>0. || power>0.)) {
            notch=0;
            return {brake>0.?0.:power,brake};
        }
        if (up && down) notch=0;
        else notch=std::clamp(notch+int(up)-int(down),-8,5);
        return {std::max(notch,0)/5.,std::max(-notch,0)/8.};
    }
};
}
