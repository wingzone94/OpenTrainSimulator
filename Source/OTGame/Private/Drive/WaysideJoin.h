#pragma once
#include "BranchLand.h"
#include <cmath>

namespace ot::rail::wayside {
// Decorative elevated rail, relative to the running rail. Spread the
// former binary datum over 14 strips *on raised land*. A single wet
// strip within a long viaduct must not create a 10 m peak.
inline double deckZ(const Surrounding& land,double joint){
    constexpr int N=14;
    for(int i=0;i<N;++i)for(int sign:{-1,1}){
        const double m=joint+sign*(12.5+25.*i);
        if(!land.raised(m) && !land.wet(m))return 11.38-10.28*i/N;
    }
    return 1.10;
}
// Use the shared chainage at both ends. Only extrapolate the first or
// last half-strip of an open run. Keep separate runs on separate sides.
inline float deckY(std::string_view key,double joint,int side,float fallback,double edge){
    float y=fallback;
    if(!besideDeck(key,joint,side,y))y=fallback;
    return side*std::max(side*y,float(side*edge+6.));
}
struct Rim { double a,b; };
// Stations widen on approach. Keep the same offsets as the sampled
// track envelope. Do not pull a wall diagonally through an abrupt
// change such as the start of a freight yard or a custom station slab.
inline Rim rim(double centre,double a,double b){
    return {std::abs(a-centre)<=3.5?a:centre,std::abs(b-centre)<=3.5?b:centre};
}
}
