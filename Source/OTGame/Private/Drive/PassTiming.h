#pragma once
#include "RouteGuide.h"
#include <cmath>
#include <cstdint>

namespace ot::game {
// Interpolated game targets. No change to the stop list, ATS or service clock.
struct PassTiming {
    struct Target {double m; int seconds; std::string name;};
    std::vector<Target> points;
    int last=-1,delta=0,count=0,perfect=0,origin=0;
    uint64_t shown=0;
    void build(const RouteGuide& guide,const data::ResolvedPath& path,const data::Service& service) {
        *this=PassTiming{};
        if(service.calls.empty())return;
        origin=service.calls.front().depS;
        for(const auto& point:guide.points)if(point.kind==GuideKind::Pass){
            for(size_t j=1;j<service.calls.size();++j){
                const auto& a=service.calls[j-1];
                const auto& b=service.calls[j];
                if(size_t(b.vertex)>=path.cumulativeM.size()||size_t(a.vertex)>=path.cumulativeM.size())continue;
                const double x=path.cumulativeM[a.vertex],y=path.cumulativeM[b.vertex];
                if(point.atM<=x || point.atM>=y || b.arrS<a.depS)continue;
                const double s=a.depS+(b.arrS-a.depS)*(point.atM-x)/(y-x);
                points.push_back({point.atM,int(std::lround(s)),point.name});
                break;
            }
        }
    }
    const Target* target(double m)const {
        for(const auto& p:points)if(std::abs(m-p.m)<.01)return &p;
        return nullptr;
    }
    void observe(double a,uint64_t t,double b,uint64_t u){
        if(b<a-.01 || u<t || b>a+((u-t)/60.)*70.+1.){
            last=-1;count=perfect=0;return;
        }
        if(b<=a || u==t)return;
        for(size_t i=0;i<points.size();++i)if(a<points[i].m && points[i].m<=b){
            const double tick=t+(u-t)*(points[i].m-a)/(b-a);
            last=int(i);shown=u;
            delta=int(std::lround(tick/60.))+origin-points[i].seconds;
            ++count;
            if(std::abs(delta)<=1)++perfect;
        }
    }
};
} // namespace ot::game
