#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>

namespace ot::rail {
// Station offsets in the game's compressed, increasing JO axis. The same
// platform is present on a service which passes it without a timetable call.
struct GateSite {
    int jo=0;
    double mark=0.;
    bool sliding()const {return jo==23;}
    int faces()const {return !jo?0:jo==36?1:2;}
    double spacing()const {return sliding()?9.68:11.6;}
    double edge(int side)const {return side==0?1.97:spacing()-1.97;}
    bool platform(double m)const {return jo && m>=mark-301. && m<=mark+21.;}
    double stop(bool down)const {return mark-(down?245.:0.);}
};
struct PlatformSites {
    GateSite shin,second,airport;
    void reset(const data::ResolvedPath& path) {
        *this={};
        if(path.edgeIds.size()+1!=path.vertexNodeIds.size() ||
            path.vertexNodeIds.size()!=path.cumulativeM.size())return;
        for(size_t i=0;i<path.edgeIds.size();++i) {
            const auto& e=path.edgeIds[i];
            const double begin=path.cumulativeM[i],end=path.cumulativeM[i+1];
            if(path.vertexNodeIds[i]=="kinshicho" &&
               ((e=="e_12a" && path.vertexNodeIds[i+1]=="shin_koiwa" && end-begin==2015.) ||
                (e=="e_12" && path.vertexNodeIds[i+1]=="funabashi" && end-begin==7000.)))
                shin={23,begin+2015.};
            if(e=="e_ap_3" && path.vertexNodeIds[i]=="narita" &&
               path.vertexNodeIds[i+1]=="narita_airport" && end-begin==5500.) {
                second={36,begin+4660.};
                airport={37,end};
            }
        }
    }
    bool airportBore(double m)const {
        return airport.jo && m>=airport.mark-2000. && m<airport.mark+500.;
    }
    // The platform lies between the two roads. Keep the parallel local
    // lines displaced by exactly the same amount as the outer rapid road.
    double widening(double m)const {
        if(!shin.jo)return 0.;
        const double d=m-shin.mark;
        const double f=std::clamp(std::min(d+640.,340.-d)/300.,0.,1.);
        return (shin.spacing()-4.)*(f*f*(3.-2.*f));
    }
    bool nearShin(double m)const {
        return shin.jo && m>=shin.mark-890. && m<=shin.mark+590.;
    }
    GateSite here(double m)const {
        for(const auto& site:{shin,second,airport})if(site.platform(m))return site;
        return {};
    }
    GateSite airportHall(double m)const {
        for(const auto& s:{second,airport})if(s.jo && m>=s.mark-350. && m<s.mark+75.)return s;
        return {};
    }
    double light(double m)const {
        if(!airport.jo)return 0.;
        for(const auto& s:{second,airport}) {
            const double d=m-s.mark;
            const double u=std::clamp(std::min(d+390.,114.-d)/96.,0.,1.);
            if(u>0.)return u*u*(3.-2.*u);
        }
        return 0.;
    }
};
} // namespace ot::rail
