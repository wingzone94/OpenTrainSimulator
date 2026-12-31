#pragma once
#include "TrafficPlan.h"
#include "BranchLand.h"
#include "Alignment.h"
#include "RiverSpan.h"

namespace ot::traffic {
struct TrafficPose {
    rail::XY p;
    double z=0., yaw=0., pitch=0.;
};
// Distances are relative to the nose on the main line. A transverse crossing
// has one shared longitudinal datum. On curved roads, every rigid car follows
// its own two bogie centres, not the heading of the driver's cab.
inline TrafficPose carPose(const rail::Alignment& line,double head,const Encounter& train,int index) {
    const int type=train.family;
    const bool rear=role(type,index)==Rear;
    const double centre=carCentre(type,index);
    if (train.yaw==90.f) {
        const double m=head+train.distance;
        const auto road=line.at(m);
        return {road.lateral(train.track()+centre),line.height(m)+train.height,road.axis.degrees()+90.+(rear?0.:180.),0.};
    }
    const bool fast=type==N700A || type==N700S;
    const double along=train.yaw==180.f?-1.:1.;
    const double distance=train.distance+(along<0.?train.length:0.)+along*centre;
    const double m=head+(line.down?-distance:distance);
    auto lane=[&](double u) {
        if(train.nagano){
            float y=-36.f;
            rail::besideDeck(line.Branch.info->key,line.Branch.local(u),-1,y);
            return double(y)-2.3;
        }
        if(fast && train.lateral!=0.f)return City::deckY(train.chain+u-head)+14.+double(train.track());
        if(train.direction==1 && train.lateral==0.f) {
            if(line.down)return 0.;
            if(train.family==Sotetsu || line.Metro.cut(u) || line.Gates.nearShin(u) || line.Gates.kosugi.platform(u) || line.Surface.at(u))return line.opposite(u);
        }
        if(type==Sotetsu && train.track()==4.f && line.Gates.kosugi.kind)return line.opposite(u);
        const double shift=train.track()>=10.5f && train.track()<=14.5f && line.coastal(u)?
            rail::ofunaParallelShift(line.chainage(u)):0.;
        return line.Surface.track(u,train.track())+shift+line.Locals.shift(u,train.track())+(train.track()>=10.5f?line.Gates.widening(u):0.);
    };
    auto elevation=[&](double u) {
        const double bridge=train.track()==4.f && !(train.direction==1 && line.down)?line.Surface.flyover(u):0.;
        return line.height(u)+bridge+(train.nagano?11.38:fast && train.lateral!=0.f?City::deckZ(train.chain+u-head):double(train.height));
    };
    const double axleHalf=fast?8.75:type==Keikyu?6.:6.9;
    const double a=m-axleHalf,b=m+axleHalf;
    const auto back=line.point(a,lane(a)),front=line.point(b,lane(b));
    const auto axis=front-back;
    const double za=elevation(a),zb=elevation(b);
    const bool reverse=rear!=((along>0.)!=line.down);
    return {(front+back)*.5,.5*(za+zb),axis.degrees()+(reverse?180.:0.),
        (reverse?-1.:1.)*std::atan2(zb-za,axis.length())/rail::Rad};
}
}
