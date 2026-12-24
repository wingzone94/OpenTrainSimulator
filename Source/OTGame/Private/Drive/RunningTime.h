#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Several legs of the game are shorter than the real line, while their times
// were the real ones. A train then has to creep. Replace only times that are
// far longer than the leg needs; dwell times and well timed legs stay.
namespace ot::game::running {
inline constexpr double Power=.62,Braking=.66,Reserve=1.10,Extra=12.,Loose=1.25,Step=10.;

// Shortest practical time over one leg below every limit, on a 10 m grid.
inline double shortest(const std::vector<data::SpeedBand>& bands,double from,double to){
    const int n=std::max(2,int(std::ceil((to-from)/Step)));
    const double h=(to-from)/n;
    std::vector<double> v(size_t(n)+1,1.e3);
    for(int i=0;i<=n;++i)for(const auto& b:bands)
        if(from+i*h>=b.startM-1.e-6 && from+i*h<=b.endM+1.e-6)v[size_t(i)]=std::min(v[size_t(i)],b.limitMps*.97);
    v.front()=v.back()=0.;
    // Traction falls off with speed, as with a real motor car.
    for(int i=0;i<n;++i){
        const double a=Power*std::min(1.,12./std::max(1.,v[size_t(i)]));
        v[size_t(i)+1]=std::min(v[size_t(i)+1],std::sqrt(v[size_t(i)]*v[size_t(i)]+2*a*h));
    }
    for(int i=n;i>0;--i)v[size_t(i)-1]=std::min(v[size_t(i)-1],std::sqrt(v[size_t(i)]*v[size_t(i)]+2*Braking*h));
    double t=0.;
    for(int i=0;i<n;++i)t+=2*h/std::max(.5,v[size_t(i)]+v[size_t(i)+1]);
    return t;
}
// Whole 5 s, as in a working timetable.
inline int planned(double least){return int(std::ceil((least*Reserve+Extra)/5.))*5;}

inline bool fit(const data::ScenarioBundle& pack,data::Service& train){
    const auto path=std::find_if(pack.paths.begin(),pack.paths.end(),[&](const auto& p){return p.id==train.pathId;});
    if(path==pack.paths.end())return false;
    std::vector<double> at{0.};
    for(const auto& id:path->edgeIds){
        const auto e=std::find_if(pack.edges.begin(),pack.edges.end(),[&](const auto& x){return x.id==id;});
        if(e==pack.edges.end())return false;
        at.push_back(at.back()+e->lengthM);
    }
    int earlier=0;
    for(size_t i=1;i<train.calls.size();++i){
        auto& call=train.calls[i];
        const auto& last=train.calls[i-1];
        if(size_t(last.vertex)>=at.size() || size_t(call.vertex)>=at.size())return false;
        call.arrS-=earlier;call.depS-=earlier;
        const int given=int(call.arrS-last.depS);
        const int need=planned(shortest(train.speedBands,at[size_t(last.vertex)],at[size_t(call.vertex)]));
        if(given>need*Loose){
            call.arrS-=given-need;call.depS-=given-need;earlier+=given-need;
        }
    }
    return true;
}
}
