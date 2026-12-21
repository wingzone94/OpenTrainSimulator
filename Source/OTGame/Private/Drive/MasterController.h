#pragma once
#include <algorithm>
#include <cmath>

namespace ot::game {
// Game detents, shared by the three cabs. Preserve the continuous physics API.
struct MasterController {
    static constexpr int PowerSteps=5, BrakeSteps=8;
    int notch=0;
    struct Output {
        double power, brake;
    };
    // Preserve the position even on a frame with no physics step. In manual
    // operation a trigger is continuous and replaces the latched key notch.
    Output selected{};
    void release() {notch=0;selected={};}
    Output input(bool up,bool down,bool joining,double power,double brake) {
        if (!joining && (brake>0. || power>0.)) {
            notch=0;
            return selected={brake>0.?0.:power,brake};
        }
        if (up && down) notch=0;
        else notch=std::clamp(notch+int(up)-int(down),-BrakeSteps,PowerSteps);
        return selected={double(std::max(notch,0))/PowerSteps,double(std::max(-notch,0))/BrakeSteps};
    }
    // Prefer a discrete scroll edge to its duplicate wheel-axis event.
    // Trackpads may report an axis alone. Never jump multiple notches in
    // one rendered frame, and give explicit keys and triggers priority.
    static int wheelStep(int mode,bool up,bool down,float axis=0.f) {
        if(mode!=1 && mode!=2)return 0;
        int delta=int(up)-int(down);
        if(!up && !down && std::isfinite(axis) && std::abs(axis)>=.1f)
            delta=axis>0.f?1:-1;
        return mode==2?-delta:delta;
    }
    Output detents(bool up,bool down,int wheel,bool joining,double power,double brake) {
        if(!up && !down){up=wheel>0;down=wheel<0;}
        return input(up,down,joining,power,brake);
    }
    struct Axis {
        double fraction;
        int step; // 0 = neutral or released, -1 = between detents
        int percent;
        static Axis read(double value,int count) {
            const double f=std::isfinite(value)?std::clamp(value,0.,1.):0.;
            if(f==0.)return {0.,0,0};
            const int n=int(std::round(f*count));
            const bool exact=n>0 && std::abs(f-double(n)/count)<1.e-7;
            return {f,exact?n:-1,f==1.?100:std::clamp(int(std::round(f*100.)),1,99)};
        }
    };
    struct Indication {Axis power,brake;};
    Indication indication(bool available,bool useRecorded,double power,double brake) const {
        const auto value=!available?Output{}:useRecorded?Output{power,brake}:selected;
        return {Axis::read(value.power,PowerSteps),Axis::read(value.brake,BrakeSteps)};
    }
};
}
