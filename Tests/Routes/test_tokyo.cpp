#include "TokyoService.h"
#include "RunSession.h"
#include "RouteGuide.h"
#include "Alignment.h"
#include "TrafficPlan.h"
#include "Headboard.h"
#include "Data/OTDigest.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
using namespace ot;
int main() {
    int pass=0,fail=0;
    auto check=[&](bool ok,const char* label) {
        std::cout<<(ok?"PASS ":"FAIL ")<<label<<'\n';
        (ok?pass:fail)++;
    };
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json",std::ios::binary);
    std::ostringstream bytes;bytes<<file.rdbuf();
    std::vector<data::Diagnostic> errors;
    if (!data::loadScenarioBundleFromJson(bytes.str(),*pack,errors))return 2;
    const auto original=data::validateScenarioBundle(*pack);
    if(!original.ok || !game::appendTokyo(*pack))return 2;
    auto hash=data::sha256Hex(bytes.str()+game::TokyoRevision);
    const auto& service=pack->services.back();
    auto run=game::RunSession::start(pack,hash,service.id,"tokyo_test");
    if(!run)return 2;
    const auto& sim=run->state();
    const auto& s=sim.currentSnapshot();
    const auto& path=sim.resolvedPath();
    const std::vector<std::string> stops={"zushi","kamakura","kita_kamakura","ofuna","totsuka",
        "higashi_totsuka","hodogaya","yokohama","shin_kawasaki","musashi_kosugi","nishi_oi",
        "shinagawa","shimbashi","tokyo"};
    check(path.vertexNodeIds==stops && path.cumulativeM.back()==26500,"14 stops, 26.5 compressed km");
    check(s.carCount==15 && s.pathM==0 && s.phase==sim::RunPhase::Ready &&
          service.events.empty() && service.calls.back().arrS==3525,"depart Zushi already coupled");
    check(game::headboardPage(stops.back(),false)==10,"Tokyo headboard");
    game::RouteGuide guide;
    guide.build(path,service,sim.nodeNames());
    check(guide.points.size()==19 && guide.points.back().name=="東京" && guide.next(0)->name=="鎌倉",
          "guide and adjacent lines");
    rail::Alignment line,full;
    line.reset(path);
    full.reset(original.resolvedPaths.at(2));
    bool same=true;
    for (int i=-325;i<=26500;i+=5)
        same=same && (line.point(i)-full.point(i+12000)).length()<1.e-6 &&
            line.height(i)==full.height(i+12000) && line.enclosed(i)==full.enclosed(i+12000);
    check(same && line.height(6660)>10.,"grade, tunnel and centreline stay registered");
    for (bool down:{false,true}) {
        bool roofOK=true;
        for(int i=0;i<10;++i) {
            int active=0,folded=0;
            traffic::visitRoof(traffic::Sotetsu,i,down,[&](traffic::RoofPart p) {
                active+=p.kind==traffic::Single;
                folded+=p.kind==traffic::FoldSingle;
            });
            const int number=10-i;
            roofOK=roofOK && active==int(number==3 || number==5 || number==9)
                          && folded==int(number==5);
        }
        check(roofOK,down?"Saikyo reversed path roof order":"Saikyo roof order from car 10");
    }
    traffic::City city(path);
    check(city.yokohama==13500 && city.kosugi==18460,"anchor positions");
    check(!traffic::City(original.resolvedPaths.back()).active(),"no spill onto Ofuna terminus");
    check(traffic::City::deckY(400)<0 && traffic::City::deckY(1180)>0 && traffic::City::deckY(1580)<-10 &&
          traffic::City::deckZ(1580)>9,"Shinkansen rises over approach to Nishi-Oi");
    check(run->setAutomatic(true),"assistance can start");
    std::set<int> seen,along;
    bool crossing=false,both=false,correct=true;
    std::string save;
    while(s.tick<300000 && s.phase!=sim::RunPhase::Completed && s.phase!=sim::RunPhase::Failed) {
        if(run->advance(sim::kFixedDt,{})!=1)return 3;
        auto nearby=traffic::cityTraffic(city,s.pathM);
        for(const auto& a:{nearby.fast,nearby.local,nearby.crossing}) {
            if(!a.visible())continue;
            seen.insert(a.family);
            if(a.yaw==180.f)along.insert(a.family);
            if(a.family==traffic::Tsurumi && a.yaw==90 && a.height>=9)crossing=true;
            if (a.family==traffic::N700A || a.family==traffic::N700S)
                correct=correct && s.pathM>=city.kosugi && s.pathM<city.kosugi+1590;
        }
        if(nearby.fast.visible() && nearby.local.visible() && nearby.fast.family==traffic::N700A)both=true;
        if(save.empty() && s.pathM>18800)save=run->save();
    }
    check(seen==std::set<int>{14,15,16,17,18} && correct,"all five new train types encountered");
    check(along==std::set<int>{14,16,18} && both && crossing,"overtake, overlap and Tsurumi crossing");
    check(s.phase==sim::RunPhase::Completed && s.callIndex==13 && s.carCount==15 &&
          sim.stopRecords().size()==13 && sim.stopRecords().back().nodeId=="tokyo","Tokyo terminus");
    bool marks=true;
    for(const auto& stop:sim.stopRecords()) {
        marks=marks && stop.nodeId==stops.at(stop.callIndex) && std::abs(stop.errorM)<=.5;
        std::cout<<stop.nodeId<<" tick="<<stop.tick<<" error_m="<<stop.errorM<<'\n';
    }
    check(marks,"all arrival marks within half metre");
    auto resume=game::RunSession::open(pack,hash,service.id,save,false);
    check(resume && resume->state().currentSnapshot().pathM>18800 && !resume->automatic(),"mid-route save");
    auto replay=game::RunSession::open(pack,hash,service.id,run->save(),true);
    if(!replay)return 4;
    while(!replay->finished() && replay->advance(4*sim::kFixedDt,{})>0){}
    const auto& end=replay->state().currentSnapshot();
    check(replay->finished() && end.tick==s.tick && end.phase==s.phase && end.pathM==s.pathM,"replay to Tokyo");
    check(!game::RunSession::open(pack,data::sha256Hex(bytes.str()),service.id,save,false),
          "disjoint hashes for previous services");
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
