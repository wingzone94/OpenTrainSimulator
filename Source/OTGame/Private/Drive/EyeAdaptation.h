#pragma once
#include <algorithm>
#include <cmath>

// The scene is rendered in linear HDR. The eye opens in a dark tunnel and
// closes again outside, in stops relative to daylight. No engine types.
namespace ot::present {
struct EyeAdaptation {
    static constexpr float Bore=2.55f,LampLit=.55f,LitStation=.95f,Night=.45f;
    static constexpr float Opening=.85f,Closing=.42f; // time constants, s
    float stops=0.f;
    double at=-1.e9,clock=-1.;
    static float target(float depth,float station,bool night,bool lampLit=false){
        const float d=std::clamp(depth,0.f,1.f),p=std::clamp(station,0.f,1.f);
        // The linings of the Sobu and airport tunnels carry their lamplight.
        const float bore=lampLit?LampLit:Bore;
        const float inside=bore+(LitStation-bore)*p;
        return (night?Night:0.f)+d*(inside-(night?Night:0.f));
    }
    // A jump along the line, another train or a long pause has no history.
    float update(float wanted,double m,double seconds){
        const double dt=seconds-clock;
        if(std::abs(m-at)>120. || clock<0. || dt<0. || dt>1.5)stops=wanted;
        else stops+=(wanted-stops)*float(1.-std::exp(-dt/(wanted>stops?Opening:Closing)));
        at=m;clock=seconds;
        return stops;
    }
};
}
