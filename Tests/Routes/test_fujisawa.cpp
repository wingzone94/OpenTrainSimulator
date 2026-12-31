#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "RouteRestrictions.h"
#include "KosugiDistance.h"
#include "RunSession.h"
#include "Alignment.h"
#include "Announcement.h"
#include "TrafficPlan.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
using namespace ot;
#define CHECK(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;}}while(false)
int main(){
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    CHECK(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    CHECK(game::appendTokyo(*pack)&&game::appendChiba(*pack)&&game::appendDown(*pack));
    CHECK(game::sotetsu::append(*pack)&&game::hapi::append(*pack)&&game::tokyu::append(*pack));
    CHECK(game::expansion::append(*pack)&&game::extendKosugi(*pack));
    CHECK(data::validateScenarioBundle(*pack).ok);
    game::DepartureBoard menu;
    CHECK(menu.read(*pack,false));
    for(int slot:{221,224,227,228,303,304}){
        const auto& item=menu.services.at(menu.rowFor(slot));
        CHECK(item.cars==6 && item.series==int(data::TrainSeries::Odakyu3000));
    }
    for(int slot:{222,223,225,226,307,308}){
        const auto& item=menu.services.at(menu.rowFor(slot));
        CHECK(item.cars==10 && item.series==int(data::TrainSeries::Odakyu4000));
    }
    int airports=0;
    for(int row:menu.trains(game::DepartureBoard::East))if(menu.services[row].node=="narita_airport")++airports;
    CHECK(airports==2);
    using OdBoard=game::DepartureBoard;
    const auto mainRows=menu.menuTrains(OdBoard::OdakyuMain);
    namespace ex=ot::game::expansion;
    const char* names[]={"新宿","代々木上原","下北沢","登戸","新百合ヶ丘","町田","相模大野","中央林間","大和","湘南台","藤沢"};
    CHECK(!ex::working("svc_b3_oe_rapid_4000") && !ex::working("svc_b3_ow_rapid_4000"));
    const auto hash=data::sha256Hex(raw.str()+"-through");
    for(int slot:{223,226}){
        const bool up=slot==226;
        auto& train=pack->services.at(slot-1);
        const auto* w=ex::atSlot(slot);
        CHECK(w && train.id==w->id && ex::fujisawaRapid(w->route));
        CHECK(train.pathId==(up?"p_b3_xu":"p_b3_xf") && train.calls.size()==11);
        const auto* c=ex::serviceInfo(train.id);
        CHECK(c && c==ex::pathInfo(train.pathId) && c->count==41 && c->length()==55400);
        CHECK(std::string_view(ex::citySign(w->route,w->pattern,data::TrainSeries::Odakyu4000))==(up?"RapidUp":"RapidFujisawa"));
        const auto* voice=audio::service(train.id);
        CHECK(voice && std::string_view(voice->train)==(up?"Train_109":"Train_113"));
        const auto row=menu.rowFor(slot);
        const auto eno=menu.trains(OdBoard::OdakyuEno);
        CHECK(std::count(eno.begin(),eno.end(),row)==1 && std::count(mainRows.begin(),mainRows.end(),row)==1);
        menu.chooseLine(OdBoard::OdakyuMain);
        menu.apply({OdBoard::Zone::Train,int(std::find(mainRows.begin(),mainRows.end(),row)-mainRows.begin())});
        const auto& d=menu.current();
        CHECK(d.slot==slot && d.calls.size()==11 && menu.halts().size()==41);
        CHECK(d.origin==names[up?10:0] && d.end==names[up?0:10] && d.end==d.destination());
        CHECK(std::string_view(d.kind())=="快速急行");
        CHECK(train.calls.front().vertex==0 && train.calls.back().vertex==40);
        CHECK(train.calls.back().arrS-train.calls.front().depS==3180);
        for(int i=0;i<11;++i){
            const auto& call=train.calls[i];
            CHECK(audio::station(call.nodeId) && d.calls[i]==names[up?10-i:i] && d.calls[i]==c->stops[call.vertex].name);
        }
        CHECK(game::applyRestrictions(*pack,train));
        auto run=game::RunSession::start(pack,hash,train.id,"through");
        CHECK(run && run->setAutomatic(true));
        const auto& sim=run->state();
        const auto& s=sim.currentSnapshot();
        const auto& path=sim.resolvedPath();
        rail::Alignment line;line.reset(path);
        CHECK(path.totalLengthM==55400. && s.pathM==0.);
        CHECK(line.Branch.board(up?0:40)==1085 && line.Branch.board(up?40:0)==1025);
        while(s.phase!=sim::RunPhase::Completed){
            if(s.phase==sim::RunPhase::Failed || s.tick>1200000 || !run->advance(4./60.,{})){
                std::cerr<<"stopped "<<slot<<" "<<s.pathM<<" "<<s.tick<<std::endl;return 1;
            }
        }
        CHECK(sim.stopRecords().size()+1==train.calls.size());
        std::cout<<slot<<" "<<train.id<<" "<<path.totalLengthM<<"m "<<s.tick<<" ticks, "<<sim.stopRecords().size()<<" stops"<<std::endl;
    }
    for(int slot:{303,304,307,308}){
        auto& train=pack->services.at(slot-1);
        CHECK(game::applyRestrictions(*pack,train));
        auto run=game::RunSession::start(pack,hash,train.id,"through");
        CHECK(run && run->setAutomatic(true));
        const auto& sim=run->state();
        const auto& s=sim.currentSnapshot();
        rail::Alignment line; line.reset(sim.resolvedPath());
        CHECK(line.updateFujisawa(sim));
        const auto mark=line.fuji.stopM;
        bool arrival=false,swapped=false;
        rail::Pose rear;
        bool right=false;
        while(s.phase!=sim::RunPhase::Completed){
            CHECK(s.phase!=sim::RunPhase::Failed && s.tick<1200000 && run->advance(4./60.,{}));
            if(std::abs(s.pathM-mark)>4.)continue;
            line.updateFujisawa(sim);
            if(s.phase!=sim::RunPhase::Stopped)continue;
            if(!line.fuji.outbound){
                CHECK(!swapped);
                rear=line.at(s.pathM-line.fuji.lengthM);
                right=line.rightAtStop(s.pathM);
                arrival=true;
            }else if(!swapped){
                CHECK(arrival);
                auto nose=line.cab(s.pathM);
                CHECK((nose.p-rear.p).length()<.02);
                CHECK((nose.axis+rear.axis).length()<.001);
                CHECK(right!=line.rightAtStop(s.pathM));
                swapped=true;
                std::cout<<slot<<" changed cabs at "<<s.pathM<<" m at tick "<<s.tick<<std::endl;
            }
        }
        CHECK(swapped && sim.stopRecords().size()+1==train.calls.size());
    }
}
