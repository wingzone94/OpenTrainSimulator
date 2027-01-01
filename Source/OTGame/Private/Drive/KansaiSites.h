#pragma once
#include "BranchLines.h"
#include <algorithm>

namespace ot::rail::kansai {
using Route=game::expansion::Route;
inline constexpr bool active(Route r){return r>=Route::PilotZE && r<=Route::PilotZR;}
inline constexpr bool towardsNagoya(Route r){return (int(r)-int(Route::PilotZE))%2!=0;}
// Common chain shared by ordinary, rapid and Kasuga, on game metres
// from Nagoya. The 25 m rounding of joined paths is retained.
inline double chain(Route r,double length,double along){
    if(!active(r))return -1.;
    const double x=towardsNagoya(r)?length-along:along;
    if(r==Route::PilotZG || r==Route::PilotZH)return x+60350.;
    if(r==Route::PilotZI || r==Route::PilotZJ || r>=Route::PilotZO)return x+120900.;
    return x;
}
inline bool largeSpan(double x){
    return (x>=17800. && x<18675.) || (x>=21150. && x<22150.);
}
inline bool kizu(double x){return x>=111825. && x<112000.;}
// 25 m low truss, 75 m through truss, 25 m low truss and 50 m of
// girders. Distances are rounded to the landscape's 25 m grid.
inline double kizuHeight(double x){
    if(!kizu(x) || x>=111950.)return 0.;
    return x>=111850. && x<111925.?7.7:2.85;
}
inline bool namba(Route r){return r==Route::PilotZI || r==Route::PilotZJ || r==Route::PilotZO || r==Route::PilotZP;}
inline double toNamba(Route r,double length,double along){return towardsNagoya(r)?along:length-along;}
inline double buffer(Route r,double length){return towardsNagoya(r)?-215.:length+15.;}
inline double correction(Route r,double length,double along){
    const double u=std::clamp((1275.-toNamba(r,length,along))/1000.,0.,1.);
    return -14.72*u*u*(3.-2.*u);
}
inline void scenery(double x,char& left,char& right,char& base){
    if(x<0.)return;
    if(largeSpan(x) || kizu(x)){base='w';left='g';right='g';return;}
    if(x<60350.){
        if(x<8500.){left='c';right=x<3200.?'c':'i';base='v';}
        else if((x>=9500. && x<16100.) || x>=44800.){left='f';right='r';}
        else if(x>=30900. && x<41700.){left='i';right='r';}
        else if(x>=23100. && x<25100.){left='c';right='c';}
    }else if(x<120900.){
        if(x>=86000. && x<95800.){left='f';right=x>93900.?'i':'r';}
        if(x>=107000. && x<119000.){left='g';right='g';}
    }else{
        const double y=x-120900.;
        if(y<8400. || (y>=15800. && y<27000.)){left='f';right='r';}
        if(y>=29200. && y<36000.){left='g';right='g';}
        if((y>=11800. && y<14000.) || (y>=45300. && y<53450.))base='v';
    }
}
} // namespace ot::rail::kansai
