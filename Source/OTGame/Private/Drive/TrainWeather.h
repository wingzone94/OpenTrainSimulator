#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// 0, 1 and 2 are used by old captures and replay scripts. The order of
// the public selector is independent of these persistent identifiers.
enum class EOTWeather : int { Clear=0, Cloudy=1, Rain=2, Thunderstorm=3, Snow=4 };
namespace ot::weather {
struct Preset {
    EOTWeather kind;
    const char* label;
    const char* key;
    float sun,fill,sky,fog,tint,wet,rainGain;
};
inline constexpr Preset Choices[]={
    {EOTWeather::Clear,       "晴れ","clear",       1.f, 1.f, 1.f,1.f,  1.f,  0.f,  0.f},
    {EOTWeather::Rain,        "雨",  "rain",       .38f,.72f,.70f,2.15f,.54f,.85f,.136f},
    {EOTWeather::Thunderstorm,"雷雨","thunderstorm",.22f,.59f,.52f,2.75f,.37f,.96f,.219f},
    {EOTWeather::Cloudy,      "曇り","cloudy",     .55f,.85f,.85f,1.45f,1.f,  0.f,  0.f},
    {EOTWeather::Snow,        "雪",  "snow",       .32f,.94f,.91f,3.08f,.91f,.37f, 0.f}
};
inline constexpr int Count=int(sizeof(Choices)/sizeof(Choices[0]));
inline constexpr int row(EOTWeather kind) {
    for(int i=0;i<Count;++i)if(Choices[i].kind==kind)return i;
    return 0;
}
inline constexpr EOTWeather fromId(int id) {
    return id<0 || id>=Count?EOTWeather::Clear:static_cast<EOTWeather>(id);
}
inline constexpr const Preset& get(EOTWeather w){return Choices[row(w)];}
inline constexpr EOTWeather next(EOTWeather w){return Choices[(row(w)+1)%Count].kind;}
inline constexpr bool falls(EOTWeather w){return get(w).rainGain>0.f || w==EOTWeather::Snow;}
inline constexpr bool visible(EOTWeather w,bool indoors,bool particles) {
    return particles && !indoors && falls(w);
}
struct Storm {
    float light=0.f;
    float rumble=0.f;
};
// Quiet, single diffuse pulses. No hard white frames or repetitive flicker.
// Measured on the 60 Hz simulation clock so pause and replay stay in sync.
inline Storm stormAt(EOTWeather w,double now,bool indoors) {
    if(w!=EOTWeather::Thunderstorm || indoors || !std::isfinite(now) || now<0.)return {};
    const double t=std::fmod(now,71.);
    const double since=t-(t>=55.?55.:t>=26.?26.:6.);
    if(since<0. || since>6.4)return {};
    const float level=t>=55.?.68f:t>=26.?.9f:.78f;
    const auto smooth=[](double phase) {
        const double x=std::clamp(phase,0.,1.);
        return float(x*x*(3.-2.*x));
    };
    const float light=smooth(since/.39)*(1.f-smooth((since-.39)/1.16));
    const double delay=t>=55.?2.32:t>=26.?1.08:1.57;
    const float sound=smooth((since-delay)/.28)*(1.f-smooth((since-delay-.28)/3.73));
    return {level*light,level*sound};
}
struct Particle {
    float x,y,z,width,length,tilt;
};
inline constexpr int BatchSize=90;
// Metres are converted to centimetres by the renderer. Each particle retains
// its lane in track coordinates. Falling snow has depth, drift and parallax.
inline Particle particle(EOTWeather w,int i,double seconds,double headM) {
    const bool snow=w==EOTWeather::Snow,storm=w==EOTWeather::Thunderstorm;
    const double rate=snow?1.22+.14*(i%7):storm?24.:18.;
    const float phase=float(std::fmod(seconds*rate,11.));
    const float height=std::fmod(11.f-phase+float((i*89)%1100)*.01f,11.f);
    const float layer=float((i*197)%2400)*.01f;
    const float side=float((i*313)%1800)*.01f-9.f;
    if(snow) {
        const float yaw=float(seconds*(.63+.11*(i%4))+i*2.171);
        const float size=.032f+.005f*(i%5);
        const double x=layer-std::fmod(headM,24.)+.23*std::sin(yaw);
        const float forward=float(std::fmod(x+48.,24.));
        return {3.25f+forward,side+1.12f*std::sin(yaw),.6f+height,
            size,size*(1.02f+.21f*(i%2)),17.f*std::cos(yaw)};
    }
    return {3.5f+layer,side+(storm?(height-5.5f)*.27f:0.f),1.f+height,
        storm?.019f:.015f,storm?1.03f:.85f,storm?18.f:10.f};
}
} // namespace ot::weather
