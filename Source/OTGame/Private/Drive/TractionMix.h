#pragma once
#include <algorithm>
#include <cmath>

// Split source bands keep the UE4 resampler in range at low speeds. Both
// rotating layers use the same kinematics. The carrier follows a separate
// estimated inverter schedule. Values are synthesis choices, not measurements.
namespace ot::audio {
constexpr float CrawlMps=5.f, CruiseMps=18.f;
struct Traction {
    float crawlGain,runGain,driveGain;
    float crawlRate,runRate,driveRate;
};
inline float ramp(float v,float a,float b) {
    const float q=std::clamp((v-a)/(b-a),0.f,1.f);
    return q*q*(3.f-2.f*q);
}
inline Traction mix(int series,float v,float power,float brake,bool inCab,bool tunnel) {
    v=std::clamp(v,0.f,37.5f);
    power=std::clamp(power,0.f,1.f);
    brake=std::clamp(brake,0.f,1.f);
    const float rolling=ramp(v,.02f,1.74f);
    const float rheo=brake*ramp(v,.54f,2.7f);
    const float torque=std::max(power,rheo*(series==0?.38f:.69f));
    const float transition=ramp(v,5.05f,8.22f);
    const float housing=inCab?.72f:1.f;
    const float motor=rolling*(.042f+.27f*torque+.055f*ramp(v,7.f,24.f))*
                      (series==0?1.08f:series==1?.997f:.895f)*housing*(tunnel?1.17f:1.f);
    const float signal=(.024f+.191f*torque)*rolling*housing;
    const float crawl=std::clamp(v/CrawlMps,.225f,2.09f);
    const float run=std::clamp(v/CruiseMps,.225f,2.09f);
    float drive,rate;
    if (series==0) {
        // Brush and fan activity increases with rotor speed. The magnetic
        // load briefly relaxes around the two resistance group transitions.
        const float gate=1.f-.63f*(ramp(v,4.7f,5.0f)-ramp(v,5.0f,5.55f))-
                              .52f*(ramp(v,9.2f,9.54f)-ramp(v,9.54f,10.19f));
        drive=signal*(.26f+.59f*ramp(v,2.f,17.f))*gate;
        rate=.379f+v*.042f;
    } else if (series==1) {
        drive=signal*(1.f-.74f*ramp(v,11.f,22.f));
        rate=.819f+.019f*v-.124f*ramp(v,5.4f,6.1f)+.199f*ramp(v,10.3f,11.2f);
    } else {
        drive=signal*(.58f-.299f*ramp(v,8.f,21.f));
        rate=.949f+.0094f*v+.081f*ramp(v,6.9f,8.f);
    }
    return {motor*std::sqrt(1.f-transition),motor*std::sqrt(transition),drive,crawl,run,rate};
}
} // namespace ot::audio
