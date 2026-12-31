#pragma once
#include "Alignment.h"
#include "Sobu.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>

namespace ot::nav {
struct Crossing {const char* edge;double m;const char* label;bool motorway;int number=0;bool prefectural=false;};
#include "RoadCrossings.inl"

struct RoadNotice {
    const Crossing* road=nullptr;
    double at=0.;
    bool underground=false;
    // Round up on approach so the badge never reads zero before the crossing.
    int metresLeft(double m)const{return road && m<at?int(std::ceil(at-m)):0;}
};
struct BoreNotice {
    const char* name=nullptr;
    double remaining=0.,fraction=0.,into=0.;
    bool terminus=false;
};
// Sights beside the line. See Tools/Routes/landmarks.py.
struct Landmark {const char* edge;double m;const char* label;const char* english;};
#include "LandmarkTable.inl"
struct Features {
    const Landmark* mark=nullptr;
    double markAt=0.;
    RoadNotice recent[2]={},ahead[2]={};
    RoadNotice display(int row,double m)const{
        if(row<0 || row>1)return {};
        // Keep one short confirmation after passing. A second approaching
        // road is preferable to a duplicate for the far side of a wide road.
        const auto& passed=recent[0];
        const bool showPass=passed.road && m>=passed.at && m-passed.at<=85.;
        if(!ahead[0].road)return showPass && row==0 ? passed : RoadNotice{};
        if(!row)return ahead[0];
        if(showPass && std::string_view(passed.road->label)!=ahead[0].road->label)return passed;
        return ahead[1];
    }
    // Everything beside the map is named only for a moment as it goes by.
    static constexpr double Seconds=1.5;
    static bool flash(double past,double speed){return past>=0. && past<=Seconds*std::max(0.,speed);}
    bool markShown(double m,double speed)const{return mark && flash(m-markAt,speed);}
    bool boreShown(double speed)const{return bore.name && flash(bore.into,speed);}
    RoadNotice passing(int row,double m,double speed)const{
        const RoadNotice* list[]={&ahead[0],&ahead[1],&recent[0],&recent[1]};
        std::stable_sort(std::begin(list),std::end(list),[m](const RoadNotice* a,const RoadNotice* b){
            return (a->road?std::abs(a->at-m):1.e9)<(b->road?std::abs(b->at-m):1.e9);});
        const RoadNotice* first=nullptr;
        for(const auto* r:list){
            if(!r->road || !flash(m-r->at,speed))continue;
            if(!first){first=r;if(!row)return *r;}
            else if(row==1 && std::string_view(first->road->label)!=r->road->label)return *r;
        }
        return {};
    }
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
        info.bore={name,terminal?path.totalLengthM-m:left,1.-left/(b-a),(b-a)-left,terminal};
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

    constexpr double span=400.,preview=600.;
    const auto add=[&](const Crossing& p,double at){
        if(at<0 || at>path.totalLengthM || at>m+preview || m-at>span)return;
        RoadNotice hit{&p,at,line.enclosed(line.location(at))};
        if(at>m){
            auto& lead=info.ahead[0];
            auto& other=info.ahead[1];
            if(!lead.road || at<lead.at){
                if(!lead.road || std::string_view(lead.road->label)!=p.label)other=lead;
                lead=hit;
            }else if((!other.road || at<other.at) && std::string_view(lead.road->label)!=p.label)other=hit;
            return;
        }
        auto& first=info.recent[0];
        auto& second=info.recent[1];
        if(!first.road || at>=first.at){
            if(!first.road || std::string_view(first.road->label)!=p.label)second=first;
            first=hit;
        }else if((!second.road || at>second.at) && std::string_view(first.road->label)!=p.label)second=hit;
    };
    const auto sight=[&](const Landmark& p,double at){
        if(at<0 || at>m || m-at>span || (info.mark && info.markAt>at))return;
        info.mark=&p;info.markAt=at;
    };
    if(game::expansion::through(line.Branch.kind())){
        for(const auto& s:game::expansion::ThroughSegments)if(s.route==line.Branch.kind()){
            const auto* src=game::expansion::get(s.source);
            const auto inside=[&](const auto& p){return std::string_view(src->key)==p.edge &&
                p.m>=std::min(s.start,s.end) && p.m<std::max(s.start,s.end);};
            for(const auto& p:RoadTable)if(inside(p))add(p,s.offset+std::abs(p.m-s.start));
            for(const auto& p:LandmarkTable)if(inside(p))sight(p,s.offset+std::abs(p.m-s.start));
        }
    }else if(line.Branch.active()){
        for(const auto& p:RoadTable)if(std::string_view(line.Branch.info->key)==p.edge)
            add(p,line.Branch.inherited+p.m);
        for(const auto& p:LandmarkTable)if(std::string_view(line.Branch.info->key)==p.edge)
            sight(p,line.Branch.inherited+p.m);
    }
    if(line.sotetsuRoute() || line.fukuiRoute()){
        const std::string_view route=line.sotetsuRoute()?"so":"hp";
        for(const auto& p:RoadTable)if(route==p.edge)
            add(p,line.fromEbina()?rail::sagamiEnd-p.m:p.m);
        for(const auto& p:LandmarkTable)if(route==p.edge)
            sight(p,line.fromEbina()?rail::sagamiEnd-p.m:p.m);
    }else if(path.cumulativeM.size()==path.edgeIds.size()+1){
        for(size_t i=0;i<path.edgeIds.size();++i){
            const double start=path.cumulativeM[i],end=path.cumulativeM[i+1];
            if(start>m+preview)break;
            if(end<m-span)continue;
            std::string_view id(path.edgeIds[i]);
            const bool backwards=id.substr(0,5)=="down_";
            if(backwards)id.remove_prefix(5);
            const auto* leg=game::rapidLeg(id);
            if(leg)id=leg->source;
            for(const auto& p:RoadTable)if(id==p.edge){
                const double local=id=="e_09c" && end-start==6400. && p.m>358.?358.+(p.m-358.)*6042./1232.:p.m-(leg?leg->offset:0);
                if(local>=0 && local<end-start)add(p,backwards?end-local:start+local);
            }
            for(const auto& p:LandmarkTable)if(id==p.edge){
                const double local=id=="e_09c" && end-start==6400. && p.m>358.?358.+(p.m-358.)*6042./1232.:p.m-(leg?leg->offset:0);
                if(local>=0 && local<end-start)sight(p,backwards?end-local:start+local);
            }
        }
    }
    return info;
}
} // namespace ot::nav
