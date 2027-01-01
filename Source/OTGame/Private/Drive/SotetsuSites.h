#pragma once
#include "Sotetsu.h"
#include <algorithm>
#include <cmath>
#include <string_view>

// Stop positions stay in the existing driver-relative distance frame.
// Lateral coordinates increase to the driver's right. Track 0 below is a
// geometry slot, not a passenger-facing number. See docs/SotetsuPlatforms.md.
namespace ot::rail::sagami {
// Shared physical stations on the current through lines. The old
// Sakuragicho service uses qs_* and predates the sliding platform gates.
inline constexpr bool modernGates(std::string_view id){
    return id=="sk_ebina" || id=="sk_shinyokohama" || id=="sk_shintsunashima" ||
        id=="sk_hiyoshi" || id=="tq_hiyoshi" || id=="mg_hiyoshi" ||
        id=="sk_nakameguro" || id=="tq_nakameguro";
}
// Outbound chainage of the Odakyu fan. The two displayed sets end at
// 200 m and 215 m. Keep every point clear of their coupled ends.
inline constexpr double yardEnd(int track){
    return track==1 || track==3?175.:track==5?300.:track==6?400.:track==4?500.:575.;
}
inline constexpr int yardOutside(double e){
    return e>=-25. && e<yardEnd(6)?6:e>=yardEnd(6) && e<yardEnd(4)?4:e<yardEnd(3)?3:2;
}
template<class Raw>
inline double yardRoad(double e,int track,const Raw& raw){
    if(track<4)return raw(track);
    const double t=std::clamp((e-yardEnd(track))/(track==5?75.:100.)+1.,0.,1.);
    const double weight=t*t*(3.-2.*t);
    return raw(track)*(1.-weight)+raw(track==4?2:4)*weight;
}
enum class Shape { Opposed, Island, TwoIslands, Terminal };
enum class Level { Surface, Viaduct, Subway, TerminalHall };
struct Pattern {
    Shape shape;
    Level level;
    int west,east; // normal roads towards Ebina and Yokohama
    int canopyStart,canopyEnd; // 20 m bays, counted from the Yokohama end
};
inline constexpr Pattern Patterns[]={
    {Shape::Terminal,Level::TerminalHall,2,3,0,11}, // Yokohama
    {Shape::Island,Level::Surface,1,2,0,9},
    {Shape::Island,Level::Surface,1,2,2,11},
    {Shape::Opposed,Level::Viaduct,1,2,0,11},
    {Shape::TwoIslands,Level::Viaduct,2,3,0,11},
    {Shape::Opposed,Level::Surface,1,2,0,8},
    {Shape::Opposed,Level::Surface,1,2,3,11},
    {Shape::TwoIslands,Level::Surface,2,3,0,11}, // Nishiya
    {Shape::Opposed,Level::Surface,1,2,2,11},
    {Shape::TwoIslands,Level::Surface,1,4,0,11}, // Futamata-gawa
    {Shape::Opposed,Level::Surface,1,2,0,8},
    {Shape::Opposed,Level::Surface,1,2,0,11},
    {Shape::TwoIslands,Level::Surface,2,3,1,10}, // Seya
    {Shape::Island,Level::Subway,1,2,0,11},
    {Shape::Island,Level::Surface,1,2,1,10},
    {Shape::Opposed,Level::Surface,1,2,2,11},
    {Shape::TwoIslands,Level::Surface,1,3,0,10},
    {Shape::Island,Level::TerminalHall,1,2,0,11}
};
constexpr int Count=int(sizeof(Patterns)/sizeof(*Patterns));
static_assert(Count==int(sizeof(game::sotetsu::Stops)/sizeof(game::sotetsu::Stops[0])), "Station map mismatch");
inline double stop(int index,bool east) {
    const double m=game::sotetsu::Stops[index].m;
    return east?24600.-m:m;
}
struct Plan {
    int index=0,roads=0,platforms=0,own=0,other=1,faces=0;
    bool right=false;
    double tracks[12]={},slabs[8]={},edges[16]={};
    int ownFaces=0; // of our own railway, where another one stops alongside
    double nearEdge() const {return (right?1.:-1.)*1.97;}
    bool serves(int i)const{return std::abs(edges[i]-nearEdge())<.001;}
    double left()const{
        double v=tracks[0]-2.;
        for(int i=0;i<roads;++i)v=std::min(v,tracks[i]-2.);
        for(int i=0;i<platforms;++i)v=std::min(v,slabs[i]-3.18);
        return v;
    }
    double outer()const{
        double v=tracks[0]+2.;
        for(int i=0;i<roads;++i)v=std::max(v,tracks[i]+2.);
        for(int i=0;i<platforms;++i)v=std::max(v,slabs[i]+3.18);
        return v;
    }
};
inline Plan layout(int index,bool east,bool local){
    const auto& spec=Patterns[index];
    Plan p;p.index=index;
    const double width=index==13?11.6:9.68;
    if(spec.shape==Shape::Opposed){
        p.roads=2;p.platforms=2;p.tracks[1]=4.;
        p.slabs[0]=-4.84;p.slabs[1]=8.84;
    }else if(spec.shape==Shape::Island){
        p.roads=2;p.platforms=1;p.tracks[1]=width;
        p.slabs[0]=width*.5;p.right=true;
    }else if(spec.shape==Shape::TwoIslands){
        int w=spec.west,e=spec.east;
        if(index==4 && local){w=1;e=4;} // stop in the outer loops at Hoshikawa
        p.roads=4;p.platforms=2;
        p.own=east?4-e:w-1;p.other=east?4-w:e-1;
        p.right=p.own==0;
        p.tracks[1]=width;p.tracks[2]=width+4.;p.tracks[3]=2.*width+4.;
        p.slabs[0]=width*.5;p.slabs[1]=1.5*width+4.;
    }else{
        // Four alternating arrival/boarding platforms at the three stub
        // tracks. Service roads are game assignments, not timetable data.
        p.roads=3;p.platforms=4;
        p.own=east?(local?1:0):(local?0:1);
        p.other=p.own+1;p.right=p.own==1;
        for(int i=0;i<3;++i)p.tracks[i]=i*width;
        for(int i=0;i<4;++i)p.slabs[i]=(i-.5)*width;
    }
    const double shift=p.tracks[p.own];
    for(int i=0;i<p.roads;++i)p.tracks[i]-=shift;
    for(int i=0;i<p.platforms;++i){
        p.slabs[i]-=shift;
        for(int k=0;k<p.roads;++k){
            const double gap=p.slabs[i]-p.tracks[k];
            if(std::abs(gap)<=5.81)p.edges[p.faces++]=p.tracks[k]+(gap>0.?1.97:-1.97);
        }
    }
    p.ownFaces=p.faces;
    return p;
}
inline int closest(double m,bool east){
    // Both ends of a 200 m train must see the same selected track.
    const double key=east?24600.-(m+97.):m+97.;
    int i=0;
    while(i+1<Count && key>.5*(game::sotetsu::Stops[i].m+game::sotetsu::Stops[i+1].m))++i;
    return i;
}
inline double spread(double rel){
    const double d=std::max(-210.-rel,rel-14.);
    const double t=std::clamp(1.-d/176.,0.,1.);
    return t*t*(3.-2.*t);
}
struct Approach {
    Plan plan;
    double rel,amount;
    double y(int road)const{
        if(road==plan.own)return 0.;
        const double base=2*road>=plan.own+plan.other?4.:0.;
        return base+(plan.tracks[road]-base)*amount;
    }
    double extra(double d,int road)const{
        Approach edge{plan,rel+d,spread(rel+d)};
        return edge.y(road);
    }
    double left()const{return -2.+(plan.left()+2.)*amount;}
    double right()const{return 6.+(plan.outer()-6.)*amount;}
};
inline Approach at(double m,bool east,bool local){
    const int i=closest(m,east);
    const double rel=m-stop(i,east);
    return {layout(i,east,local),rel,spread(rel)};
}
} // namespace ot::rail::sagami
