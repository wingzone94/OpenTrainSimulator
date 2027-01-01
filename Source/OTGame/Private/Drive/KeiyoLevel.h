#pragma once
#include "BranchLines.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace ot::rail {
// Shore-side road. Chainage in game metres from Tokyo. The approach
// grades blend into the surrounding streets outside the two river spans.
struct KeiyoRoad {
    static constexpr double Begin=8100.,End=12300.,Ramp=400.;
    static constexpr bool covers(double x){return x>=Begin && x<End;}
    static double lift(double x){
        const double u=std::clamp(std::min(x-Begin,End-x)/Ramp,0.,1.);
        return 6.25*u*u*(3.-2.*u);
    }
};
// Makuhari-Toyosuna. Track 1 towards Soga runs at grade, track 2 towards
// Tokyo on the original viaduct. Dimensions of the approach are estimated.
struct KeiyoLevel {
    static constexpr double Difference=7.36;
    double centre=0.;
    bool active=false,up=false;
    static constexpr double YardHalf=575.;
    double yardEnd(bool last)const{return centre+(last?YardHalf:-YardHalf);}
    double yardSide(int road,double opposite)const{
        return .5*opposite+(up?1.:-1.)*(23.+5.*road);
    }
    static KeiyoLevel forRoute(game::expansion::Route route){
        namespace ex=game::expansion;
        if(!ex::pilot(route))return {};
        static const auto sites=[]{
            std::array<KeiyoLevel,std::size(ex::Pilots)> out{};
            for(const auto& c:ex::Pilots)for(int i=0;i<c.count;++i){
                if(std::string_view(c.stops[i].id)!="rc4_z0_270")continue;
                const int n=int(c.route)-int(ex::Route::PilotZ0);
                out[n]={c.stops[i].m-100.,true,n%2!=0};
            }
            return out;
        }();
        return sites[int(route)-int(ex::Route::PilotZ0)];
    }
    double rise(double m)const{
        if(!active)return 0.;
        const double u=std::clamp((725.-std::abs(m-centre))/550.,0.,1.);
        return Difference*u*u*(3.-2.*u);
    }
    double ownDrop(double m)const{return up?0.:rise(m);}
    double otherOffset(double m)const{return up?-rise(m):rise(m);}
};
}
