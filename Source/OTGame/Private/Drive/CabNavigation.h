#pragma once
#include "Alignment.h"
#include "RiverSpan.h"
#include "RasterRoute.h"
#include <algorithm>
#include <cmath>
#include <iterator>

// A heading-up vector display. No route choice, physics, save, timetable
// or signal decisions depend on the geographic overlay.
namespace ot::nav {
using Point=rail::XY;
struct Knot { int cm,east,north; };
struct Edge { int east0,north0,east1,north1; };
namespace geo {
struct TrackMark {double m,east,north;};
#include "RegionalMapData.inl"
template<size_t N> inline Point regionalPoint(const TrackMark (&marks)[N],double m){
    auto hi=std::lower_bound(marks,marks+N,m,[](const TrackMark& p,double at){return p.m<at;});
    if(hi==marks)return {hi->east,hi->north};
    if(hi==marks+N)return {marks[N-1].east,marks[N-1].north};
    const auto& prev=*(hi-1);
    const double f=(m-prev.m)/(hi->m-prev.m);
    return {prev.east+f*(hi->east-prev.east),prev.north+f*(hi->north-prev.north)};
}
#include "RailMapData.inl"
static_assert(std::size(Starts)==121 && std::size(Edges)==Starts[120]);
static_assert(Route[0].cm==0 && Route[std::size(Route)-1].cm==6000000);
inline Point point(double metres) {
    double cm=std::clamp(metres*100.,0.,6000000.);
    const auto next=std::lower_bound(std::begin(Route)+1,std::end(Route)-1,cm,
        [](const Knot& p,double d){return p.cm<d;});
    const Knot& a=next[-1];
    const double t=(cm-a.cm)/(next->cm-a.cm);
    return {a.east+(next->east-a.east)*t,a.north+(next->north-a.north)*t};
}
} // namespace geo

// Screen coordinates are local to the map viewport at reference resolution.
constexpr double Width=162.,Height=120.,CenterX=81.,CenterY=84.;
constexpr double Padding=4.;
inline bool inside(Point p,double pad=Padding) {
    return p.x>=pad && p.x<=Width-pad && p.y>=pad && p.y<=Height-pad;
}
inline bool clip(Point& a,Point& b,double pad=Padding) {
    const Point delta=b-a;
    double lo=0.,hi=1.;
    auto side=[&](double d,double room) {
        if(std::abs(d)<1e-8)return room>=0.;
        if(d>0.)hi=std::min(hi,room/d);
        else lo=std::max(lo,room/d);
        return lo<=hi;
    };
    if(!side(-delta.x,a.x-pad) || !side(delta.x,Width-pad-a.x) ||
       !side(-delta.y,a.y-pad) || !side(delta.y,Height-pad-a.y))return false;
    b=a+delta*hi;
    a=a+delta*lo;
    return (a-b).length()>.20;
}
enum class Stroke { River, Other, Passed, Ahead, Beyond };
// This predicate is only for the old Kurihama–Chiba vector backdrop.
// Every offline map, including the new lines, uses raster::locate first.
inline bool supported(const data::ResolvedPath& path) {
    if(path.vertexNodeIds.empty() || path.totalLengthM<=0. || path.totalLengthM>64810.)return false;
    const auto& first=path.vertexNodeIds.front();
    const auto& last=path.vertexNodeIds.back();
    return (first=="kurihama" && (last=="chiba" || last=="zushi" || last=="ofuna" || last=="tokyo")) ||
           (first=="zushi" && last=="tokyo") || (first=="chiba" && last=="kurihama");
}
struct View {
    const rail::Alignment& line;
    const double here,total,target;
    const bool geographic;
    const data::ResolvedPath* rasterPath=nullptr;
    double scale;
    Point focus,direction;
    View(const rail::Alignment& input,double m,double end,double next,bool allowGeo,double previous=-1000.,const data::ResolvedPath* backdrop=nullptr)
        :line(input),here(std::clamp(m,0.,std::max(end,0.))),total(std::max(end,0.)),
         target(std::clamp(next,here,total)),geographic(allowGeo && input.active()) {
        const double nearCall=std::min(target-here,std::max(0.,here-previous));
        const double factor=std::clamp((nearCall-40.)/540.,0.,1.);
        // Ease in while approaching a station. Use speed-independent distances
        // so jumps, reverse services and playback show the same position.
        scale=2.2+6.1*factor*factor*(3.-2.*factor);
        if(backdrop && raster::locate(input,*backdrop,here).x>0.){
            rasterPath=backdrop;
            scale=3.2+2.65*factor*factor*(3.-2.*factor);
        }
        focus=point(here);
        const auto span=point(std::min(total,here+33.))-point(std::max(0.,here-33.));
        direction=span.length()>.001?span.unit():Point{0.,1.};
    }
    // The down alignment subtracts 245 m for the opposite platform face.
    // A labelled stop on the map is the same place in both directions.
    double reference(double m)const{return line.surveyM(line.down?total-m:line.chainage(m));}
    Point point(double m)const {
        if(rasterPath)return raster::locate(line,*rasterPath,m);
        if(line.sotetsuRoute())return geo::regionalPoint(geo::SagamiLine,24600.-line.ebinaM(m));
        if(line.fukuiRoute())return geo::regionalPoint(geo::FukuiLine,m);
        if(geographic)return geo::point(reference(m));
        const Point p=line.car(m).p;
        return {p.y,p.x};
    }
    Point screen(Point p)const {
        const Point v=(p-focus)*(1./scale);
        return {CenterX+v.x*direction.y-v.y*direction.x,CenterY-v.x*direction.x-v.y*direction.y};
    }
    Point marker(double m)const{return screen(point(m));}
    template<class Draw> void lines(Draw draw) const {
        auto segment=[&](Point p,Point q,Stroke type,double pad=Padding){
            if(clip(p,q,pad))draw(p,q,type);
        };
        if(geographic && !rasterPath) {
            const double ref=reference(here);
            constexpr double bridge=30460.+rail::RiverSpan::center;
            if(std::abs(ref-bridge)<1300.) {
                const auto tangent=(geo::point(bridge+40.)-geo::point(bridge-40.)).unit();
                const auto across=tangent.normal()*1350.;
                const auto centre=geo::point(bridge);
                segment(screen(centre-across),screen(centre+across),Stroke::River,8.);
            }
            const int cell=std::clamp(int(ref/500.),0,119);
            for(int j=geo::Starts[cell];j<geo::Starts[cell+1];++j) {
                const auto& e=geo::Context[geo::Edges[j]];
                Point p=screen({double(e.east0),double(e.north0)});
                Point q=screen({double(e.east1),double(e.north1)});
                segment(p,q,Stroke::Other);
            }
        }
        // Limit the number of active rail segments independent of route length.
        // End exactly on a call before changing colour, even between samples.
        for(int sign:{-1,1}) {
            Point p{CenterX,CenterY};
            double m=here;
            for(int i=0;i<25;++i) {
                double dest=std::clamp(m+sign*scale*6.,0.,total);
                if(m<target && target<dest)dest=target;
                if(dest==m)break;
                const Point q=marker(dest);
                segment(p,q,sign<0?Stroke::Passed:m<target?Stroke::Ahead:Stroke::Beyond);
                if(!inside(q,0.))break;
                p=q;m=dest;
            }
        }
    }
};
} // namespace ot::nav
