#pragma once
#include "Alignment.h"
#include "Sobu.h"
namespace ot::nav::raster {
struct RasterKnot {double m,x,y;};
struct RasterEdge {const char* id;int first,end;};
#include "NavigationAxis.inl"
#include "UnoUpAxis.inl"
#include "AsamaUpAxis.inl"
#include "FujisawaAxis.inl"
constexpr double pixel=7.75;
inline rail::XY locate(const rail::Alignment& line,const data::ResolvedPath& p,double metre){
    std::string_view key;
    if(line.sotetsuRoute()){
        key="so";
        if(line.fromEbina())metre=rail::sagamiEnd-metre;
    }else if(line.fukuiRoute())key="hp";
    else if(line.Branch.at(metre)){
        key=line.Branch.info->key;metre=line.Branch.local(metre);
        if(game::expansion::through(line.Branch.kind()))if(const auto* s=game::expansion::segment(line.Branch.kind(),metre)){
            key=game::expansion::get(s->source)->key;metre=s->local(metre);
        }
    }
    else {
        if(p.edgeIds.empty() || p.cumulativeM.size()!=p.edgeIds.size()+1)return {};
        const auto it=std::upper_bound(p.cumulativeM.begin()+1,p.cumulativeM.end(),metre);
        const size_t i=std::min(size_t(it-p.cumulativeM.begin()-1),p.edgeIds.size()-1);
        key=p.edgeIds[i];
        if(key.substr(0,5)=="down_"){
            key.remove_prefix(5);
            metre=p.cumulativeM[i+1]-metre;
        }else metre-=p.cumulativeM[i];
        if(key=="e_09c" && p.cumulativeM[i+1]-p.cumulativeM[i]==6400. && metre>358.)metre=358.+(metre-358.)*1232./6042.;
        if(const auto* leg=game::rapidLeg(key)){key=leg->source;metre+=leg->offset;}
    }
    const auto follow=[&](const RasterKnot* begin,const RasterKnot* end)->rail::XY {
        const auto* next=std::lower_bound(begin+1,end-1,metre,[](const RasterKnot& k,double d){return k.m<d;});
        const auto& prev=next[-1];
        const double t=std::clamp((metre-prev.m)/std::max(.0001,next->m-prev.m),0.,1.);
        return {(prev.x+(next->x-prev.x)*t)*pixel,-(prev.y+(next->y-prev.y)*t)*pixel};
    };
    if(key=="sd")return follow(std::begin(AsamaUpTrack),std::end(AsamaUpTrack));
    if(key=="fj")return follow(std::begin(FujisawaTrack),std::end(FujisawaTrack));
    if(key=="uo")return follow(std::begin(UnoUpTrack),std::end(UnoUpTrack));
    for(const auto& record:RasterSections)if(key==record.id)return follow(RasterTrack+record.first,RasterTrack+record.end);
    return {};
}
}
