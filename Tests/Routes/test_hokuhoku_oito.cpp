#include "GroundLevel.h"
#include "BranchTerrain.h"
#include "Transfers.h"
#include <cmath>
#include <iostream>
#include <string>

#define REQUIRE_LINE(x) do { if(!(x)){std::cerr<<key<<" line "<<__LINE__<<" "<<#x<<'\n';return 1;} } while(false)

int main(){
    namespace ex=ot::game::expansion;
    namespace hh=ot::rail::hokuhoku;
    int tested=0;
    for(const auto& c:ex::Pilots){
        if(c.route<ex::Route::PilotZS || c.route>ex::Route::PilotZV)continue;
        const std::string key=c.key;
        const auto& land=ot::rail::cover(c.key);
        int signals=0;
        for(const auto& s:hh::loops)if(s.route==c.route){
            ++signals;
            REQUIRE_LINE(c.single(s.centre) && !ex::pilotLeg(c.route,s.centre).wired);
            REQUIRE_LINE(std::abs(hh::refuge(c.route,s.centre))>4.59);
            for(int offset=-400;offset<=400;offset+=25)REQUIRE_LINE(!land.wet(s.centre+offset));
        }
        REQUIRE_LINE(signals==4);
        const bool reverse=key=="zt" || key=="zv";
        const int from=key=="zu" || key=="zv"?29700:0;
        const auto at=[&](double m){return reverse?c.length()-from-m:from+m;};
        REQUIRE_LINE(land.wet(at(55512.5)) && ot::rail::mountain_sites::truss(c,at(55512.5)));
        REQUIRE_LINE(land.wet(at(186112.5)));
        bool bore=false;
        for(const auto& b:ot::rail::PilotBores)if(b.route==c.route)
            bore|=b.start<at(126250.) && b.end>at(126250.) && b.end-b.start==2080;
        REQUIRE_LINE(bore);
    }
    for(const auto& c:ex::Pilots){
        if(!ex::hokuhoku(c.route) && !ex::oito(c.route))continue;
        const std::string key=c.key;
        ot::data::ResolvedPath path;
        path.id="p_b3_"+key;
        ot::rail::BranchTerrain line;
        line.load(path);
        REQUIRE_LINE(line.info==&c && line.profile);
        int tunnels=0,total=0;
        const auto& land=ot::rail::cover(c.key);
        bool overlap=false;
        line.tunnels([&](ot::rail::RegionBore b){
            ++tunnels;
            total+=int(b.end-b.start);
            for(double at=b.start;at<b.end;at+=12.5)overlap|=land.wet(at);
        });
        REQUIRE_LINE(!overlap);
        const bool reverse=key=="q1" || key=="q3" || key=="q5" || key=="q7" || key=="q9" || key=="qe";
        const auto at=[&](double m){return reverse?c.length()-m:m;};
        if(ex::hokuhoku(c.route)){
            const bool coast=key=="q4" || key=="q5";
            REQUIRE_LINE(tunnels==(coast?15:14) && total==40342+(coast?11353:0));
            REQUIRE_LINE(land.wet(at(17812.5+(key=="q0" || key=="q1"?0:17775))));
        }else if(key=="q8" || key=="q9"){
            REQUIRE_LINE(tunnels==18 && total==10869);
            REQUIRE_LINE(land.wet(at(3600)) && land.wet(at(6100)) && land.wet(at(22400)));
        }else{
            REQUIRE_LINE(land.wet(at(63300)) && ot::rail::mountain_sites::truss(c,at(63300)));
            for(double x:{41000.,46400.,48500.})REQUIRE_LINE(land.side(at(x),reverse?1:-1)=='w');
        }
        std::string calls,limits;
        int n=0,previous=-1,sites=0;
        for(int i=0;i<c.count;++i){
            const auto& s=c.stops[i];
            const std::string_view name=s.name;
            const auto plan=line.station(i);
            if(name=="くびき" || name=="信濃常盤" || name=="簗場")REQUIRE_LINE(plan.roads==2 && plan.platforms==2);
            if(name=="信濃大町" || name=="白馬")REQUIRE_LINE(plan.roads==3 && plan.platforms==2);
            if(name=="直江津")REQUIRE_LINE(plan.roads==6 && plan.platforms==3);
            if(name=="越後湯沢")REQUIRE_LINE(plan.roads==5 && plan.platforms==3);
            if(i+1<c.count){
                const auto& leg=ex::pilotLeg(c.route,s.m);
                const std::string_view part=leg.section;
                REQUIRE_LINE(leg.start==s.m && leg.end==c.stops[i+1].m);
                REQUIRE_LINE(leg.single==(part=="hh" || part=="oa" || part=="ob"));
                REQUIRE_LINE(leg.wired==(part!="ob"));
                REQUIRE_LINE(ex::lineAt(c.route,s.m)!=nullptr);
                if(part=="ob")REQUIRE_LINE(std::string_view(ex::snowOperator(part))=="jr_west");
                if(part=="hh")REQUIRE_LINE(std::string_view(ex::snowOperator(part))=="hokuhoku");
            }
            if(s.arrive<0){REQUIRE_LINE(s.depart<0);continue;}
            REQUIRE_LINE(s.arrive>previous && s.depart>=s.arrive);
            calls+=s.name;
            previous=s.depart;
            ++n;
            if(name=="南小谷"){
                auto change=ot::game::connections(s.id,c.stops[c.count-1].id,"svc_b3_"+key+"_0");
                REQUIRE_LINE(change.count==1);
                const bool west=key=="q8" || key=="q9";
                REQUIRE_LINE(std::string_view(change.lines[0].name)==(west?"大糸線・松本方面":"大糸線・糸魚川方面"));
            }
        }
        REQUIRE_LINE(c.limits[0].m==0);
        for(int i=0;i<c.bands;++i){
            REQUIRE_LINE(c.limits[i].m<c.length() && (!i || c.limits[i-1].m<c.limits[i].m));
            if(i)limits+=",";
            limits+=std::to_string(c.limits[i].kmh);
        }
        if(key=="q0" || key=="q1")REQUIRE_LINE(n==12 && limits=="95");
        if(key=="q2")REQUIRE_LINE(calls=="越後湯沢十日町直江津" && previous==3420 && limits=="100,110,100");
        if(key=="q3")REQUIRE_LINE(calls=="直江津虫川大杉まつだい十日町六日町越後湯沢" && previous==3660 && limits=="100,110,100");
        if(key=="q4")REQUIRE_LINE(calls=="越後湯沢直江津魚津富山高岡金沢" && limits=="110,130,160,140,160,140,160,130,110,130,120,130");
        if(key=="q5")REQUIRE_LINE(calls=="金沢高岡富山魚津糸魚川直江津越後湯沢" && limits=="130,120,130,110,130,160,140,160,140,160,130,110");
        if(key=="q6" || key=="q7")REQUIRE_LINE(n==33);
        if(key=="q8" || key=="q9")REQUIRE_LINE(n==9 && limits=="65,85,65");
        if(key=="qc")REQUIRE_LINE(calls=="松本豊科穂高信濃大町白馬南小谷");
        if(key=="qe")REQUIRE_LINE(calls=="南小谷白馬信濃大町穂高豊科松本");
        if(key=="q6" || key=="qc")REQUIRE_LINE(limits=="95,85");
        if(key=="q7" || key=="qe")REQUIRE_LINE(limits=="85,95");
        for(const auto& l:hh::loops)if(l.route==c.route){
            ++sites;
            bool inside=false;
            line.tunnels([&](ot::rail::RegionBore b){inside|=b.contains(l.centre-410.) && b.contains(l.centre+410.);});
            REQUIRE_LINE(inside && c.single(l.centre));
            REQUIRE_LINE(l.offset(l.centre-390)==0. && l.offset(l.centre+390)==0.);
            REQUIRE_LINE(std::abs(hh::refuge(c.route,l.centre)-4.6*l.side)<1.e-6);
            REQUIRE_LINE(line.edge(l.centre,l.side>0)*l.side>=6.59);
            for(double x=l.centre-400.;x<l.centre+400.;x+=6.25)
                REQUIRE_LINE(std::abs(l.offset(x+6.25)-l.offset(x))<.181);
        }
        REQUIRE_LINE(sites==(ex::hokuhoku(c.route)?3:0));
        ++tested;
        std::cout<<key<<" calls "<<n<<" limits "<<limits<<" loops "<<sites<<'\n';
    }
    return tested==12?0:1;
}
