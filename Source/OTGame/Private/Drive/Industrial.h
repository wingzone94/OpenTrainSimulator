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
// Looking towards Hama-Kawasaki, the Nambu main line is on the left.
// The two freight roads on the right fan out from the Shitte shortcut.
inline constexpr double ShitteBuffer=-80.,ShitteIsland=-4.84,ShitteSide=-18.84;
inline double shitteMain(double m,int i){
    return -9.68-4.32*i-105.*ease((m-125.)/475.);
}
inline double shitteGoods(double m,int i){
    const double common=4.4*ease((312.5-m)/125.);
    return common+4.4*i*ease((m+287.5)/125.)*ease((187.5-m)/125.);
}
inline constexpr double TokaidoUnder=637.5,KeikyuUnder=1062.5;
inline bool underpass(double m){
    return std::abs(m-TokaidoUnder)<18. || std::abs(m-KeikyuUnder)<18.;
}
// The Anzen station entrance lies north of the down line. A single
// pedestrian crossing leads to the west end of the island.
inline constexpr double AnzenWalk=3526.5;
// Distance between Asano tracks 1 and 3. The station sits in the fork.
inline double asanoSplit(double m){
    return 24.*ease((m-2712.5)/225.)+92.*ease((m-2862.5)/425.);
}
inline double asanoMainUp(double m){
    return 4.+5.68*ease((m-2741.)/173.)*ease((3199.-m)/173.);
}
inline double anzenFreight(double m,double up,int i){
    const double lead=(up+4.6)*ease((m-2662.5)/175.)*ease((5000.-m)/187.5);
    double y=lead;
    for(int n=1;n<=i;++n)y+=4.6*ease((m-3225.-62.5*n)/125.)*ease((3975.-37.5*n-m)/125.);
    return y;
}
inline double okawaBranch(double m,double up){
    return anzenFreight(m,up,0)+86.*ease((m-4000.)/475.);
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
inline constexpr double TsurumiHama=5262.5, HamaSpacing=65.16;
inline constexpr double HamaDelta=TsurumiHama-HamaStop;
// Looking towards Ogimachi: freight is on the left at Showa. Both roads
// briefly meet south of the platform, then the yard opens on the right.
inline double tsurumiFreight(double m){
    return -(4.6+10.*ease((m-5350.)/175.)*ease((5950.-m)/175.))*ease((m-5000.)/150.)*ease((6562.5-m)/125.)
        +11.5*ease((m-6587.5)/175.);
}
inline double hamakawasakiSiding(double m){
    return tsurumiFreight(m)-4.6*ease((m-5125.)/100.)*ease((5912.5-m)/125.);
}
inline constexpr double YardStart=3900.,YardEnd=4600.;
inline constexpr double fanStart(int i){return 4025.+50.*(i-1);}
inline constexpr double fanEnd(int i){return 4575.-25.*i;}
inline double yard(double m,int i){
    // One common lead in the two cab frames. Join the freight siding, not
    // the passenger island. Switches close in reverse order approaching it.
    double y=-14.25*ease((m-YardStart)/150.);
    y+=(HamaSpacing+hamakawasakiSiding(m+HamaDelta)-y)*ease((m-4187.5)/(YardEnd-4187.5));
    for(int r=1;r<=i;++r)y-=4.6*ease((m-fanStart(r))/125.)*ease((fanEnd(r)-m)/125.);
    return y;
}
inline constexpr double ChigasakiTracks[]={14.3,23.98,28.48,38.16};
inline constexpr double ChigasakiPlatforms[]={19.14,33.32};
}
