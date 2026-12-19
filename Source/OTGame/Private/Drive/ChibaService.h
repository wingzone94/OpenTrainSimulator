#pragma once
#include "TokyoService.h"
#include "Sobu.h"

namespace ot::game {
inline constexpr int ChibaSlot=TokyoSlot+1;
inline constexpr int ChibaCount=3;
inline constexpr const char* ChibaRevision="/kurihama-chiba-v1";
// Append only to a freshly loaded, validated local bundle after appendTokyo.
// Each train has a distinct tape ID. No path, timetable, tile or saved state
// in the original bundle is mutated.
inline bool appendChiba(data::ScenarioBundle& pack) {
    if(pack.services.size()!=TokyoSlot || pack.services.back().id!="svc_zushi_tokyo_e235")return false;
    const auto& base=pack.services[2];
    if(base.id!="svc_kimitsu_e235_local" || base.calls.size()<20 || base.calls[18].nodeId!="tokyo" ||
        base.calls[18].vertex!=18 || base.speedBands.size()!=1 || base.events.size()!=2)return false;
    const auto path=std::find_if(pack.paths.begin(),pack.paths.end(),
        [&](const auto& p){return p.id==base.pathId;});
    if(path==pack.paths.end() || path->edgeIds.size()<22 || path->edgeIds[18]!="e_11")return false;
    data::Path route;
    route.id="p_kurihama_chiba";
    route.edgeIds.assign(path->edgeIds.begin(),path->edgeIds.begin()+18);
    data::Service train=base;
    train.pathId=route.id;
    train.calls.resize(19);
    const auto depart=train.calls.back().depS;
    std::string from="tokyo";
    int metres=0;
    for(const auto& section:SobuRapid) {
        if(std::none_of(pack.nodes.begin(),pack.nodes.end(),[&](const auto& n){return n.id==section.station;}))
            pack.nodes.push_back({section.station,section.name,data::NodeKind::Station});
        const auto source=std::find_if(pack.edges.begin(),pack.edges.end(),[&](const auto& e){return e.id==section.source;});
        if(source==pack.edges.end() || section.offset+section.length>source->lengthM)return false;
        if(std::string_view(section.id)!=section.source) {
            data::Edge edge=*source;
            edge.id=section.id;edge.fromNodeId=from;edge.toNodeId=section.station;
            edge.lengthM=section.length;
            edge.tileIds.clear(); // see source and offset in Sobu.h
            pack.edges.push_back(std::move(edge));
        }
        route.edgeIds.push_back(section.id);
        metres+=section.length;
        int64_t arrival=depart+section.arrive;
        from=section.station;
        train.calls.push_back({int64_t(route.edgeIds.size()),from,arrival,arrival+(from=="chiba"?0:30)});
    }
    if(metres!=21500 || train.calls.size()!=28)return false;
    train.speedBands[0].endM=60000.;
    pack.paths.push_back(std::move(route));
    // E235 and E217 pick up their respective four-car unit at Zushi.
    // No matching four-car 113 is in this pack. Use an eleven-car working.
    const auto cut=train.events[0],join=train.events[1];
    for(int i=0;i<ChibaCount;++i){
        const std::string model=i==0?"e235":i==1?"e217":"113";
        train.id="svc_chiba_"+model;
        train.formationId="f_"+model+"_11";
        train.seed=28001+i;
        train.serviceClass="yokosuka_sobu_rapid";
        train.events={cut};
        train.events[0].id="taura_cut_"+model+"_chiba";
        if(i!=2) {
            train.events.push_back(join);
            train.events.back().id="zushi_join_"+model+"_chiba";
            train.events.back().rhythmJoin.unitId="u_"+model+"_4";
        }
        pack.services.push_back(train);
    }
    return true;
}
}
