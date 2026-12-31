#pragma once
#include "RiverSpan.h"
#include "Sobu.h"
#include "Data/OTDataTypes.h"
#include <cmath>
#include <string_view>
namespace ot::rail {
// The two wide rivers between Kinshicho and Ichikawa. The Edo is crossed on
// through trusses, one pair of tracks each; the Ara and
// the Naka on ballasted girders, with the levee between them that carries the
// Central Circular Route. The roads already spread there for Shin-Koiwa.
struct SobuRiver {
    double centre=0.; // along the alignment, on the 6.25 m grid of the tiles
    bool truss=false;
    static constexpr double Bank=146.; // the levees meet the plain here
    // Offsets from the centre of the double crossing, squeezed like the route.
    static constexpr double AraFrom=-130.,AraTo=10.,NakaFrom=84.,NakaTo=138.,Levee=47.;
    static constexpr double DeckFrom=-165.,DeckTo=162.,West=-186.,East=176.;
    double from()const{return centre+(truss?-Bank:West);}
    double to()const{return centre+(truss?Bank:East);}
    bool crossing(double m)const{return centre!=0. && RiverSpan::crossing(m-centre+RiverSpan::center);}
    bool open(double m)const{return centre!=0. && m>from()-8. && m<to()+8.;}
};
struct SobuRivers {
    // Leave the compressed Ichikawa approach clear before its 320 m island.
    static constexpr double AraNaka=1612.5,Edo=3000.;
    SobuRiver list[2];
    template<class Location> void find(const data::ResolvedPath& path,Location at){
        if(path.cumulativeM.size()!=path.edgeIds.size()+1)return;
        for(size_t i=0;i<path.edgeIds.size();++i){
            std::string_view id(path.edgeIds[i]);
            const bool backwards=id.substr(0,5)=="down_";
            if(backwards)id.remove_prefix(5);
            const auto* leg=game::rapidLeg(id);
            if((leg?std::string_view(leg->source):id)!="e_12")continue;
            const double start=path.cumulativeM[i],end=path.cumulativeM[i+1];
            for(int n=0;n<2;++n){
                const double local=(n?Edo:AraNaka)-(leg?leg->offset:0);
                if(local<0. || local>=end-start)continue;
                list[n]={6.25*std::round(at(backwards?end-local:start+local)/6.25),n==1};
            }
        }
    }
    const SobuRiver* near(double a,double b)const{
        for(const auto& r:list)if(r.centre!=0. && b>r.from()-8. && a<r.to()+8.)return &r;
        return nullptr;
    }
};
} // namespace ot::rail
