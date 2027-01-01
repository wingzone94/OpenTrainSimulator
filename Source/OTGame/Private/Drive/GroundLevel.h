#pragma once
#include "BranchTrack.h"
#include "BranchLand.h"
#include "CrossingLevel.h"
#include <algorithm>
#include <cmath>

// Depth of the land beside a branch line below the usual formation level.
// The scenery and the road vehicles share it, so a car always finds its road.
namespace ot::rail::ground {
inline constexpr double Viaduct=7.6,Street=5.4,Stream=3.4,Level=.24;
// A street passes near the middle of its own 25 m strip, clear of the banks.
inline double shift(const GradeSite& site,double mid){return std::clamp(site.m-mid,-2.,2.);}

// Metres from Ueno on either service across Usui Pass, else negative.
inline double usuiPass(const BranchTrack& branch,double m) {
    if(!branch.at(m))return -1.;
    return branch.kind()==BranchRoute::Usui?branch.local(m)+101400.:
           branch.kind()==BranchRoute::Shinetsu?branch.local(m):
           branch.kind()==BranchRoute::AsamaUp?game::expansion::AsamaLength-branch.local(m):-1.;
}
// The 1963 line through the mountains has no level crossing.
inline bool newUsui(const BranchTrack& branch,double m) {
    const double p=usuiPass(branch,m);
    return p>132600. && p<141600.;
}
// Gap between two tunnels above the old brick viaduct.
inline bool gorge(const BranchTrack& branch,double m) {
    const double p=usuiPass(branch,m);
    return p>135750. && p<135850.;
}

// Neighbouring deck strips are one bridge, not a street each.
inline int deckRun(const Surrounding& land,double along) {
    if(land.centre(along)!='b')return 0;
    int n=1;
    for(int side:{-1,1})for(int k=1;k<8 && land.centre(along+25.*k*side)=='b';++k)++n;
    return n;
}
// Whether a street without a surveyed crossing is drawn in this strip.
inline bool street(const Surrounding& land,double along) {
    const int run=deckRun(land,along);
    if(run>2)return int(along/25.)%10==0;
    return run>0 && land.centre(along-25.)!='b';
}

// m is the journey metre at the middle of a strip.
// Covered sections are level; the caller knows them.
inline double drop(const BranchTrack& branch,double m) {
    if(!branch.at(m))return 0.;
    const auto terminal=branch.chuoTokyo();
    if(terminal.raised(m))return Viaduct+terminal.lift(m);
    const auto& land=cover(branch.info->key);
    const auto raised=[&](double x){
        const double u=game::expansion::fromOkayama(branch.kind(),x);
        return land.raised(branch.local(x)) || (game::expansion::uno(branch.kind()) &&
            ((u>545. && u<4870.) || (u>14100. && u<16100.)));
    };
    const double along=branch.local(m);
    if(kansai::namba(branch.kind()) && land.raised(along))
        return std::clamp(Viaduct+kansai::correction(branch.kind(),branch.info->length(),along),Level,Viaduct);
    if(keiyo::viaTokyo(branch.kind()) && land.raised(along)){
        const double x=keiyo::chain(branch.kind(),branch.info->length(),along);
        return std::clamp(Viaduct+keiyo::correction(branch.kind(),x)-branch.toyosuna().ownDrop(m),Level,Viaduct);
    }
    if(tozai::line(branch.info->key) && tozai::viaduct(along))return tozai::depth(along);
    if(game::expansion::johoku(branch.kind()) && (raised(m) || land.wet(along)))return std::max(.3,game::expansion::johokuDeck(along));
    if(raised(m))return Viaduct-branch.toyosuna().ownDrop(m);
    if(land.wet(along)) {
        int wide=1;
        for(int side:{-1,1})for(int n=1;n<4 && land.wet(along+25.*n*side);++n)++wide;
        return wide<3?Stream:Viaduct;
    }
    const auto* site=nearestGrade(branch.info->key,along);
    if(!site && deckRun(land,along)>2)return Viaduct;
    const bool under=site?site->inStrip(along) && !site->above():land.deck(along);
    if(!under)return 0.;
    const auto high=[&](double x){return raised(x) || deckRun(land,branch.local(x))>2;};
    return high(m-25.) || high(m+25.)?Viaduct:Street;
}
// Length of a grass bank between two levels, within half a strip.
inline double bank(double depth){return std::min(11.,1.35*depth);}
} // namespace ot::rail::ground
