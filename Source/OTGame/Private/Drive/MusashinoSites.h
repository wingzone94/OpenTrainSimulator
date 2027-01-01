#pragma once
#include "BranchLines.h"
#include <algorithm>

namespace ot::rail::musashino {
using Route=game::expansion::Route;
inline constexpr bool viaOmiya(Route r){return r==Route::PilotZA || r==Route::PilotZB;}
inline constexpr bool inbound(Route r){
    return r==Route::PilotZ7 || r==Route::PilotZ8 || r==Route::PilotZB || r==Route::PilotZD;
}
inline constexpr double forward(Route r,double length,double m){return inbound(r)?length-m:m;}

// The running pair passes between the two freight roads at Yono. The
// passenger lines remain east of that pair on the approach to Omiya.
// Approximate centre distances. Preserve each physical road when reversing.
inline constexpr double Yono=43175.,Shintoshin=44350.;
inline double parallel(bool south,double x,int road){
    constexpr double base[]={0.,4.,-4.,8.,12.,16.,20.,29.68};
    const double u=std::clamp((x-43500.)/500.,0.,1.);
    const double y=base[road]+(road>=5?5.68*u*u*(3.-2.*u):0.);
    return south?4.-y:y;
}
inline bool passing(double x){return x>=Yono && x<=Shintoshin;}

// Bridge locations are approximate 25 m strips on the existing game
// alignment. Keep floodplain, wet channel, and through truss distinct.
struct Span {
    bool bridge=false,water=false,truss=false,urban=false;
};
inline Span span(Route r,double length,double m){
    if(r<Route::PilotZ6 || r>Route::PilotZD)return {};
    const double x=forward(r,length,m);
    if(viaOmiya(r) && x>=7475. && x<7925.) // Tama, Chuo line
        return {true,x>=7575. && x<7800.,false};
    // On the Kunitachi connection, Shin-Kodaira is 10,250 game metres
    // further from the origin. Do not apply JM bridges on other legs.
    const double jm=x-(viaOmiya(r)?10250.:0.);
    // The elevated alignment continues past the floodplain through
    // Nishi-Urawa. Keep it continuous on the main route and Omiya branch.
    if(jm>=25625. && jm<28850.)
        return {true,jm>=25950. && jm<26175.,jm<26300.,jm>=26925.};
    if(jm>=47750. && jm<47925.) // Nakagawa, west of Yoshikawa
        return {true,jm>=47775. && jm<47900.,false};
    if(jm>=53825. && jm<54225.) // Edogawa, Misato to Minami-Nagareyama
        return {true,jm>=53925. && jm<54100.,true};
    return {};
}
} // namespace ot::rail::musashino
