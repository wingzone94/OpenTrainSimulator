#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>

namespace ot::rail {
// Station offsets in the game's compressed, increasing route axis. The same
// platform is present on a service which passes it without a timetable call.
struct GateSite {
    // An open island has no platform doors.
    // FencedTwin: Musashi-Kosugi, an island for the up line alone and a platform
    // of its own for the down line, as BranchTrack draws it for the through trains.
    enum Kind { Absent, SlidingIsland, RopeSide, RopeIsland, OpenIsland, FencedTwin };
    Kind kind=Absent;
    double mark=0.;
    bool sliding()const {return kind==SlidingIsland;}
    int faces()const {return !kind?0:kind==RopeSide || kind==FencedTwin?1:2;}
    double spacing()const {return kind==FencedTwin?10.34:sliding() || kind==OpenIsland?9.68:11.6;}
    bool right()const {return kind!=RopeSide;}
    double edge(int side)const {return side==0?(right()?1.97:-1.97):spacing()-1.97;}
    bool platform(double m)const {return kind && m>=mark-301. && m<=mark+21.;}
    double stop(bool down)const {return mark-(down?245.:0.);}
};
struct PlatformSites {
    GateSite shin,second,airport,totsuka,hodogaya,kosugi;
    void reset(const data::ResolvedPath& path) {
        *this={};
        if(path.edgeIds.size()+1!=path.vertexNodeIds.size() ||
            path.vertexNodeIds.size()!=path.cumulativeM.size())return;
        for(size_t i=0;i<path.edgeIds.size();++i) {
            const auto& e=path.edgeIds[i];
            const double begin=path.cumulativeM[i],end=path.cumulativeM[i+1];
            if(e=="e_09c" && path.vertexNodeIds[i]=="musashi_kosugi")kosugi={GateSite::FencedTwin,begin};
            if(e=="e_08" && end-begin==6000.){
                totsuka={GateSite::OpenIsland,begin+3010.};
                hodogaya={GateSite::OpenIsland,begin+4620.};
            }
            if(e=="e_08c" && end-begin==1610.){
                totsuka={GateSite::OpenIsland,begin};
                hodogaya={GateSite::OpenIsland,end};
            }
            if(path.vertexNodeIds[i]=="kinshicho" &&
               ((e=="e_12a" && path.vertexNodeIds[i+1]=="shin_koiwa" && end-begin==2015.) ||
                (e=="e_12" && path.vertexNodeIds[i+1]=="funabashi" && end-begin==7000.)))
                shin={GateSite::SlidingIsland,begin+2015.};
            if(e=="na_leg_8" && path.vertexNodeIds[i]=="na_terminal2" &&
               path.vertexNodeIds[i+1]=="narita_airport" && end-begin==1000.){
                second={GateSite::RopeSide,begin};
                airport={GateSite::RopeIsland,end};
            }
            if(e=="e_ap_3" && path.vertexNodeIds[i]=="narita" &&
               path.vertexNodeIds[i+1]=="narita_airport" && end-begin==5500.) {
                second={GateSite::RopeSide,begin+4660.};
                airport={GateSite::RopeIsland,end};
            }
        }
    }
    bool airportBore(double m)const {
        return airport.kind && m>=airport.mark-2000. && m<airport.mark+500.;
    }
    // The platform lies between the two roads. Keep the parallel local
    // lines displaced by exactly the same amount as the outer rapid road.
    double widening(double m)const {
        double sum=0.;
        for(const auto& s:{shin,totsuka,hodogaya}){
            if(!s.kind)continue;
            const double d=m-s.mark;
            const double f=std::clamp(std::min(d+640.,340.-d)/300.,0.,1.);
            sum+=(s.spacing()-4.)*(f*f*(3.-2.*f));
        }
        if(kosugi.kind){ // back in place before the Tama River
            const double d=m-kosugi.mark,f=std::clamp(std::min((d+640.)/300.,(170.-d)/140.),0.,1.);
            sum+=(kosugi.spacing()-4.)*(f*f*(3.-2.*f));
        }
        return sum;
    }
    bool nearShin(double m)const {
        for(const auto& s:{shin,totsuka,hodogaya,kosugi})
            if(s.kind && m>=s.mark-890. && m<=s.mark+590.)return true;
        return false;
    }
    // The hill between Higashi-Totsuka and Hodogaya, and the freight line west
    // of the station. It dives first, on its own way to Yokohama-Hazawa.
    static constexpr double HillFrom=620.,HillTo=820.,FreightFrom=-2480.,FreightPortal=520.;
    bool hill(double m)const {
        return totsuka.kind && m>=totsuka.mark+HillFrom && m<totsuka.mark+HillTo;
    }
    double freight(double m)const {
        if(!totsuka.kind)return 0.;
        const double d=m-totsuka.mark;
        if(d<FreightFrom || d>=FreightPortal)return 0.;
        const double f=std::clamp(std::min((d-FreightFrom)/220.,(FreightPortal+60.-d)/60.),0.,1.);
        return f*f*(3.-2.*f);
    }
    GateSite here(double m)const {
        for(const auto& site:{shin,second,airport,totsuka,hodogaya,kosugi})if(site.platform(m))return site;
        return {};
    }
    GateSite airportHall(double m)const {
        for(const auto& s:{second,airport})if(s.kind && m>=s.mark-350. && m<s.mark+75.)return s;
        return {};
    }
    double light(double m)const {
        if(!airport.kind)return 0.;
        for(const auto& s:{second,airport}) {
            const double d=m-s.mark;
            const double u=std::clamp(std::min(d+390.,114.-d)/96.,0.,1.);
            if(u>0.)return u*u*(3.-2.*u);
        }
        return 0.;
    }
};
} // namespace ot::rail
