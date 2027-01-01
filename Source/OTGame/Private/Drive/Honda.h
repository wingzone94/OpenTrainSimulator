#pragma once
#include "RunningTime.h"
#include <array>
#include <string_view>

namespace ot::game::honda {
inline constexpr std::string_view station="rc4_z0_446";
inline constexpr int headway=180; // fictional seconds between the separated portions

inline bool active(const data::Service& train) {
    return !train.events.empty() && train.events.front().id.rfind("honda_",0)==0;
}

// Each selectable service follows one of the two portions. Use the same
// stop and consist transaction as any other run, including manual coupling.
inline bool install(data::ScenarioBundle& pack) {
    const auto fixed=std::find_if(pack.units.begin(),pack.units.end(),
        [](const auto& u){return u.id=="u_e233_5000";});
    if(fixed==pack.units.end() || fixed->carIds.size()!=10)return false;
    data::Unit six=*fixed,four=*fixed;
    six.id="u_keiyo_6";six.carIds.erase(six.carIds.begin(),six.carIds.begin()+4);
    four.id="u_keiyo_4";four.role=data::UnitRole::Addon;four.carIds.resize(4);
    pack.units.push_back(six);pack.units.push_back(four);
    pack.formations.push_back({"f_keiyo_4_6",{{four.id,false},{six.id,false}}});
    pack.formations.push_back({"f_keiyo_6",{{six.id,true}}});
    pack.formations.push_back({"f_keiyo_4",{{four.id,true}}});

    std::array<data::Service*,4> legs{};
    std::array<size_t,4> stop{};
    for(int i=0;i<4;++i){
        const auto id="svc_b3_z"+std::to_string(i)+"_0";
        auto t=std::find_if(pack.services.begin(),pack.services.end(),
            [&](const auto& s){return s.id==id;});
        if(t==pack.services.end() || !t->events.empty() || t->formationId!="f_e233_5000")return false;
        // Compute the shared up departure after the normal speed-band fit.
        if(!running::fit(pack,*t))return false;
        const auto call=std::find_if(t->calls.begin(),t->calls.end(),
            [](const auto& c){return c.nodeId==station;});
        if(call==t->calls.end() || call==t->calls.begin() || call+1==t->calls.end())return false;
        legs[i]=&*t;stop[i]=size_t(call-t->calls.begin());
        const bool up=i%2!=0,naruto=i>=2;
        data::ServiceEvent e;
        // The six must wait for the arriving four, or clear the departing four.
        if(!naruto)e.waitTicks=headway*60;
        e.id="honda_"+id;e.callIndex=int64_t(stop[i]);e.trigger=data::EventTrigger::Stopped;
        t->formationId=up?(naruto?"f_keiyo_4":"f_keiyo_6"):"f_keiyo_4_6";
        const auto& partner=naruto?six.id:four.id;
        if(up){
            e.kind=data::EventKind::RhythmJoin;
            e.rhythmJoin.unitId=partner;
            e.rhythmJoin.atFront=naruto; // from Naruto, the six are waiting ahead
            e.rhythmJoin.reverse=true;
        }else{
            e.kind=data::EventKind::Detach;
            e.detachUnitId=partner;
        }
        t->events.push_back(e);
    }
    const auto shift=[](data::Service& t,size_t from,int64_t delta){
        for(size_t j=from;j<t.calls.size();++j){
            t.calls[j].arrS+=delta;t.calls[j].depS+=delta;
        }
    };
    // Down: same arrival, Naruto leaves first. Up: Katsuura arrives
    // first, both choices continue on one timetable from Honda to Tokyo.
    // Evening split and morning join cannot occupy road 2 at the same time.
    for(int i:{0,2})shift(*legs[i],0,(18*60+6)*60-legs[i]->calls.front().depS);
    auto& down=legs[0]->calls[stop[0]];
    auto& up=legs[1]->calls[stop[1]];
    down.depS+=headway;shift(*legs[0],stop[0]+1,headway);
    shift(*legs[3],0,up.arrS+headway-legs[3]->calls[stop[3]].arrS);
    up.depS+=headway;shift(*legs[1],stop[1]+1,headway);
    // The Katsuura and Naruto approaches share the same final stations.
    // Keep both choices on the same clock after coupling, without another
    // running-time fit trimming one of the shared legs later.
    auto& a=legs[1]->calls;
    auto& b=legs[3]->calls;
    if(a.size()-stop[1]!=b.size()-stop[3] || up.depS!=b[stop[3]].depS)return false;
    for(size_t i=stop[1]+1,j=stop[3]+1;i<a.size();++i,++j){
        if(a[i].nodeId!=b[j].nodeId || a[i].depS-a[i].arrS!=b[j].depS-b[j].arrS)return false;
        const auto delta=a[i].arrS-b[j].arrS;
        if(delta>0)shift(*legs[1],i,-delta);
        else if(delta<0)shift(*legs[3],j,delta);
    }
    return true;
}
} // namespace ot::game::honda
