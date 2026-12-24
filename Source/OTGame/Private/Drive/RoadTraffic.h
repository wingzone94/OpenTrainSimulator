#pragma once
#include "Alignment.h"
#include "CrossingLevel.h"
#include "BranchLand.h"
#include "GroundLevel.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Road vehicles beside the line. A pure function of the road, the train
// position and the simulation tick, so pause, replay and photo runs repeat.
namespace ot::road {
enum Vehicle {Kei,Compact,Sedan,Taxi,Van,Truck,BusKanachu,BusYokohama,BusEnoden,BusSotetsu,VehicleCount};
inline constexpr const char* Names[VehicleCount]={"Kei","Compact","Sedan","Taxi","Van","Truck",
    "BusKanachu","BusYokohama","BusEnoden","BusSotetsu"};
inline constexpr double Length[VehicleCount]={3.39,3.95,4.6,4.4,4.7,4.72,10.9,10.9,10.9,10.9};
inline constexpr bool bus(int v){return v>=BusKanachu;}

enum class Way {Under,Over,Level};
// Operators whose buses run on the roads of a section, as a bit set.
enum Operator:unsigned {Kanachu=1,Yokohama=2,Enoden=4,Sotetsu=8};
struct Site {
    double m=0;            // journey metre of the crossing point
    Way way=Way::Level;
    float skew=0;          // degrees away from a square crossing
    float centre=0;        // lateral origin of the road, metres
    float road=0;          // surface above rail level
    float half=0;          // drawn road on each side of the origin
    float ramp=0;          // length of a 10 percent approach beyond it
    float reach()const{return half+ramp;}
    double drop(double along)const{return .1*std::max(0.,std::abs(along)-half);}
    float lane=1.62f;      // lane centre from the road centre
    float speed=10.5f;     // m/s
    float stop=0;          // level crossings: stop line from the origin
    unsigned buses=0;
    std::uint32_t seed=0;
};
struct Car {int vehicle=0;double along=0;int dir=1;float lane=0;bool moving=false;};

inline std::uint32_t mix(std::uint32_t a,std::uint32_t b){
    std::uint32_t h=a*0x9E3779B1u^(b+0x7F4A7C15u);
    h^=h>>15;h*=0x85EBCA77u;h^=h>>13;h*=0xC2B2AE3Du;h^=h>>16;
    return h;
}
inline double unit(std::uint32_t h){return double(h&0xffffffu)/16777216.;}

inline int pick(const Site& road,std::uint32_t h){
    if(road.buses && h%6==0){
        int options[4],n=0;
        for(int i=0;i<4;++i)if(road.buses&(1u<<i))options[n++]=BusKanachu+i;
        return options[(h>>8)%unsigned(n)];
    }
    // Small cars and people carriers dominate ordinary Japanese roads.
    static constexpr int Mix[]={Kei,Kei,Kei,Compact,Compact,Compact,Sedan,Sedan,Van,Van,Truck,Taxi};
    return Mix[(h>>4)%std::size(Mix)];
}
inline constexpr double Slot=34.;

// Calls add(Car) for every vehicle on the drawn road.
template<class F> void visit(const Site& road,std::int64_t tick,F add){
    if(road.way==Way::Level){
        // The bars are down for the driver's own train: short queues wait.
        for(int dir:{-1,1}){
            const std::uint32_t h=mix(road.seed,dir>0?17u:29u);
            const int waiting=int(h%4u);
            double front=road.stop;
            for(int k=0;k<waiting;++k){
                const int v=pick(road,mix(h,unsigned(k+1)));
                const double centre=front+.5*Length[v];
                if(centre+.5*Length[v]>road.half)break;
                add(Car{v,-dir*centre,dir,road.lane,false});
                front+=Length[v]+1.6+1.1*unit(mix(h,unsigned(k+71)));
            }
        }
        return;
    }
    const double seconds=double(tick)/60.;
    for(int dir:{-1,1}){
        const std::uint32_t h=mix(road.seed,dir>0?3u:5u);
        const double speed=road.speed*(.93+.14*unit(h));
        const double moved=speed*seconds+Slot*unit(mix(h,1));
        // The slot index belongs to a vehicle, which keeps its model and gap.
        const auto newest=std::int64_t(std::floor((moved+road.reach())/Slot));
        const auto oldest=std::int64_t(std::ceil((moved-road.reach())/Slot))-1;
        for(auto k=oldest;k<=newest;++k){
            const std::uint32_t c=mix(h,std::uint32_t(k)*2654435761u);
            if(c%100u<38u)continue;
            const int v=pick(road,mix(c,9));
            const double along=moved-double(k)*Slot-9.*unit(mix(c,4));
            if(std::abs(along)+.5*Length[v]>road.reach())continue;
            add(Car{v,dir*along,dir,road.lane,true});
        }
    }
}
inline std::vector<Car> cars(const Site& road,std::int64_t tick){
    std::vector<Car> out;
    visit(road,tick,[&](const Car& c){out.push_back(c);});
    return out;
}

// Operators by section. Only the four modelled liveries are used, and only
// where those companies run; other regions get private cars and lorries.
inline unsigned negishiBuses(double m){return m<2500.?Kanachu|Enoden:m<7200.?Kanachu|Yokohama|Enoden:Yokohama;}
inline unsigned yokosukaBuses(double chainage){return chainage>13500.?(chainage>17000.?Kanachu|Enoden:Enoden):0u;}

// Every road crossing in the drawn part of a branch line, in track order.
inline std::vector<Site> branchSites(const rail::BranchTrack& line,double from,double to){
    std::vector<Site> out;
    if(!line.info)return out;
    const auto& land=rail::cover(line.info->key);
    const bool negishi=line.kind()==rail::BranchRoute::Negishi,airport=line.kind()==rail::BranchRoute::Airport;
    const bool uno=game::expansion::uno(line.kind());
    const auto seed=std::uint32_t(int(line.kind())*7919);
    const auto below=[&](double m){
        const double deep=negishi?0.:rail::ground::drop(line,m);
        return .23f-float(deep>0.?deep:rail::ground::Viaduct);
    };
    // Same 25 m strips and the same predicates as BuildBranchLand.inl.
    for(double a=std::floor(from/25.)*25.;a<to;a+=25.){
        const double m=a+12.5,along=line.local(m);
        if(along<0.)continue;
        const int stop=line.nearest(m);
        const double distance=line.mark(stop)-m;
        const bool platform=distance>=-35. && distance<line.cars()*20.+35.;
        const bool station=distance>=-195. && distance<line.cars()*20.+195.;
        const auto* grade=rail::nearestGrade(line.info->key,along);
        const float left=float(line.edge(m,false)),right=float(line.edge(m,true));
        Site s;
        s.seed=mix(seed,std::uint32_t(int(along)));
        s.buses=negishi?negishiBuses(along):0u;
        if(grade && grade->inStrip(along)){
            if(grade->kind==rail::Grade::RailOver)continue;
            s.m=m+grade->m-along;s.skew=grade->skew;
            if(grade->expressway){s.speed=22.f;s.lane=3.1f;s.buses=0;}
            if(grade->above()){
                s.way=Way::Over;s.centre=.5f*(left+right);
                const double span=right-left+2.12,c=std::cos(s.skew*rail::Rad);
                s.half=float(23.5*std::max(1.55,(.5*span+11.15)/(9.9*c)));
                s.road=9.28f+(platform?1.89f:0.f);
                s.ramp=10.f*(s.road+.24f);
            }else{
                s.way=Way::Under;s.half=54.f;s.road=below(m);
                if(!negishi)s.m=m+rail::ground::shift(*grade,along);
            }
            out.push_back(s);
        }else if(!grade && !platform && !station && !land.wet(along)){
            const double down=game::expansion::fromOkayama(line.kind(),m);
            const bool raised=land.deck(along) || land.raised(along) ||
                (negishi && ((m>10250. && m<13750.) || m>18150.)) ||
                (uno && ((down>545. && down<4870.) || (down>14100. && down<16100.)));
            const double other=line.opposite(m);
            s.m=m;
            if(raised){
                if(negishi?!land.deck(along):!rail::ground::street(land,along))continue;
                s.way=Way::Under;s.half=54.f;s.road=below(m);
            }else if(!land.crossing(along) || rail::ground::newUsui(line,m))continue;
            else if(negishi || (airport && along<7700.) || (uno && down<1410.)){
                s.way=Way::Over;s.skew=3.7f;s.centre=float(.5*other);s.half=24.6f;s.road=9.28f;
            }else{
                s.way=Way::Level;s.centre=float(.5*other);s.road=.237f;
                s.stop=float(.5*other+5.6);s.half=float(.5*other+28.);
            }
            out.push_back(s);
        }
    }
    return out;
}
// The Yokosuka line section uses measured chainages instead of land strips.
inline std::vector<Site> coastalSites(const rail::Alignment& line,double from,double to){
    std::vector<Site> out;
    const double offset=line.chainage(0.);
    const auto inside=[&](double m){return m>=from && m<to;};
    for(double x:rail::Crossings)if(inside(x-offset) && !rail::bore(x)){
        const double other=std::max(0.,rail::road2(x));
        Site s;s.m=x-offset;s.centre=float(.5*other);s.road=.237f;s.stop=float(.5*other+5.6);
        s.half=float(.5*other+15.4);s.buses=yokosukaBuses(x);s.seed=mix(577u,std::uint32_t(int(x)));
        out.push_back(s);
    }
    for(double x:rail::Overpasses)if(inside(x-offset)){
        Site s;s.m=x-offset;s.way=Way::Over;s.skew=x==935.?-8.f:6.f;s.road=9.28f;s.half=23.5f;
        s.buses=yokosukaBuses(x);s.seed=mix(577u,std::uint32_t(int(x)));
        out.push_back(s);
    }
    return out;
}
} // namespace ot::road
