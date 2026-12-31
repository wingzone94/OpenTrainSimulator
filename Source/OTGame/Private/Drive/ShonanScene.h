#pragma once
#include "BranchLines.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <vector>

// Fictional game scenery. The two directions use the same station-pair seed.
// No surveyed positions, operational layouts or real tunnel identifications.
namespace ot::rail::shonan_scene {
using Route=game::expansion::Route;
using Corridor=game::expansion::Corridor;
inline bool reverse(Route r){
    return r==Route::ShonanOdawaraTakasaki || r==Route::ShonanZushiUtsunomiya;
}
inline uint32_t seed(std::string_view name,uint32_t hash=17){
    for(unsigned char x:name)hash=hash*31u+x;
    return hash;
}
struct Span {
    int start,end;
    uint32_t key;
    char feature;
    int centre,half;
    bool urban;
};
inline std::vector<Span> spans(const Corridor& c){
    std::vector<Span> out;
    const bool back=reverse(c.route);
    bool urban=false;
    for(int i=0;i<c.count-1;++i){
        const int k=back?c.count-1-i:i;
        const auto& a=c.stops[k];const auto& b=c.stops[back?k-1:k+1];
        const auto name=std::string_view(a.name);
        if(name=="大宮")urban=true;
        if(name=="大船")urban=false;
        const uint32_t key=seed(b.name,seed(a.name));
        const int start=std::min(a.m,b.m),end=std::max(a.m,b.m);
        const int n=(end-start)/25;
        const int middle=back?end-25*(n/2):start+25*(n/2);
        // Keep every transition clear of the default 15-car platforms.
        const char kind=n<68?'.':!urban && n>=130 && key%4==0?'t':
            key%6==1?'w':urban && key%3==0?'v':'.';
        out.push_back({start,end,key,kind,middle,kind=='t'?300:kind=='v'?250:75,urban});
    }
    if(back)std::reverse(out.begin(),out.end());
    return out;
}
inline char side(const Span& span,int along,int sign){
    const uint32_t district=span.key+uint32_t(along/425)*11u+uint32_t(sign)*7u;
    const uint32_t lot=district*97u+uint32_t(along/100)*13u;
    const bool near=along<375 || span.end-span.start-along<375;
    if(span.feature=='t' && std::abs(along-(span.end-span.start)/2)<650)return 'g';
    if(near || span.urban)return "rccrrcirgc"[lot%10];
    if(district%5<2)return "gfgffgrf"[lot%8];
    return "rrfgrigc"[lot%8];
}
} // namespace ot::rail::shonan_scene
