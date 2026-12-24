#pragma once
#include <cmath>
#include <string_view>

namespace ot::rail {
// Approximate road elevations are scenery-only. They never change a service
// speed band, the 60 Hz path distance, a signal or the navigation counter.
enum class Grade { RoadOver, RoadUnder, RailOver };
struct GradeSite {
    const char* key;
    int m;
    Grade kind;
    float skew;
    bool expressway;
    bool inStrip(double mid)const{return m>=mid-12.5 && m<mid+12.5;}
    bool above()const{return kind!=Grade::RoadUnder;}
};
#include "GradeSites.inl"

// Multi-lane bridges may appear in several raster strips. The actual deck
// belongs to just one; suppress orphaned level crossings on the approaches.
inline const GradeSite* nearestGrade(std::string_view key,double m) {
    const GradeSite* best=nullptr;
    double limit=62.;
    for(const auto& site:GradeSites) {
        const double away=std::abs(m-site.m);
        if(away>=limit || (!site.expressway && away>34.) || key!=site.key)continue;
        limit=away;
        best=&site;
    }
    return best;
}
// A road bridge comes down on long ramps beside the line. Nothing may be
// built where they run, up to the depth of a neighbourhood. y: right positive.
inline bool underRamp(std::string_view key,double m,int side) {
    for(const auto& site:GradeSites) {
        if(!site.above() || std::abs(m-site.m)>150. || key!=site.key)continue;
        const double tan=std::tan(site.skew*.017453292519943295),half=site.expressway?34.:24.;
        for(double y=15.;y<=75.;y+=10.)
            if(std::abs(m-(site.m-side*y*tan))<half)return true;
    }
    return false;
}
} // namespace ot::rail
