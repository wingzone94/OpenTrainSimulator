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
    {Vehicle::Series189,0,.93f,1.01f,1.062f,.94f,1.08f,.95f,.96f},
    {Vehicle::Series113_Shonan,0,0.989f,0.976f,0.941f,1.050f,0.921f,0.995f,1.055f},
    {Vehicle::Series185,0,0.932f,1.003f,1.012f,0.926f,0.977f,1.026f,0.988f},
    {Vehicle::SeriesE257_2000,2,1.029f,0.944f,0.956f,0.937f,0.996f,1.059f,1.009f},
    {Vehicle::Series211_3000,0,1.036f,0.978f,1.032f,0.935f,0.964f,1.021f,1.029f},
    {Vehicle::Series215,0,0.983f,0.933f,0.960f,0.951f,0.962f,1.041f,0.950f},
    {Vehicle::Series311,0,1.053f,1.052f,0.928f,0.977f,0.994f,0.924f,0.984f},
    {Vehicle::Series313_5000,1,1.056f,0.937f,1.010f,0.938f,1.007f,1.054f,0.950f},
    {Vehicle::Series113_Kansai,0,0.921f,0.933f,1.001f,0.923f,0.933f,0.995f,1.058f},
    {Vehicle::Series207,1,0.983f,0.980f,1.016f,0.934f,1.007f,0.946f,1.011f},
    {Vehicle::Series221,0,1.064f,0.928f,1.003f,1.011f,0.942f,0.960f,1.069f},
    {Vehicle::Series223_2000,1,1.070f,0.938f,1.026f,1.063f,0.956f,1.012f,0.926f},
    {Vehicle::Series225_0,2,0.975f,1.021f,1.009f,1.036f,0.933f,0.972f,1.050f},
    {Vehicle::Series321,2,1.008f,0.988f,0.980f,1.068f,1.006f,0.923f,1.040f},
    {Vehicle::SeriesE231_1000,2,.949f,.902f,1.012f,1.02f,.99f,.97f,.98f},
    {Vehicle::SeriesE233_3000,2,.951f,.879f,1.02f,1.08f,.95f,.99f,.97f},
    {Vehicle::SeriesE131_500,2,.99f,1.13f,.91f,.94f,1.05f,1.0f,1.0f},
    {Vehicle::SeriesE131_1000,2,1.f,1.15f,.9f,.935f,1.05f,.99f,1.01f},
    {Vehicle::Series373,1,1.00f,.96f,1.01f,.97f,.98f,1.00f,.99f},
    {Vehicle::Series383,1,1.01f,.96f,1.02f,.97f,.98f,1.01f,.99f},
    {Vehicle::SeriesHC85,2,1.02f,.96f,1.03f,.97f,.98f,1.02f,.99f},
    {Vehicle::SeriesHOT7000,0,1.03f,.96f,1.04f,.97f,.98f,1.03f,.99f},
    {Vehicle::Series285,1,1.04f,.96f,1.05f,.97f,.98f,1.04f,.99f},
    {Vehicle::SeriesKiHa11_300,0,1.05f,.9f,1.06f,.92f,1.03f,1.05f,1.02f},
    {Vehicle::SeriesE231_1000_Ten,2,.949f,.902f,1.012f,1.02f,.99f,.97f,.98f},
    {Vehicle::SeriesE233_3000_Ten,2,.951f,.879f,1.02f,1.08f,.95f,.99f,.97f},
    {Vehicle::Series209_Keihin,1,1.000f,1.100f,0.984f,1.048f,0.973f,1.022f,0.970f},
    {Vehicle::Series209_500_Keihin,1,0.944f,1.020f,0.940f,1.000f,1.050f,0.986f,1.040f},
    {Vehicle::Series209_500,1,1.042f,0.940f,1.017f,0.952f,1.006f,0.950f,1.000f},
    {Vehicle::Series205_Yamanote,0,0.986f,1.080f,0.973f,1.036f,0.962f,1.013f,0.960f},
    {Vehicle::SeriesE231_500,2,0.930f,1.000f,1.050f,0.988f,1.039f,0.977f,1.030f},
    {Vehicle::SeriesE235_0,2,1.028f,0.920f,1.006f,0.940f,0.995f,1.040f,0.990f},
    {Vehicle::Series201,0,0.972f,1.060f,0.962f,1.024f,0.951f,1.004f,0.950f},
    {Vehicle::SeriesE233_0,2,1.070f,0.980f,1.039f,0.976f,1.028f,0.968f,1.020f},
    {Vehicle::SeriesE233_0_Four,2,1.014f,0.900f,0.995f,1.060f,0.984f,1.031f,0.980f},
    {Vehicle::SeriesE257_0,2,0.958f,1.040f,0.951f,1.012f,0.940f,0.995f,1.050f},
    {Vehicle::SeriesE353,2,1.056f,0.960f,1.028f,0.964f,1.017f,0.959f,1.010f},
    {Vehicle::SeriesE231_0,2,1.000f,1.100f,0.984f,1.048f,0.973f,1.022f,0.970f},
    {Vehicle::SeriesE231_900,2,0.944f,1.020f,0.940f,1.000f,1.050f,0.986f,1.040f},
    {Vehicle::SeriesE235_Sobu,2,1.042f,0.940f,1.017f,0.952f,1.006f,0.950f,1.000f},
    {Vehicle::SeriesE231_800,2,0.986f,1.080f,0.973f,1.036f,0.962f,1.013f,0.960f},
    {Vehicle::Metro05,1,0.930f,1.000f,1.050f,0.988f,1.039f,0.977f,1.030f},
    {Vehicle::Metro07,1,1.028f,0.920f,1.006f,0.940f,0.995f,1.040f,0.990f},
    {Vehicle::Metro15000,2,0.972f,1.060f,0.962f,1.024f,0.951f,1.004f,0.950f},
    {Vehicle::Toyo2000,2,1.070f,0.980f,1.039f,0.976f,1.028f,0.968f,1.020f},
    {Vehicle::Series103_Tsurumi,0,1.014f,0.900f,0.995f,1.060f,0.984f,1.031f,0.980f},
    {Vehicle::Series205_1100,0,0.958f,1.040f,0.951f,1.012f,0.940f,0.995f,1.050f},
    {Vehicle::Series101_Nambu,0,1.056f,0.960f,1.028f,0.964f,1.017f,0.959f,1.010f},
    {Vehicle::Series205_1000,0,1.000f,1.100f,0.984f,1.048f,0.973f,1.022f,0.970f},
    {Vehicle::SeriesE127_0,1,0.944f,1.020f,0.940f,1.000f,1.050f,0.986f,1.040f},
    {Vehicle::SeriesE131_200,2,1.042f,0.940f,1.017f,0.952f,1.006f,0.950f,1.000f},
    {Vehicle::Series211_Nagano,0,0.986f,1.080f,0.973f,1.036f,0.962f,1.013f,0.960f},
    {Vehicle::Series183,0,0.986f,1.040f,0.973f,1.012f,0.962f,1.004f,0.970f},
    {Vehicle::Series251,0,1.014f,0.980f,1.006f,0.988f,1.006f,0.986f,1.010f},
    {Vehicle::SeriesE257_2500,2,0.958f,1.020f,0.962f,1.000f,0.951f,1.013f,1.040f},
    {Vehicle::Odakyu4000,2,1.028f,0.940f,1.017f,0.964f,0.995f,1.022f,0.990f},
    {Vehicle::Metro16000,2,0.944f,1.080f,0.940f,1.036f,1.039f,0.959f,0.960f},
    {Vehicle::SeriesE233_2000,2,1.070f,0.960f,1.028f,0.976f,1.017f,0.977f,1.020f},
    {Vehicle::SeriesE231_Joban,2,1.000f,1.060f,0.995f,1.048f,0.984f,1.013f,0.980f},
    {Vehicle::Odakyu60000,1,1.042f,0.920f,1.039f,0.940f,1.028f,0.950f,1.000f},
    {Vehicle::Tokyu5050_Renewal,1,1.12f,1.271f,.985f,1.076f,1.032f,.98f,1.04f},
    {Vehicle::Tokyu5050,1,1.120f,1.271f,0.985f,1.076f,1.020f,0.985f,1.030f},
    {Vehicle::Metro10000,2,0.944f,1.080f,0.950f,1.030f,1.030f,0.965f,0.970f},
    {Vehicle::Metro17000,2,0.950f,1.060f,0.945f,1.020f,1.030f,0.960f,0.965f},
    {Vehicle::Metro17000_8,2,0.950f,1.060f,0.945f,1.020f,1.030f,0.960f,0.965f},
    {Vehicle::Seibu6000,2,1.020f,1.050f,1.000f,1.040f,0.985f,1.010f,0.985f},
    {Vehicle::Seibu40000,2,1.030f,0.960f,1.015f,0.970f,1.000f,1.000f,0.990f},
    {Vehicle::Tobu9000,2,1.050f,1.070f,1.020f,1.030f,0.980f,1.015f,1.010f},
    {Vehicle::Tobu50070,2,1.040f,0.950f,1.020f,0.965f,1.010f,0.980f,1.000f},
    {Vehicle::Odakyu3000,2,1.000f,0.975f,1.020f,0.985f,1.010f,1.000f,0.995f},
    {Vehicle::SeriesE233_5000,2,.957f,.885f,.98f,1.124f,.923f,1.f,.973f},
    {Vehicle::SeriesHK100,1,0.944f,1.020f,0.940f,1.000f,1.050f,0.986f,1.040f},
    {Vehicle::Series681,1,1.01f,.96f,1.02f,.97f,.98f,1.01f,.99f},
    {Vehicle::Series683_8000,1,1.01f,.96f,1.02f,.97f,.98f,1.01f,.99f},
    {Vehicle::SeriesKiHa120,0,1.05f,.9f,1.06f,.92f,1.03f,1.05f,1.02f},
    {Vehicle::SeriesKiHa52,0,1.05f,.9f,1.06f,.92f,1.03f,1.05f,1.02f},
    {Vehicle::SeriesE127_100,1,0.944f,1.020f,0.940f,1.000f,1.050f,0.986f,1.040f},
    {Vehicle::Series103_Keiyo,0,1.014f,0.900f,0.995f,1.060f,0.984f,1.031f,0.980f},
    {Vehicle::Series201_Keiyo,0,0.972f,1.060f,0.962f,1.024f,0.951f,1.004f,0.950f},
    {Vehicle::Series205_Keiyo,0,1.166f,1.09f,1.072f,.937f,1.069f,.903f,1.056f},
    {Vehicle::Series209_Keiyo,1,1.042f,0.940f,1.017f,0.952f,1.006f,0.950f,1.000f},
    {Vehicle::Series205_Musashino,0,1.166f,1.09f,1.072f,.937f,1.069f,.903f,1.056f},
    {Vehicle::Series209_Musashino,1,1.042f,0.940f,1.017f,0.952f,1.006f,0.950f,1.000f},
    {Vehicle::SeriesE231_Musashino,2,1.000f,1.100f,0.984f,1.048f,0.973f,1.022f,0.970f},
    {Vehicle::SeriesKiHa75,0,1.05f,.9f,1.06f,.92f,1.03f,1.05f,1.02f},
    {Vehicle::Series201_Yamatoji,0,0.972f,1.060f,0.962f,1.024f,0.951f,1.004f,0.950f},
    {Vehicle::Series521_Hokuriku,1,.948f,1.227f,1.054f,1.02f,1.076f,1.07f,.936f},
    {Vehicle::Series413,0,.989f,1.035f,1.054f,.91f,1.061f,1.023f,.963f},
    {Vehicle::Series475,0,.989f,1.035f,1.054f,.91f,1.061f,1.023f,.963f},
    {Vehicle::Series415_800,0,.989f,1.035f,1.054f,.91f,1.061f,1.023f,.963f},
    {Vehicle::Series485,0,.93f,1.01f,1.062f,.94f,1.08f,.95f,.96f},
    {Vehicle::Series489,0,.93f,1.01f,1.062f,.94f,1.08f,.95f,.96f},
    {Vehicle::SeriesEF81_24,0,.93f,1.01f,1.062f,.94f,1.08f,.95f,.96f}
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
