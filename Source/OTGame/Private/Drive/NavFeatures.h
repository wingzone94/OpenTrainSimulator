#pragma once
#include "Alignment.h"
#include "Sobu.h"
#include <algorithm>
#include <string_view>

namespace ot::nav {
struct Crossing {const char* edge;double m;const char* label;bool motorway;int number=0;bool prefectural=false;};
#include "RoadCrossings.inl"

struct RoadNotice {const Crossing* road=nullptr;double at=0.;bool underground=false;};
struct BoreNotice {
    const char* name=nullptr;
    double remaining=0.,fraction=0.;
    bool terminus=false;
};
struct Features {
    RoadNotice recent[2]={};
    BoreNotice bore;
};
inline const char* coastalName(std::string_view id){
    if(id=="yokosuka")return "横須賀付近のトンネル";
    if(id=="hemi")return "逸見付近のトンネル";
    if(id=="yoshikura")return "吉倉トンネル";
    if(id=="tanoura")return "田ノ浦トンネル";
    if(id=="nagaura")return "長浦トンネル";
    if(id=="shikkama")return "七釜トンネル";
    if(id=="taura")return "田浦トンネル";
    if(id=="numama")return "沼間付近のトンネル";
    if(id=="south_kamakura")return "鎌倉付近のトンネル";
    if(id=="north_kamakura")return "北鎌倉付近のトンネル";
    return "トンネル";
}
// Recompute from the current playhead. No timers or previous route state:
// seeking, station moves, replay and a paused HUD all have the same answer.
inline Features context(const rail::Alignment& line,const data::ResolvedPath& path,double m){
    Features info;
    if(m<0 || m>path.totalLengthM)return info;
    const double x=line.location(m);
    const auto tunnel=[&](const char* name,double a,double b) {
        if(x<a || x>=b || !(a<b))return;
        const double left=line.down?x-a:b-x;
        const bool terminal=left>path.totalLengthM-m;
        info.bore={name,terminal?path.totalLengthM-m:left,1.-left/(b-a),terminal};
    };
    line.regionalBores([&](const rail::RegionBore& r){tunnel(r.label,r.start,r.end);});
    if(line.coastal(x)){
        const double q=line.chainage(x);
        if(const auto* t=rail::bore(q))tunnel(coastalName(t->name),x+(t->a-q),x+(t->b-q));
    }
    if(line.Metro.below(x)){
        tunnel(x<line.Metro.tokyo?"東京トンネル":"総武トンネル",
            line.Metro.tokyo+line.Metro.entry,line.Metro.tokyo+line.Metro.exit);
    }
    if(line.Gates.airportBore(x))tunnel("成田空港地下区間",line.Gates.airport.mark-2000.,line.Gates.airport.mark+500.);

    constexpr double span=400.;
    const auto add=[&](const Crossing& p,double at){
        if(at<0 || at>m || m-at>span)return;
        RoadNotice hit{&p,at,line.enclosed(line.location(at))};
        auto& first=info.recent[0];
        auto& second=info.recent[1];
        if(!first.road || at>=first.at){
            if(!first.road || std::string_view(first.road->label)!=p.label)second=first;
            first=hit;
        }else if((!second.road || at>second.at) && std::string_view(first.road->label)!=p.label)second=hit;
    };
    if(line.sotetsuRoute() || line.fukuiRoute()){
        const std::string_view route=line.sotetsuRoute()?"so":"hp";
        for(const auto& p:RoadTable)if(route==p.edge)
            add(p,line.fromEbina()?rail::sagamiEnd-p.m:p.m);
    }else if(path.cumulativeM.size()==path.edgeIds.size()+1){
        for(size_t i=0;i<path.edgeIds.size();++i){
            const double start=path.cumulativeM[i],end=path.cumulativeM[i+1];
            if(start>m)break;
            if(end<m-span)continue;
            std::string_view id(path.edgeIds[i]);
            const bool backwards=id.substr(0,5)=="down_";
            if(backwards)id.remove_prefix(5);
            const auto* leg=game::rapidLeg(id);
            if(leg)id=leg->source;
            for(const auto& p:RoadTable)if(id==p.edge){
                const double local=p.m-(leg?leg->offset:0);
                if(local>=0 && local<end-start)add(p,backwards?end-local:start+local);
            }
        }
    }
    return info;
}
} // namespace ot::nav
