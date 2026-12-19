#pragma once
#include "ChibaService.h"

namespace ot::game {
// Append, never renumber. Only the three new services hash the extra revision.
// The reverse line reuses every authored 500 m tile in the opposite order.
inline constexpr int DownSlot=ChibaSlot+ChibaCount;
inline constexpr int DownCount=3;
inline constexpr const char* DownRevision="/chiba-kurihama-v1";
inline bool appendDown(data::ScenarioBundle& pack) {
    if(pack.services.size()!=DownSlot-1 || pack.services[ChibaSlot-1].id!="svc_chiba_e235" ||
       pack.services.back().id!="svc_chiba_113")return false;
    const auto base=pack.services[ChibaSlot-1];
    const auto it=std::find_if(pack.paths.begin(),pack.paths.end(),
        [&](const auto& p){return p.id==base.pathId;});
    if(it==pack.paths.end() || it->edgeIds.size()!=27 || base.calls.size()!=28 ||
       base.events.size()!=2 || base.calls[3].nodeId!="taura" || base.calls[18].nodeId!="tokyo" ||
       base.calls.back().nodeId!="chiba" || base.speedBands.size()!=1)return false;
    data::Path route;
    route.id="p_chiba_kurihama";
    data::Service train=base;
    train.pathId=route.id;
    train.calls.clear();
    train.calls.push_back({0,"chiba",0,0});
    int64_t clock=0;
    double pathM=0.;
    for(size_t i=27;i>0;--i) {
        const auto e=std::find_if(pack.edges.begin(),pack.edges.end(),
            [&](const auto& item){return item.id==it->edgeIds[i-1];});
        if(e==pack.edges.end() || e->fromNodeId!=base.calls[i-1].nodeId ||
           e->toNodeId!=base.calls[i].nodeId)return false;
        auto section=*e;
        section.id="down_"+section.id;
        std::swap(section.fromNodeId,section.toNodeId);
        // Tiles stay in the original coordinate system. Rendering uses the
        // forward path reconstructed by the validated reverse projection.
        section.tileIds.clear();
        route.edgeIds.push_back(section.id);
        pathM+=section.lengthM;
        clock+=base.calls[i].arrS-base.calls[i-1].depS;
        train.calls.push_back({int64_t(28-i),section.toNodeId,clock,clock+(i>1?30:0)});
        clock=train.calls.back().depS;
        pack.edges.push_back(std::move(section));
    }
    if(pathM!=60000. || train.calls.back().nodeId!="kurihama")return false;
    pack.paths.push_back(std::move(route));
    train.events.resize(1);
    train.events[0].callIndex=24;
    for(int i=0;i<DownCount;++i) {
        const std::string name=i==0?"e235":i==1?"e217":"113";
        train.id="svc_down_"+name;
        train.seed=28101+i;
        train.events[0].id="taura_cut_down_"+name;
        // Eleven cars throughout. Reverse the main unit itself so physical
        // car numbers, cab orientation and Green cars stay on the correct end.
        train.formationId="f_down_"+name;
        pack.formations.push_back({train.formationId,{{"u_"+name+"_11",true}}});
        pack.services.push_back(train);
    }
    return true;
}
} // namespace ot::game
