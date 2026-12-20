#pragma once
#include "RouteGuide.h"
#include <cmath>

namespace ot::rail {
// One datum for the cab guide, the parallel formations and four local stations.
// Offset in the inherited compressed edge. The rapid timing table is untouched.
struct LocalRoads {
    struct Site {
        int station=-1;
        double centre=0.;
        double opening(double m)const{
            const double gap=std::abs(m-centre)-118.;
            const double f=std::clamp(1.-gap/238.,0.,1.);
            return f*f*(3.-2.*f);
        }
        bool middle()const{return station==1;} // shared turnback between two islands
        double delta(double m)const{return (middle()?15.36:5.68)*opening(m);}
    };
    Site stations[4]{};
    int count=0;
    void reset(const data::ResolvedPath& path){
        count=0;
        if(path.cumulativeM.size()!=path.edgeIds.size()+1)return;
        for(size_t i=0;i<path.edgeIds.size();++i){
            const auto& id=path.edgeIds[i];
            const auto* seg=game::rapidLeg(id);
            if((seg?std::string_view(seg->source):std::string_view(id))!="e_14")continue;
            int index=0;
            for(const auto& item:game::kAnchors){
                if(!item.adjacent || std::string_view(item.edge)!="e_14")continue;
                const int d=item.metre-(seg?seg->offset:0);
                if(d>0 && path.cumulativeM[i]+d<path.cumulativeM[i+1] && count<4)
                    stations[count++]={index,path.cumulativeM[i]+d};
                ++index;
            }
        }
    }
    bool intersects(double m)const {
        for(int i=0;i<count;++i)if(std::abs(stations[i].centre-m)<615.)return true;
        return false;
    }
    double shift(double m,double track)const{
        if(track!=14.5)return 0.;
        for(int i=0;i<count;++i)if(std::abs(stations[i].centre-m)<356.)return stations[i].delta(m);
        return 0.;
    }
};
} // namespace ot::rail
