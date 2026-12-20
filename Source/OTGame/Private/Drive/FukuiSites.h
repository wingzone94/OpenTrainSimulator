#pragma once
#include "BranchTrack.h"
#include "Hapi.h"

namespace ot::rail::hokuriku {
// Passenger faces in the Tsuruga to Daishoji direction, irrespective of
// service. No Shinkansen/Obama line tracks or freight-only yards in this plan.
using B=BranchTrack;
inline constexpr B::Shape Layouts[]={
    B::ThreeIslands,B::Opposed,B::SideIsland,B::Opposed,B::IslandSide,  // 敦賀〜南条
    B::Opposed,B::Opposed,B::SideIsland,B::SideIsland,B::Island,        // 王子保〜北鯖江
    B::IslandSide,B::Opposed,B::FourRoads,B::Opposed,B::Island,        // 大土呂〜春江
    B::IslandSide,B::IslandSide,B::Island,B::Island,B::SideIsland      // 丸岡〜大聖寺
};
constexpr int Count=int(std::size(Layouts));
static_assert(Count==std::size(game::hapi::Stops),"Hapi-line order");
inline sagami::Plan layout(int index){
    auto p=B::platform(Layouts[index],index);
    if(index==0){
        // The outbound rapid uses the other side of the first island.
        // Retain sorted roads, with the departure rail still at y=0.
        const double shift=p.tracks[1];
        for(int i=0;i<p.roads;++i)p.tracks[i]-=shift;
        for(int i=0;i<p.platforms;++i)p.slabs[i]-=shift;
        for(int i=0;i<p.faces;++i)p.edges[i]-=shift;
        p.own=1;p.right=false;
    }
    return p;
}
// The sampled channel is at 53.20-53.25 km. Include both banks in the
// steelwork. This is a scene estimate, independent of the train's physics.
inline bool river(double m){return m>=53150. && m<53275.;}
inline bool snowRoof(double m){return m>=16000. && m<16075.;}
inline double raised(double m){
    const double t=std::clamp(std::min(m-52300.,55600.-m)/770.,0.,1.);
    return 8.15*t*t*(3.-2.*t);
}
inline int sections(int index){
    if(!index || index==12)return 13;
    if(index==6)return 6;
    return Layouts[index]==B::Opposed?8:10;
}
struct Approach {
    sagami::Plan plan;
    double influence;
    double lateral(int road)const{
        const double base=road<=plan.own?0.:4.;
        return base+(plan.tracks[road]-base)*influence;
    }
    double far()const{return lateral(plan.other);}
    double bound(bool right)const{
        const double base=right?6.:-2.;
        return base+((right?plan.outer():plan.left())-base)*influence;
    }
};
inline Approach at(double m){
    const auto& stops=game::hapi::Stops;
    int i=0;
    while(i<Count-1 && m>.5*(stops[i].m+stops[i+1].m))++i;
    const double d=m-stops[i].m;
    const double outside=std::max(d-43.,-d-20.*sections(i)-54.);
    const double scale=!i?515.:(i==12?335.:237.);
    const double f=std::clamp(1.-outside/scale,0.,1.);
    return {layout(i),f*f*(3.-2.*f)};
}
} // namespace ot::rail::hokuriku
