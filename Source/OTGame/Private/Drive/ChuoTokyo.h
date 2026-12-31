#pragma once
#include "BranchLines.h"
#include <algorithm>

namespace ot::rail {
// The Tokyo stop mark is the *leading* cab. Measure both directions from
// the Kanda end of the same 12-car platform. Vertical dimensions in metres
// are visual estimates, not surveyed grades.
struct ChuoTokyo {
    using Route=game::expansion::Route;
    static constexpr double Platform=240.,Rise=8.4,Buffer=15.;
    bool active=false,inbound=false;
    double marker=0.;
    ChuoTokyo(Route route,double end):active(route==Route::ChuoRapid || route==Route::ChuoExpress ||
        route==Route::TokyoOtsuki || route==Route::OtsukiTokyo),inbound(route==Route::OtsukiTokyo),
        marker(inbound?end:0.){}
    double along(double m)const{return inbound?marker-m-Platform:m;}
    double bufferM()const{return inbound?marker+Buffer:marker-Platform-Buffer;}
    bool raised(double m)const{return active && along(m)<1500.;}
    bool separate(double m)const{return active && along(m)<(inbound?635.:625.);}
    // Flat across the whole platform. Smooth descent before the Kanda throat.
    double fraction(double m)const{
        if(!active)return 0.;
        const double u=std::clamp((along(m)-75.)/475.,0.,1.);
        return 1.-u*u*(3.-2.*u);
    }
    double lift(double m)const{return Rise*fraction(m);}
};
}
