#pragma once
#include "CabNavigation.h"
#include "RouteGuide.h"
#include <string>
#include <vector>

// Strip map of one leg, made from the running line itself at each departure.
// Horizontal positions follow the distance, the bends are the actual ones
// reduced to a narrow band. It is a guide picture and never feeds the driving.
namespace ot::nav {
struct LegDiagram {
    static constexpr double ShowS=10.,EnterS=.55,DrawS=1.35,LeaveS=.45;
    struct Stop {double at=0.;std::string name;bool parallel=false;int row=0;};
    std::vector<double> bend;   // -1..1, evenly spaced over the leg
    std::vector<Stop> passes;
    double from=0.,to=0.;
    long long generation=-1,call=-1;
    std::uint64_t born=0;
    bool ready=false;

    // Returns seconds since departure, or a negative value when hidden.
    double age(long long gen,long long index,std::uint64_t tick,bool running){
        if(gen!=generation || index!=call){generation=gen;call=index;ready=false;born=0;}
        if(!running)return -1.;
        if(!born || tick<born)born=tick?tick:1;
        const double t=double(tick-born)/60.;
        return t<ShowS?t:-1.;
    }
    void build(const View& map,const game::RouteGuide& guide,double a,double b){
        ready=true;from=a;to=b;bend.clear();passes.clear();
        if(b-a<1.)return;
        constexpr int N=64;
        const Point p=map.point(a),q=map.point(b);
        const Point along=q-p;
        const double len=along.length();
        double most=1.;
        if(len>1.)for(int i=0;i<=N;++i){
            const Point v=map.point(a+(b-a)*i/N)-p;
            const double side=(v.x*along.y-v.y*along.x)/len;
            bend.push_back(side);
            most=std::max(most,std::abs(side));
        }else bend.assign(N+1,0.);
        // A nearly straight leg stays nearly straight.
        const double unit=std::max(most,.035*(b-a));
        for(auto& v:bend)v/=unit;
        double last[2]={-1.,-1.};
        for(const auto& g:guide.points){
            if(g.atM<=a+1. || g.atM>=b-1. || g.kind==game::GuideKind::Stop)continue;
            Stop s;s.at=(g.atM-a)/(b-a);s.name=g.name;s.parallel=g.kind==game::GuideKind::Parallel;
            const int first=int(passes.size())&1;
            s.row=-1;
            for(int k=0;k<2 && s.row<0;++k){
                const int row=(first+k)&1;
                if(s.at-last[row]>.165){s.row=row;last[row]=s.at;}
            }
            passes.push_back(s);
        }
    }
    double height(double t)const{
        if(bend.empty())return 0.;
        const double x=std::clamp(t,0.,1.)*(bend.size()-1);
        const size_t i=std::min(size_t(x),bend.size()-2);
        return bend[i]+(bend[i+1]-bend[i])*(x-double(i));
    }
};
} // namespace ot::nav
