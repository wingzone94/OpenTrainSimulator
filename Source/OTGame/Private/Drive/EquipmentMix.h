#pragma once
#include "Data/OTDataTypes.h"
#include "TractionMix.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ot::audio {
// These are synthesis settings, never measured gearing, sound levels, speed
// limits or traction performance. No parameter is used by the 60 Hz solver.
struct Voice {
    data::TrainSeries series;
    int family;
    float rotor,carrier,motor,drive,fan,door,squeal;
};
using Vehicle=data::TrainSeries;
inline constexpr Voice voices[]={
    {Vehicle::Series113,0,1.f,1.f,1.f,1.f,1.f,1.f,1.f},
    {Vehicle::SeriesE217,1,1.f,1.f,1.f,1.f,1.f,1.f,1.f},
    {Vehicle::SeriesE235_1000,2,1.f,1.f,1.f,1.f,1.f,1.f,1.f},
    {Vehicle::SeriesE233_7000,2,.937f,.844f,1.01f,1.056f,.974f,.986f,.97f},
    {Vehicle::Sotetsu12000,2,.971f,.904f,.954f,.91f,.939f,1.02f,1.03f},
    {Vehicle::Sotetsu20000,2,.904f,.758f,.986f,1.14f,.886f,.94f,.922f},
    {Vehicle::Series521,1,.948f,1.227f,1.054f,1.02f,1.076f,1.07f,.936f},
    {Vehicle::Tokyu3020,2,1.052f,1.085f,.91f,.91f,.974f,.92f,1.12f},
    {Vehicle::Tokyu5050_4000,1,1.12f,1.271f,.985f,1.076f,1.032f,.98f,1.04f},
    {Vehicle::Tokyu3000,1,1.076f,1.139f,1.066f,1.033f,.865f,.96f,.94f},
    {Vehicle::Tokyu3000Renewal,1,1.076f,1.139f,1.066f,1.033f,.865f,.96f,.94f},
    {Vehicle::Tokyu5080,1,1.107f,1.32f,1.014f,1.043f,.955f,.945f,.99f},
    {Vehicle::Series313_3000,1,.934f,1.354f,1.096f,1.01f,1.062f,.998f,.98f},
    {Vehicle::Series211_5000,0,1.061f,.92f,1.118f,.938f,.957f,1.035f,1.087f},
    {Vehicle::Series315_3000,2,.88f,1.073f,.912f,.867f,1.081f,.964f,.92f},
    {Vehicle::SeriesE233_1000,2,.957f,.885f,.98f,1.124f,.923f,1.f,.973f},
    {Vehicle::SeriesE233_6000,2,.941f,.876f,1.06f,.966f,.972f,.983f,.968f},
    {Vehicle::Series205_Yokohama,0,1.166f,1.09f,1.072f,.937f,1.069f,.903f,1.056f},
    {Vehicle::Series113_Okayama,0,.989f,1.035f,1.054f,.91f,1.061f,1.023f,.963f},
    {Vehicle::Series223_5000,1,.901f,1.128f,1.07f,1.105f,.95f,.953f,1.114f},
    {Vehicle::Series227_500,2,.912f,.965f,.938f,.98f,.973f,.914f,.907f},
    {Vehicle::SeriesE131_0,2,.994f,1.143f,.904f,.931f,1.054f,.997f,1.01f},
    {Vehicle::Series115_Okayama,0,.998f,1.061f,1.042f,.962f,1.039f,.994f,.981f},
    {Vehicle::Series223_0,1,.941f,1.091f,1.044f,1.065f,.974f,.969f,1.073f},
    {Vehicle::Series227_500_L,2,.912f,.965f,.938f,.98f,.973f,.914f,.907f},
    {Vehicle::Series115_Shinano,0,1.004f,1.066f,1.037f,.968f,1.043f,1.004f,.986f},
    {Vehicle::Series115_Nagano,0,.994f,1.056f,1.046f,.957f,1.035f,1.01f,.99f},
    {Vehicle::Series115_Shonan,0,1.f,1.05f,1.051f,.965f,1.03f,1.f,.976f},
    {Vehicle::SeriesSR1,2,.982f,1.121f,.917f,.94f,1.047f,.99f,1.004f},
    {Vehicle::SeriesET127,1,1.02f,1.18f,1.03f,1.02f,1.02f,.98f,1.02f},
    {Vehicle::Series189,0,.93f,1.01f,1.062f,.94f,1.08f,.95f,.96f}
};
static_assert(sizeof(voices)/sizeof(*voices)==int(Vehicle::Count),"Voice row for each series");
inline const Voice& voice(Vehicle v){
    const auto i=static_cast<size_t>(v);
    return i<sizeof(voices)/sizeof(*voices)?voices[i]:voices[0];
}
inline Traction tuned(const Voice& style,float speed,float power,float brake,bool cabin,bool tunnel){
    auto a=mix(style.family,speed,power,brake,cabin,tunnel);
    auto rate=[](float r){return std::clamp(r,.225f,2.09f);};
    a.runRate=rate(a.runRate*style.rotor);
    a.crawlRate=rate(a.crawlRate*style.rotor);
    a.driveRate=rate(a.driveRate*style.carrier);
    a.runGain*=style.motor;
    a.crawlGain*=style.motor;
    a.driveGain*=style.drive;
    return a;
}

struct Mechanical {
    Vehicle stock=Vehicle::Series113;
    uint64_t session=0,tick=0;
    double m=0.,frog=-1.e6;
    float bend=0.;
};
struct Cues {
    float pump=0.f,curve=0.f,tunnel=0.f;
    int strikes=0;
    bool vent=false,reset=false;
};
class Equipment {
    Mechanical last{};
    bool running=false,held=false;
    uint64_t compressorEnd=0;
public:
    Cues step(const Mechanical& state,float speed,float brake,bool tunnel,bool muted){
        const bool changed=!running || state.session!=last.session || state.stock!=last.stock ||
            state.tick<last.tick || state.tick-last.tick>96 || state.m<last.m-.25 || state.m-last.m>46.;
        Cues r;
        r.reset=changed || muted;
        if(r.reset){
            held=false;
            compressorEnd=0;
        }else if(state.tick!=last.tick){
            // Trigger axle impacts by the crossing of the switch point, not
            // by proximity or a per-frame probability. Suppress seeks/replays.
            if(speed>.4f && state.frog>=0. && state.frog<state.m){
                for(double axle:{1.98,4.08,15.76,17.86}){
                    const double m=state.frog+axle;
                    if(last.m<m && state.m>=m)++r.strikes;
                }
            }
            if(brake>.32f && speed<3.2f)held=true;
            if(held && brake<.08f){
                r.vent=speed<3.9f;
                held=false;
                if(r.vent && state.tick>=compressorEnd)compressorEnd=state.tick+535;
            }
        }
        if(!muted){
            const auto left=compressorEnd>state.tick?compressorEnd-state.tick:0;
            r.pump=.123f*ramp(static_cast<float>(left),0.f,39.f);
            r.curve=.133f*ramp(state.bend,.016f,.057f)*ramp(speed,1.24f,8.5f)*(1.f-.64f*ramp(speed,14.f,28.f));
            r.tunnel=tunnel?.241f*ramp(speed,1.1f,24.f):0.f;
        }
        running=!muted;
        last=state;
        return r;
    }
};
} // namespace ot::audio
