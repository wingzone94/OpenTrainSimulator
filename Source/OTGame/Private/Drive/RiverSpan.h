#pragma once
#include <cmath>
namespace ot::rail {
// The local coordinate is measured from the existing Musashi-Kosugi stop.
// These are presentation stations for the compressed route. They are not
// measurements of the actual length, channel level or pier positions.
struct RiverSpan {
    static constexpr double deck=6.25;
    static constexpr double center=265.;
    static constexpr double trussBegin=center-50.;
    static constexpr double trussEnd=center+50.;
    static constexpr double start=trussBegin-deck*6;
    static constexpr double finish=trussEnd+deck*5;
    static constexpr int sections=6+4*4+5;
    static constexpr double at(int i){return start+deck*i;}
    static constexpr bool girder(int i){return i<6 || i>=22;}
    static constexpr bool truss(int i){return i>=6 && i<22 && (i-6)%4==0;}
    static constexpr bool support(int i){return girder(i) || truss(i);}
    static bool crossing(double x) {return x>=start && x<finish;}
    static bool open(double x) {return x>=start-38. && x<=finish+38.;}
    // JR Musashi-Kosugi stands on a viaduct. The rails keep the level of this
    // game's line; the streets lie below them, up to the river embankment.
    // The height is an estimate.
    static constexpr double street=7.6;
    static double drop(double x){
        const auto ease=[](double t){t=t<0.?0.:t>1.?1.:t;return t*t*(3.-2.*t);};
        return street*ease((x+460.)/140.)*ease((172.-x)/74.);
    }
    static bool near(double x){return std::abs(x-center)<800.;}
    // The line is a plain double track from Musashi-Kosugi past Nishi-Oi.
    // Another pair joins from the east only on the approach to Osaki.
    static constexpr double join=1840.,joined=2040.;
    static double siding(double k) {
        const double t=k<join?1.:k>joined?0.:(joined-k)/(joined-join);
        return t*t*(3.-2.*t)*42.;
    }
};
static_assert(RiverSpan::at(RiverSpan::sections)==RiverSpan::finish,"continuous deck");
}
