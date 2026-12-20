#pragma once
#include "BranchLand.h"
#include <cstdint>

namespace ot::rail::lots {
// A neighbourhood is keyed by the physical 25 m strip, including on the
// eastbound run. Never let a change to draw distance move the row of houses.
struct Plot {
    int strip,side;
    char near,far;
    bool water;
    uint32_t seed()const{
        const uint32_t n=uint32_t(strip+3072)*747796405u+(side<0?213133u:472903u);
        const uint32_t r=((n>>((n>>28u)+4u))^n)*277803737u;
        return (r>>22u)^r;
    }
    bool woods()const{return near=='g' || near=='p';}
    bool meadow()const{return near=='f' || near=='p';}
    bool factory()const{return near=='i';}
    bool highStreet()const{return near=='c';}
    bool occupied()const{return near=='r' || near=='c' || near=='i';}
    bool waterSide()const{return near=='w';}
};
inline Plot site(const Surrounding& land,double m,int side){
    return {int(std::floor(m/25.)),side,land.side(m,side),land.side(m,side,true),land.wet(m)};
}
inline Plot sagami(double m,int side,bool east){
    return site(cover("so"),east?24600.-m:m,east?-side:side);
}
inline Plot hokuriku(double m,int side){return site(cover("hp"),m,side);}
} // namespace ot::rail::lots
