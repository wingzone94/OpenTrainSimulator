#pragma once
#include "Data/OTDataTypes.h"
#include "RunningTime.h"
#include <algorithm>

namespace ot::game {
// Bounds in simulation metres, independent of the camera/mesh offset.
// Only install after constructing all derived services (they copy the base).
inline bool applyRestrictions(data::ScenarioBundle& pack, data::Service& train) {
    const auto route=std::find_if(pack.paths.begin(),pack.paths.end(),
        [&](const auto& p){return p.id==train.pathId;});
    if(route==pack.paths.end())return false;
    auto cap=[&](double begin,double end,double kmh) {
        std::vector<data::SpeedBand> out;
        for(auto b:train.speedBands) {
            if(b.endM<=begin || b.startM>=end || b.limitMps<=kmh/3.6) {
                out.push_back(b);continue;
            }
            if(b.startM<begin)out.push_back({b.startM,begin,b.limitMps,{}});
            out.push_back({std::max(b.startM,begin),std::min(b.endM,end),kmh/3.6,{}});
            if(b.endM>end)out.push_back({end,b.endM,b.limitMps,{}});
        }
        train.speedBands.swap(out);
    };
    double at=0.;
    for(const auto& id:route->edgeIds) {
        const auto it=std::find_if(pack.edges.begin(),pack.edges.end(),
            [&](const auto& e){return e.id==id;});
        if(it==pack.edges.end())return false;
        const auto& a=it->fromNodeId;
        const auto& b=it->toNodeId;
        const double end=at+it->lengthM;
        auto touches=[&](const char* n){return a==n || b==n;};
        if(touches("kinugasa"))cap(at,end,65.);
        else if(touches("taura") || touches("higashi_zushi") || touches("kamakura") ||
                touches("kita_kamakura"))cap(at,end,95.);
        else if((touches("tokyo") && touches("kinshicho")) || touches("shimbashi") || touches("shin_nihombashi") || touches("bakurocho"))
            cap(at,end,100.);
        // Zushi stopping down trains only. 12666 is the authored home
        // signal. The down cab stops 245 m south of the station datum.
        if(a=="kamakura" && b=="zushi" && std::any_of(train.calls.begin(),train.calls.end(),
            [](const auto& c){return c.nodeId=="zushi";}))cap(std::max(at,end-911.),end,55.);
        at=end;
    }
    std::vector<data::SpeedBand> merged;
    for(auto b:train.speedBands) {
        if(!merged.empty() && merged.back().endM==b.startM && merged.back().limitMps==b.limitMps)
            merged.back().endM=b.endM;
        else {
            if(!merged.empty() && merged.back().endM==b.startM && merged.back().limitMps>b.limitMps)
                b.noticeM=std::max(merged.back().startM,b.startM-1000.);
            else if(b.noticeM && *b.noticeM>=b.startM)b.noticeM.reset();
            merged.push_back(b);
        }
    }
    train.speedBands.swap(merged);
    return running::fit(pack,train);
}
}
