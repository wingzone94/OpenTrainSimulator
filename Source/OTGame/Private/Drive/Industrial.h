#pragma once
#include <algorithm>
#include <cmath>

namespace ot::rail::industrial {
inline constexpr double OdaCrossing=2725., OdaStagger=110.;
inline constexpr double HamaStop=4100., OgimachiStop=7000., BufferGap=8.;
// Approximate positions in metres in the Shitte to Hama-Kawasaki cab
// frame. A positive offset is on the right. Zero is the passenger path.
// The two freight roads become shared running roads east of Kawasaki-Shimmachi.
inline double ease(double x){
    x=std::clamp(x,0.,1.);
    return x*x*(3.-2.*x);
}
inline double freightUp(double m){
    return 4.45+52.*ease((1100.-m)/425.)+6.*ease((m-1450.)/345.)-10.45*ease((m-2100.)/315.);
}
inline double freightDown(double m){
    return freightUp(m)+4.32;
}
inline double bypass(double m){
    return -4.4*ease((m-1550.)/205.)*ease((2300.-m)/245.);
}
inline double terminalRoad(double m){
    return -13.6*ease((m-3375.)/450.)-66.*ease((m-3900.)/450.);
}
inline double returnRoad(double m){
    // At the eastern junction the returning train leaves the shared pair.
    if(m<1450.)return 0.;
    if(m<1795.)return freightDown(m)*ease((m-1450.)/345.);
    return freightDown(m)*ease((3700.-m)/325.);
}
inline double way(double m,int i){
    if(m<3375.)return i?freightDown(m):freightUp(m);
    return terminalRoad(m)+4.32*i;
}
inline double yard(double m,int i){
    // Keep the diverging roads in order. Each turnout leaves the previous
    // siding rather than crossing it to get to the outside of the fan.
    double y=-12.*ease((m-3900.)/150.);
    for(int r=1;r<=i;++r)y-=4.6*ease((m-4025.-50.*(r-1))/175.);
    return y;
}
// Looking towards Ogimachi: freight is on the left at Showa. Both roads
// briefly meet south of the platform, then the yard opens on the right.
inline double tsurumiFreight(double m){
    return -(4.6+10.*ease((5887.5-m)/200.))*ease((m-5325.)/275.)*ease((6562.5-m)/125.)
        +11.5*ease((m-6587.5)/175.);
}
inline constexpr double ChigasakiTracks[]={14.3,23.98,28.48,38.16};
inline constexpr double ChigasakiPlatforms[]={19.14,33.32};
}
