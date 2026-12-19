#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>

// Visual chainage only, in metres relative to the existing Tokyo stop. All
// gradients and fittings are estimates on the prototype's compressed axis.
// Never use this description for real signalling, engineering, or train data.
namespace ot::rail {
struct Hall {
    double stop;
    int station;
    const char* id;
    bool wide() const {return station==18;}
    bool contains(double x) const {return x>=stop-350 && x<stop+75;}
    bool platform(double x) const {return x>=stop-300 && x<stop+25;}
    bool island(double x) const {return x>=stop-297.5 && x<stop+22.5;}
};
inline constexpr Hall Halls[]={
    {-1860.,17,"shimbashi"},{0.,18,"tokyo"},{1080.,19,"shin_nihombashi"},{2050.,20,"bakurocho"}
};
struct Metropolitan {
    static constexpr double entry=-4500.,exit=3500.;
    static constexpr double pit=-4950.,rise=4100.;
    double tokyo=-1.;
    bool active() const {return tokyo>=0.;}
    void reset(const data::ResolvedPath& path) {
        tokyo=-1.;
        if(path.vertexNodeIds.size()!=path.cumulativeM.size() || path.edgeIds.size()+1!=path.cumulativeM.size())return;
        for(size_t i=1;i<path.vertexNodeIds.size();++i) {
            if(path.vertexNodeIds[i]!="tokyo")continue;
            const auto& edge=path.edgeIds[i-1];
            if(edge=="e_10b" && i>=2 && path.edgeIds[i-2]=="e_10a" &&
                path.vertexNodeIds[i-1]=="shimbashi" && path.vertexNodeIds[i-2]=="shinagawa" &&
                std::abs(path.cumulativeM[i]-path.cumulativeM[i-2]-5000.)<.01)
                tokyo=path.cumulativeM[i];
            if(edge=="e_10" && path.vertexNodeIds[i-1]=="shinagawa" &&
                std::abs(path.cumulativeM[i]-path.cumulativeM[i-1]-5000.)<.01)
                tokyo=path.cumulativeM[i];
            return;
        }
    }
    static double smooth(double f) {f=std::clamp(f,0.,1.);return f*f*(3.-2.*f);}
    static double ramp(double distance,double length) {
        const double d=std::clamp(distance,0.,length),ease=75.;
        if (d<ease)return .5*d*d/ease/(length-ease);
        if (d>length-ease)return 1.-.5*(length-d)*(length-d)/ease/(length-ease);
        return (d-.5*ease)/(length-ease);
    }
    bool below(double m) const {return active() && m-tokyo>=entry && m-tokyo<exit;}
    bool cut(double m) const {return active() && m-tokyo>=pit && m-tokyo<rise;}
    bool corridor(double m) const {return active() && m-tokyo>=-5000. && m-tokyo<4500.;}
    double height(double m) const {
        if(!active())return 0.;
        const double x=m-tokyo;
        // Track and station surfaces share the same vertical datum. The
        // platform ranges are entirely flat, including 15-car operations.
        return -23.*std::min(ramp(x-pit,1350.),ramp(rise-x,1700.));
    }
    double darkness(double m) const {
        const double x=m-tokyo;
        return active()?smooth(std::min(x-entry+28.,exit-x+28.)/92.):0.;
    }
    double opposite(double m) const {
        const double x=m-tokyo;
        return active()?4.+7.6*smooth(std::min(x-pit,rise-x)/375.):4.;
    }
    const Hall* hall(double m) const {
        if(active())for(const auto& h:Halls)if(h.contains(m-tokyo))return &h;
        return nullptr;
    }
    double light(double m) const {
        if(!active())return 0.;
        for(const auto& h:Halls) {
            const auto a=m-tokyo-h.stop;
            const double value=smooth(std::min(a+391.,112.-a)/96.);
            if(value>0.)return value;
        }
        return 0.;
    }
    // Exterior camera sits inside the lining, incl. the length of its offset.
    double confined(double m) const {
        if(!active())return 0.;
        const auto x=m-tokyo;
        return smooth(std::min(x-pit+115.,rise-x+115.)/106.);
    }
};
}
