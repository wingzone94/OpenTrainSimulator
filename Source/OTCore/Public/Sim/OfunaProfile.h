#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>

namespace ot::sim::ofuna {
// Authored profile on the compressed game axis, in metres. This is not
// surveyed railway data. Elevation and slope share two parabolic easements.
constexpr double Begin=18050., Crest=18658., Descent=18720., Level=19120.;
constexpr double Ease=80., Rise=.020, Fall=.033, Top=10.56;

inline bool matches(const data::ResolvedPath& p) {
    return p.vertexNodeIds.size()>=9 && p.cumulativeM.size()>=9 && p.edgeIds.size()>=8 &&
           p.edgeIds[7]=="e_07b" && p.vertexNodeIds[0]=="kurihama" &&
           p.vertexNodeIds[7]=="kita_kamakura" && p.vertexNodeIds[8]=="ofuna" &&
           std::abs(p.cumulativeM[7]-17210.)<.01 && std::abs(p.cumulativeM[8]-19500.)<.01;
}

inline double distanceIntegral(double d,double length) {
    if (d<=0.)return 0.;
    if (d>=length)return length-Ease;
    if (d<Ease)return .5*d*d/Ease;
    if (d>length-Ease)return length-Ease-.5*(length-d)*(length-d)/Ease;
    return d-.5*Ease;
}
inline double height(double m) {
    if (m<=Begin || m>=Level)return 0.;
    if (m<Crest)return Rise*distanceIntegral(m-Begin,Crest-Begin);
    if (m<=Descent)return Top;
    return Fall*distanceIntegral(Level-m,Level-Descent);
}
inline double slope(double m) {
    if (m<=Begin || m>=Level)return 0.;
    if (m<Crest)return Rise*std::min(1.,std::min(m-Begin,Crest-m)/Ease);
    if (m<=Descent)return 0.;
    return -Fall*std::min(1.,std::min(m-Descent,Level-m)/Ease);
}
// Integrate each car over its own length. A train straddling the crest
// sees opposing forces and a level platform cannot inherit a stale gradient.
inline double acceleration(const data::ResolvedPath& path,const data::ResolvedFormation& consist,double head) {
    if (head<=Begin || head>=Level+consist.totalLengthM || !matches(path) ||
        consist.totalMassKg<=0.)return 0.;
    double front=height(head),force=0.;
    for (const auto& car:consist.cars) {
        head-=car.lengthM;
        const double back=height(head);
        force+=car.massKg*(back-front)/car.lengthM;
        front=back;
    }
    return 9.80665*force/consist.totalMassKg;
}
} // namespace ot::sim::ofuna
