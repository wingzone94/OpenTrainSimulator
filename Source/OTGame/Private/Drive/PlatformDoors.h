#pragma once
#include "PlatformSites.h"
#include "ConsistDatums.h"
#include <algorithm>

namespace ot::game::doors {
// Coordinates in metres relative to the fixed (increasing-axis) stop board.
// Positive car indices refer to real cars in this run, not to spare gates.
struct Bay {
    double x=0.;
    int car=-1,door=-1;
    bool serves()const {return car>=0 && door>=0;}
};
struct Rope {
    double a=0.,b=0.;
    int car=-1;
};
struct Layout {
    std::vector<Bay> bays;
    std::vector<Rope> ropes;
    int served=0;
};
inline double smooth(double f) {
    f=std::clamp(f,0.,1.);
    return f*f*(3.-2.*f);
}
inline bool aligned(rail::GateSite site,bool down,double head) {
    return !site.kind || std::abs(head-site.stop(down))<=(site.sliding()?.75:2.001);
}
inline bool callAt(rail::GateSite site,const data::Service& svc) {
    if(!site.kind)return false;
    const char* target=site.sliding()?"shin_koiwa":site.kind==ot::rail::GateSite::RopeSide?"na_terminal2":"narita_airport";
    for(const auto& c:svc.calls)
        if(c.nodeId==target)return true;
    return false;
}
inline Layout plan(const std::vector<data::PhysicalCar>& physical,bool down,bool sliding,size_t platformCars=15) {
    const auto cars=renderConsist(physical);
    Layout out;
    if(cars.empty())return out;
    const double sign=down?-1.:1.;
    auto axis=[=](double v){return (down?-245.:0.)+sign*v;};
    auto add=[&](double x,int car,int door) {
        out.bays.push_back({x,car,door});
        if(car>=0 && door>=0)++out.served;
    };
    if(sliding)out.bays.reserve(56);else out.ropes.reserve(15);
    for(size_t i=0;i<cars.size();++i) {
        const auto& c=cars[i];
        if(!sliding) {
            out.ropes.push_back({std::min(axis(c.tail),axis(c.nose)),std::max(axis(c.tail),axis(c.nose)),int(i)});
            ++out.served;
            continue;
        }
        const auto& g=c.layout.geometry();
        for(int k=0;k<g.portals;++k)add(axis(c.door(k)),int(i),k);
        const auto vehicle=physical[i].series;
        const bool oldThree=vehicle==data::TrainSeries::Series113 || vehicle==data::TrainSeries::Series113_Okayama;
        if(oldThree && !c.layout.green() && g.portals==3) {
            // Fictional 113 compatibility. Three matched openings and one
            // permanently closed bay per ordinary car. Do not modify the FBX,
            // three-door car data or the two single-leaf Green car portals.
            // Place the spare in the Chiba-side interval.
            const double centre=axis(c.door(1));
            const double end=std::max(axis(c.door(0)),axis(c.door(2)));
            add((centre+end)*.5,int(i),-1);
        }
    }
    // Short trains leave the unused length of their platform shut.
    // Southbound eleven-car services stop 245 m before the other marker.
    // There are two car lengths of spare equipment at either end.
    auto spare=[&](double a) {
        if(sliding)for(double delta:{2.8,7.6,12.4,17.2})add(a+delta,-1,-1);
        else out.ropes.push_back({a,a+20.,-1});
    };
    double left=std::min(axis(0.),axis(cars.back().tail));
    double right=std::max(axis(0.),axis(cars.back().tail));
    for(size_t n=cars.size();n<platformCars;++n) {
        if(!down || left+20.*platformCars>20.-right) {left-=20.;spare(left);}
        else {spare(right);right+=20.;}
    }
    std::sort(out.bays.begin(),out.bays.end(),[](const Bay& a,const Bay& b){return a.x<b.x;});
    std::sort(out.ropes.begin(),out.ropes.end(),[](const Rope& a,const Rope& b){return a.a<b.a;});
    return out;
}
} // namespace ot::game::doors
