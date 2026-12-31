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
    int airports=0;
    for(int row:menu.trains(game::DepartureBoard::East))if(menu.services[row].node=="narita_airport")++airports;
    CHECK(airports==2);
    using OdBoard=game::DepartureBoard;
    const auto mainRows=menu.menuTrains(OdBoard::OdakyuMain);
    for(int slot=303;slot<=310;++slot){
        menu.chooseLine(OdBoard::OdakyuMain);
        const auto row=menu.rowFor(slot);
        const auto it=std::find(mainRows.begin(),mainRows.end(),row);
        CHECK(it!=mainRows.end() && std::count(mainRows.begin(),mainRows.end(),row)==1);
        menu.apply({OdBoard::Zone::Train,int(it-mainRows.begin())});
        CHECK(menu.line()==OdBoard::OdakyuMain && menu.current().slot==slot);
        CHECK(std::string(menu.current().kind())==(slot<307?"各駅停車":"急行"));
        const auto branch=(slot-303)%4<2?OdBoard::OdakyuEno:OdBoard::OdakyuTama;
        CHECK(OdBoard::routeOf(menu.current())==branch);
        if(slot>=307){
            const auto& express=pack->services.at(slot-1);
            const auto& local=pack->services.at(slot-5);
            CHECK(express.pathId==local.pathId && express.calls.size()<local.calls.size());
            CHECK(menu.halts().size()==local.calls.size());
            CHECK(express.calls.front().nodeId==local.calls.front().nodeId);
            CHECK(express.calls.back().nodeId==local.calls.back().nodeId);
            CHECK(express.calls.back().arrS-express.calls.front().depS<local.calls.back().arrS-local.calls.front().depS);
        }
        menu.chooseLine(branch);
        CHECK(menu.line()==branch);
        menu.chooseLine(OdBoard::OdakyuMain);
        CHECK(menu.current().slot==slot);
    }
    using Board=game::DepartureBoard;
    CHECK(Board::companyOf(Board::TozaiToyo)==Board::MetroCo);
    int tsudanuma=0,katsutadai=0;
    for(int row:menu.trains(Board::TozaiToyo)){
        const auto& service=menu.services[row];
        if(service.end=="津田沼")++tsudanuma;
        if(service.end=="東葉勝田台")++katsutadai;
    }
    CHECK(tsudanuma==4 && katsutadai==5);
    std::ifstream sliceFile(OT_REPO_ROOT "/Data/Slice/kurihama_zushi_slice.json");
    std::ostringstream sliceRaw; sliceRaw<<sliceFile.rdbuf();
    data::ScenarioBundle slice;
    CHECK(data::loadScenarioBundleFromJson(sliceRaw.str(),slice,errors));
    CHECK(menu.read(slice,true));
    size_t legs=0;
    for(auto& train:slice.services){
        auto* voice=audio::service(train.id);
        CHECK(voice);
        for(size_t i=1;i<train.calls.size();++i){
            auto* next=audio::station(train.calls[i].nodeId);
            CHECK(next);
            for(int mode:{0,1,2})for(bool near:{true,false})
                CHECK(!audio::talk(voice,next,i-1,i+1==train.calls.size(),near,800.,mode).empty());
            ++legs;
        }
    }
    for(auto& train:pack->services){
        CHECK(game::applyRestrictions(*pack,train));
        const auto* voice=audio::service(train.id);
        if(!voice)std::cerr<<train.id<<std::endl;
        if(train.id.find("svc_b3_qu_")==0){
            CHECK(voice && std::string(voice->hail)=="Hail_mm");
        }
        CHECK(voice);
        for(size_t i=1;i<train.calls.size();++i){
            auto* next=audio::station(train.calls[i].nodeId);
            if(!next)std::cerr<<train.id<<" "<<train.calls[i].nodeId<<std::endl;
            CHECK(next);
            for(int mode:{0,1,2})for(bool near:{true,false})
                CHECK(!audio::talk(voice,next,i-1,i+1==train.calls.size(),near,800.,mode).empty());
            ++legs;
        }
    }
    std::cout<<(pack->services.size()+slice.services.size())<<" services, "<<legs<<" legs with announcements"<<std::endl;
    CHECK(data::validateScenarioBundle(*pack).ok);
    const auto hash=data::sha256Hex(raw.str()+"-through");
    traffic::KosugiClock clock;
    CHECK(clock.advance(4.,400,true)==0. && clock.advance(4.,460,false)==1.);
    for(int slot:{9,10,13,game::expansion::AirportSlot,297,298,299,300,301,302,303,304,305,306,307,308,309,310,311,312,313,314,315,316,317,318,319,320,321,322}){
        auto& train=pack->services.at(slot-1);
        if(slot>=315 && slot<=322){
            const auto* job=game::expansion::atSlot(slot);
            CHECK(job && game::expansion::sotokyu(job->route));
            const bool jr=slot>=318;
            const char* expected=slot<=320?"特急":"各駅停車";
            int boundaries=0;
            for(size_t i=0;i<train.calls.size();++i){
                const auto& node=train.calls[i].nodeId;
                if(!jr && node=="sk_shinyokohama"){expected="急行";++boundaries;}
                if(jr && node=="sk_hazawa"){expected="各駅停車";++boundaries;}
                if(jr && node=="sk_osaki"){expected="快速";++boundaries;}
                if(jr && node=="sk_omiya"){expected="各駅停車";++boundaries;}
                CHECK(std::string_view(game::expansion::connectionClass(job->route,job->pattern,train,i))==expected);
            }
            CHECK(boundaries==(jr?3:1));
        }
        auto run=game::RunSession::start(pack,hash,train.id,"through");
        CHECK(run && run->setAutomatic(true));
        const auto& sim=run->state();
        const auto& s=sim.currentSnapshot();
        const auto& path=sim.resolvedPath();
        rail::Alignment line;line.reset(path);
        if(slot<297){
            bool checked=false;
            for(size_t i=0;i<path.edgeIds.size();++i)if(path.edgeIds[i]=="e_09c"||path.edgeIds[i]=="down_e_09c"){
                CHECK(path.cumulativeM[i+1]-path.cumulativeM[i]==6400.);
                checked=true;
            }
            CHECK(checked && line.longKosugi && line.Metro.active());
            if(slot==13)CHECK(line.down && line.location(0.)==64565.);
            if(slot==game::expansion::AirportSlot)CHECK(line.Branch.mark(0)==64810.);
        }
        while(s.phase!=sim::RunPhase::Completed){
            if(s.phase==sim::RunPhase::Failed || s.tick>1200000 || !run->advance(4./60.,{})){
                std::cerr<<"stopped "<<slot<<" "<<s.pathM<<" "<<s.tick<<std::endl;return 1;
            }
        }
        CHECK(sim.stopRecords().size()+1==train.calls.size());
        std::cout<<slot<<" "<<train.id<<" "<<path.totalLengthM<<"m "<<s.tick<<" ticks, "<<sim.stopRecords().size()<<" stops"<<std::endl;
    }
}
