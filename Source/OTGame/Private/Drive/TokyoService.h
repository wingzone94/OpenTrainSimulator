#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>

namespace ot::game {
// Derive this service from the all-stops working, without changing the bytes
// that authenticate any existing tape. Bump the route suffix on physics edits.
inline constexpr int TokyoSlot=9;
inline constexpr const char* TokyoRevision="/zushi-tokyo-v1";
inline bool appendTokyo(data::ScenarioBundle& pack) {
    const auto src=std::find_if(pack.services.begin(),pack.services.end(),
        [](const auto& s){return s.id=="svc_kimitsu_e235_local";});
    if (pack.services.size()!=8 || src==pack.services.end()) return false;
    const auto path=std::find_if(pack.paths.begin(),pack.paths.end(),
        [&](const auto& p){return p.id==src->pathId;});
    if (path==pack.paths.end())return false;
    const auto first=std::find_if(src->calls.begin(),src->calls.end(),[](const auto& c){return c.nodeId=="zushi";});
    const auto last=std::find_if(src->calls.begin(),src->calls.end(),[](const auto& c){return c.nodeId=="tokyo";});
    if (first==src->calls.end() || last==src->calls.end() || last-first!=13 ||
        first->vertex<0 || last->vertex-first->vertex!=13 || size_t(last->vertex)>path->edgeIds.size())return false;
    data::Path route;
    route.id="p_zushi_tokyo";
    route.edgeIds.assign(path->edgeIds.begin()+first->vertex,path->edgeIds.begin()+last->vertex);
    double metres=0;
    for (const auto& id:route.edgeIds) {
        const auto e=std::find_if(pack.edges.begin(),pack.edges.end(),[&](const auto& edge){return edge.id==id;});
        if (e==pack.edges.end())return false;
        metres+=e->lengthM;
    }
    if (src->speedBands.size()!=1 || src->speedBands.front().startM!=0.) return false;
    data::Service train;
    train.id="svc_zushi_tokyo_e235";
    train.pathId=route.id;
    train.formationId="f_e235_15";
    train.seed=23510;
    train.era=src->era;
    train.serviceClass="local_yokosuka";
    train.calls.assign(first,last+1);
    for(auto& c:train.calls) {
        c.vertex-=first->vertex;
        c.arrS-=first->depS;
        c.depS-=first->depS;
    }
    train.calls.front().arrS=0;
    train.calls.back().depS=train.calls.back().arrS;
    train.speedBands.push_back({0.,metres,src->speedBands.front().limitMps,{}});
    pack.paths.push_back(std::move(route));
    pack.services.push_back(std::move(train));
    return true;
}
}
