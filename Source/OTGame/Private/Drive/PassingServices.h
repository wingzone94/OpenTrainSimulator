#pragma once
#include "TrafficPlan.h"

namespace ot::traffic {
// This is a fictional mixed-era encounter plan. The operating timetable,
// route names and departure board never advertise a surprise. A service id
// selects the working once. Every car is located in the same fixed world
// space after a pause, replay, map move or a 500 m boundary.
inline int specialWorking(std::string_view id) {
    if(id=="svc_chiba_e217" || id=="svc_down_e217")return Sunrise;
    if(id=="svc_chiba_113" || id=="svc_down_113")return Tokai;
    return -1;
}
struct PassingPlan {
    City city;
    double tsudanuma=-1.;
    int special=-1;
    bool down=false;
    explicit PassingPlan(const data::ResolvedPath& geography,std::string_view service,bool south):
        city(geography),special(specialWorking(service)),down(south) {
        if(geography.cumulativeM.size()!=geography.vertexNodeIds.size())return;
        for(size_t i=0;i+1<geography.vertexNodeIds.size();++i) {
            if(geography.vertexNodeIds[i]!="tsudanuma")continue;
            const auto& next=geography.vertexNodeIds[i+1];
            const size_t end=next=="inage"?i+2:i+1;
            if(end<geography.vertexNodeIds.size() && geography.vertexNodeIds[end]=="chiba" &&
               std::abs(geography.cumulativeM[end]-geography.cumulativeM[i]-6500.)<.01)
                tsudanuma=geography.cumulativeM[i];
            return;
        }
    }
    Encounter approach(int family,double meeting,double head,float speed)const {
        const double delta=down?head-meeting:meeting-head;
        // One path-relative sweep, on the other track. The cache requests
        // assets 340 m ahead of visibility even after reversing the path.
        const float gap=float(delta*2.22);
        if(gap>820.f || gap+trainLength(family)<-232.)return {};
        return make(family,1,gap,speed);
    }
    Encounter rare(double head) const {
        if(!city.active() || special<0 || head<=city.kosugi-1210. || head>=city.kosugi+1590.)return {};
        // Complete the longer 14-car train on the open main line clear of
        // the E233 and high speed cues that straddle the Tama crossing.
        return approach(special,city.kosugi-588.,head,special==Sunrise?25.f:26.5f);
    }
    bool inEast(double head)const {
        return tsudanuma>=0. && head>=tsudanuma && head<tsudanuma+6500.;
    }
    Encounter east(double head)const {
        if(!inEast(head))return {};
        // The transfer and local stock are authored guest services here.
        // Do not infer an actual timetable or passenger stop at Tsudanuma.
        struct Crossing {double offset;int family;float speed;};
        constexpr Crossing schedule[]={
            {800.,Boso209,22.5f},{2160.,Boso233,23.5f},
            {3560.,Boso131,21.f},{5420.,NaritaExpress,27.f}
        };
        for(auto cue:schedule) {
            auto train=approach(cue.family,tsudanuma+cue.offset,head,cue.speed);
            if(train.family>=0)return train;
        }
        return {};
    }
    Encounter oncoming(const data::ResolvedPath& path,double head,uint64_t tick,
                      const data::ResolvedPath* servicePath=nullptr,const data::Service* service=nullptr) const {
        if(inEast(head))return east(head);
        if(city.active() && head>=city.yokohama+2450. && head<city.kosugi+2050.) {
            if(!service || !servicePath)return rare(head);
            if(special<0)return {};
            const double at=city.kosugi-588.;
            const double t=timeAt(*servicePath,*service,journeyAt(*servicePath,at,down));
            return cityWorking(special,head,at,double(tick)/60.,t,special==Sunrise?25.f:26.5f,
                               down,down,city.kosugi-1210.,city.kosugi-100.,0.f);
        }
        if(!down)return at(path,head,tick);
        // Mirror ordinary traffic in the new direction. Avoid any oncoming
        // traffic on the peninsula's single-track sections.
        if(head<20000.)return {};
        constexpr double speed=22.5;
        const double phase=path.totalLengthM-head+speed*(double(tick)/60.)-623.;
        const int sequence=int(std::floor((phase+950.)/1800.));
        if(sequence<0)return {};
        const double distance=1800.*sequence-phase;
        if(distance>820. || distance< -506.)return {};
        const double nose=head-distance;
        const auto corridor=area(path,nose);
        const int family=select(corridor,sequence);
        if(family<0)return {};
        auto train=make(family,parallel(corridor)?2:1,float(distance),float(speed));
        const auto end=area(path,nose-train.length);
        if(end==Corridor::None || parallel(end)!=parallel(corridor))return {};
        if(train.direction==2)train.lateral=14.5f;
        return train;
    }
};
} // namespace ot::traffic
