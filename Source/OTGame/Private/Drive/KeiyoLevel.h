#pragma once
#include "BranchLines.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace ot::rail {
// Makuhari-Toyosuna. Track 1 towards Soga runs at grade, track 2 towards
// Tokyo on the original viaduct. Dimensions of the approach are estimated.
struct KeiyoLevel {
    static constexpr double Difference=7.36;
    double centre=0.;
    bool active=false,up=false;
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
