#include "PlatformDoors.h"
#include "Alignment.h"
#include "StationNames.h"
#include "DownService.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <set>
#include <sstream>
using namespace ot;
namespace {
void check(bool ok,const std::string& msg) {
    if(!ok){std::cerr<<"FAIL "<<msg<<'\n';std::exit(1);}
}
void examine(const data::ScenarioBundle& db,const char* stock,bool down,int served,int locked) {
    auto find=std::find_if(db.formations.begin(),db.formations.end(),[&](const auto& f){return f.id==stock;});
    check(find!=db.formations.end(),stock);
    data::ResolvedFormation form;
    std::vector<data::Diagnostic> errors;
    check(data::composeFormation(*find,db.units,db.carSpecs,true,1,form,errors),"compose");
    const auto view=game::renderConsist(form.cars);
    const auto layout=game::doors::plan(form.cars,down,true);
    const auto& bays=layout.bays;
    check(bays.size()==56 && layout.served==served,"openings per face");
    int fixed=0;
    double last=-301.4;
    std::set<std::pair<int,int>> matches;
    for(const auto& b:bays) {
        check(b.x-last>=2.80 && b.x<=18.6,"no overlap or hanging panel");
        last=b.x;
        if(b.car<0) {check(!b.serves(),"unoccupied");continue;}
        const auto& c=view.at(b.car);
        if(!b.serves()) {
            ++fixed;
            check(c.layout.series==0 && !c.layout.green() && b.door==-1,"only 113 ordinary has spare");
            continue;
        }
        check(matches.emplace(b.car,b.door).second,"duplicate");
        const auto centre=down?-245.-c.door(b.door):c.door(b.door);
        check(std::abs(b.x-centre)<.0001,"portal centre");
    }
    check(fixed==locked,"113 locked bay tally");
    for(size_t i=0;i<view.size();++i) {
        const auto& c=view[i];
        const int active=c.layout.green()?2:c.layout.series==0?3:4;
        check(c.layout.geometry().portals==active,"unmodified vehicle doors");
        const int total=int(std::count_if(bays.begin(),bays.end(),[i](auto b){return b.car==int(i);}));
        check(total==(c.layout.green()?2:4),"bays per vehicle");
        for(int j=0;j<active;++j)check(matches.count({int(i),j})==1,"passenger door covered");
    }
    const auto ropes=game::doors::plan(form.cars,down,false);
    check(ropes.ropes.size()==15 && ropes.served==int(view.size()),"hoists");
    for(size_t i=0;i<ropes.ropes.size();++i) {
        const auto& rope=ropes.ropes[i];
        check(rope.b-rope.a>=20. && rope.b-rope.a<=20.5,"vehicle spacing");
        check(!i || rope.a==ropes.ropes[i-1].b,"connected rope");
        if(rope.car<0)continue;
        const auto& c=view[rope.car];
        for(int k=0;k<c.layout.geometry().portals;++k) {
            const double x=down?-245.-c.door(k):c.door(k);
            check(x-rope.a>=1.4 && rope.b-x>=1.4,"no pillar in door");
        }
    }
    std::cout<<"PASS "<<stock<<", 56 gates, "<<layout.served<<" open, "<<fixed<<" spare at car, "
             <<bays.size()-fixed-layout.served<<" outside train\n";
}
}
int main(){
    int visits=0,passes=0,airports=0,islands=0;
    rail::Alignment line;
    for(bool local:{true,false}) {
        std::ifstream in(std::string(OT_REPO_ROOT "/Data/Routes/")+(local?"yokosuka_local":"yokosuka_sobu_network")+".json");
        std::ostringstream raw;raw<<in.rdbuf();
        std::vector<data::Diagnostic> errors;
        data::ScenarioBundle pack;
        check(data::loadScenarioBundleFromJson(raw.str(),pack,errors),"pack");
        if(local) {
            check(game::appendTokyo(pack) && game::appendChiba(pack) && game::appendDown(pack),"append");
            examine(pack,"f_113_11",false,31,9);
            examine(pack,"f_down_113",true,31,9);
            examine(pack,"f_down_e217",true,40,0);
            examine(pack,"f_down_e235",true,40,0);
            examine(pack,"f_e235_15",false,56,0);
            examine(pack,"f_e217_15",false,56,0);
            examine(pack,"f_mix_15",false,47,9);
        }
        const auto valid=data::validateScenarioBundle(pack);
        check(valid.ok,"validator");
        for(const auto& train:pack.services) {
            const auto path=std::find_if(valid.resolvedPaths.begin(),valid.resolvedPaths.end(),
                [&](const auto& p){return p.id==train.pathId;});
            check(path!=valid.resolvedPaths.end(),"path");
            line.reset(*path);
            const auto& g=line.Gates;
            if(g.shin.kind) {
                check(g.shin.kind==ot::rail::GateSite::SlidingIsland && g.shin.faces()==2 && g.shin.mark==45015,"island position");
                const double stop=g.shin.stop(line.down);
                check(line.rightAtStop(line.location(stop)) && line.opposite(stop)==9.68,"door side");
                for(double delta:{-.75,-.74,0.,.75,.751,1.99,-1.2})
                    check(game::doors::aligned(g.shin,line.down,stop+delta)==(std::abs(delta)<=.75),"tolerance");
                const bool served=game::doors::callAt(g.shin,train);
                check(served==(train.id.find("svc_chiba_")==0 || train.id.find("svc_down_")==0),"only service calls");
                if(served)++visits;else ++passes;
                for(double x=44000.;x<45800.;x+=.5) {
                    check(std::abs(line.opposite(x)-line.opposite(x+.5))<.015,"no switch discontinuity");
                    if(g.shin.platform(x))check(line.opposite(x)==9.68,"no platform intrusion");
                }
            }
            if(g.totsuka.kind) {
                ++islands;
                check(g.hodogaya.mark-g.totsuka.mark==1610. && g.totsuka.kind==ot::rail::GateSite::OpenIsland,"Yokosuka islands");
                for(const auto& site:{g.totsuka,g.hodogaya}){
                    const double stop=site.stop(line.down);
                    check(line.rightAtStop(line.location(stop)) && line.opposite(stop)==9.68,"island door side");
                    for(double x=site.mark-300.;x<=site.mark+20.;x+=5.)check(line.opposite(x)==9.68,"island clear of the rails");
                }
                for(double x=g.totsuka.mark-1000.;x<g.hodogaya.mark+500.;x+=.5)
                    check(std::abs(line.opposite(x)-line.opposite(x+.5))<.015 && std::abs(g.freight(x)-g.freight(x+.5))<.02 ||
                          (g.freight(x)>0.)!=(g.freight(x+.5)>0.),"no kink beside the islands");
                check(line.enclosed(g.totsuka.mark+700.) && !line.enclosed(g.totsuka.mark+600.) &&
                      !line.enclosed(g.hodogaya.mark-300.),"short hill");
            }
            if(g.kosugi.kind){
                // The same platforms as the Sotetsu-JR through trains use.
                const auto twin=ot::rail::BranchTrack::platform(ot::rail::BranchTrack::FencedTwin,0);
                check(g.kosugi.spacing()==twin.tracks[1] && g.kosugi.faces()==1 && twin.slabs[0]==4.84 && twin.slabs[1]==15.18,"shared Musashi-Kosugi");
                check(line.rightAtStop(line.location(g.kosugi.stop(line.down)))==!line.down,"Kosugi door side");
                for(double x=g.kosugi.mark-300.;x<=g.kosugi.mark+20.;x+=5.)check(line.opposite(x)==10.34,"Kosugi clear of the rails");
                for(double x=g.kosugi.mark-700.;x<g.kosugi.mark+400.;x+=.5)
                    check(std::abs(line.opposite(x)-line.opposite(x+.5))<.036,"Kosugi throat");
                check(line.opposite(g.kosugi.mark+177.5)==4.,"plain pair on the Tama bridge");
            }
            if(g.airport.kind) {
                ++airports;
                check(!g.second.sliding() && g.second.faces()==1 && g.airport.faces()==2 &&
                      g.second.mark==77660. && g.airport.mark==78500.,"airport locations");
                check(!game::doors::callAt(g.second,train) && game::doors::callAt(g.airport,train),"pass and terminate");
                check(g.airportBore(78500) && g.airportHall(77650).kind==ot::rail::GateSite::RopeSide &&
                      g.airportHall(77950).kind==0 && g.airportHall(78500).kind==ot::rail::GateSite::RopeIsland,"concourse");
                check(line.rightAtStop(78500) && line.enclosed(78500),"airport side");
            }
            line.reset(*path,true);
            check(!line.Gates.totsuka.kind && !line.Gates.shin.kind && !line.Gates.second.kind && !line.Gates.airport.kind,"clear on gallery");
        }
    }
    check(islands>0,"islands on the Yokosuka line");
    check(visits==6 && passes==14 && airports==2,"existing timetables");
    check(game::platformSlot(22)==22 && game::platformSlot(35)==30 && game::platformSlot(36)==31 &&
          game::platformSlot(37)<0 && game::platformSlot(-1)<0,"board atlas");
    std::cout<<"PASS 6 Shin-Koiwa calling services, 14 through, 2 airport, gallery reset\n";
}
