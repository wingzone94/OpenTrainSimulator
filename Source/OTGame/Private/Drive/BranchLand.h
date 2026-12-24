#pragma once
#include "BranchLines.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace ot::rail {
struct Surrounding {
    const char* key;
    const char* bands;
    int size;
    char sample(double m,int column)const{
        if(!bands || m<0. || m>=25.*size || column<0 || column>=5)return '.';
        return bands[int(m/25.)*5+column];
    }
    char side(double m,int sign,bool far=false)const{
        return sample(m,(sign<0?0:2)+(far?1:0));
    }
    char centre(double m)const{return sample(m,4);}
    bool wet(double m)const{return centre(m)=='w';}
    bool deck(double m)const{return wet(m) || centre(m)=='b';}
    // A long bridge deck in the map: elevated line without a road at each strip.
    bool raised(double m)const{return centre(m)=='v';}
    bool crossing(double m)const{return centre(m)=='u' && centre(m-25.)!='u';}
};
#include "BranchLand.inl"
#include "ShinetsuLand.inl"
#include "SotokyuLand.inl"
// Elevated railways beside the line, right of travel positive.
struct DeckKnot { int m; float y; };
struct DeckRun { const char* key; int from,to; };
#include "ParallelDecks.inl"
inline bool besideDeck(std::string_view key,double m,int side,float& y){
    for(const auto& run:DeckRuns)if(key==run.key && (DeckKnots[run.from].y>0)==(side>0) && m>=DeckKnots[run.from].m && m<=DeckKnots[run.to-1].m)
        for(int i=run.from+1;i<run.to;++i)if(m<=DeckKnots[i].m){
            const auto &a=DeckKnots[i-1],&b=DeckKnots[i];
            y=a.y+(b.y-a.y)*float((m-a.m)/(b.m-a.m));
            return true;
        }
    return false;
}
// Through trusses seen from the cab: Chikuma at Shinonoi, Seki below Myoko-Kogen.
inline bool throughTruss(std::string_view key,double m){
    const double at=m+(key=="sn"?142800.:key=="my"?217200.:0.);
    return (key=="sn" || key=="my" || key=="st") && ((at>205700. && at<205925.) || (at>255612. && at<255688.));
}
inline const Surrounding& cover(std::string_view key){
    if(const auto* part=game::expansion::pathInfo(std::string("p_b3_").append(key)))if(game::expansion::shinetsu(part->route)){
        static constexpr int From[]={0,101400/25,142800/25,217200/25,0};
        static const Surrounding Slices[]={
            {"tk",cover_st,101400/25},{"su",cover_st+5*From[1],41400/25},{"sn",cover_st+5*From[2],74400/25},
            {"my",cover_st+5*From[3],75000/25},ShinetsuCover};
        return Slices[int(part->route)-int(game::expansion::Route::Takasaki)];
    }
    static constexpr Surrounding None{"",nullptr,0};
    for(const auto& zone:CoverTable)if(key==zone.key)return zone;
    for(const auto& zone:SotokyuCover)if(key==zone.key)return zone;
    return None;
}
} // namespace ot::rail
