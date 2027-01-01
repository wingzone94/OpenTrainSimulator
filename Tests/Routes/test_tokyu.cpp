#include "DepartureBoard.h"
#include "RunSession.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "ConsistDatums.h"
#include "Alignment.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <set>
using namespace ot;
#define REQUIRE(x) do { if(!(x)){std::cerr<<"failure line "<<__LINE__<<" "<<#x<<std::endl;return 1;} } while(false)
int main(int argc,char**) {
    namespace ex=game::expansion;
    namespace sites=rail::sagami;
    using R=ex::Route;
    REQUIRE(!sites::modernGates("qs_nakameguro") && !sites::modernGates("qs_hiyoshi"));
    for(R route:{R::EbinaOgawa,R::ShonanOgawa,R::EbinaKawagoe,R::ShonanKawagoe,
                 R::ToyokoUp,R::ToyokoDown,R::MeguroUp,R::MeguroDown}){
        rail::BranchTrack line;
        line.info=ex::get(route);
        REQUIRE(line.info);
        int fitted=0;
        for(int i=0;i<line.info->count;++i){
            const std::string_view stop=line.info->stops[i].id;
            if(!sites::modernGates(stop))continue;
            ++fitted;
            const auto p=line.station(i);
            int working=0;
            for(int j=0;j<p.ownFaces;++j)if(p.serves(j))++working;
            REQUIRE(working==1);
            REQUIRE(p.ownFaces==2 || p.ownFaces==4);
            if(stop=="sk_shinyokohama")REQUIRE(p.roads==3 && p.platforms==2 && p.ownFaces==4);
            if(stop=="sk_nakameguro" || stop=="tq_nakameguro")
                REQUIRE(line.hibiyaPlatforms(i) && p.roads==4 && p.platforms==2);
            if(stop=="mg_hiyoshi")REQUIRE(line.cars()==8);
        }
        const int expected=route==R::EbinaOgawa?5:route==R::ShonanOgawa?4:
            route==R::EbinaKawagoe?1:route==R::ShonanKawagoe?0:ex::meguro(route)?1:2;
        REQUIRE(fitted==expected);
    }
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack)&&game::appendChiba(*pack)&&game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack)&&!game::sotetsu::append(*pack));
    namespace so=game::sotetsu;
    namespace tk=game::tokyu;
    REQUIRE(game::hapi::append(*pack) && tk::append(*pack) && !tk::append(*pack));
    const auto check=data::validateScenarioBundle(*pack);
    if(!check.ok)for(const auto& e:check.diagnostics)std::cerr<<e.code<<" "<<e.message<<std::endl;
    REQUIRE(check.ok);
    game::DepartureBoard board;
    REQUIRE(board.read(*pack,false) && board.services.size()==52);
    std::set<std::string> ids;
    REQUIRE(board.services[41].serviceId=="svc_hp_1023m" && board.services[40].serviceId=="svc_hp_daishoji");
    for(int d:{0,1})for(int i=0;i<so::ThroughTypes;++i){
        const auto& item=tk::Fleet[i];
        const int slot=so::slotOf(d,0,i+3);
        REQUIRE(slot==42+5*d+i && so::kindOf(slot)==0 && so::direction(slot)==d);
        board.pick(slot);
        const auto trip=board.current();
        REQUIRE(trip.slot==slot && trip.series==int(item.series) && trip.cars==item.cars && trip.stops==5);
        REQUIRE(board.line()==game::DepartureBoard::Sagami);
        REQUIRE(ids.insert(trip.serviceId).second);
        data::TrainSeries series{};
        REQUIRE(data::parseTrainSeries(item.code,series) && series==item.series && data::trainSeriesToString(series)==item.code);
        const auto& current=pack->services[slot-1];
        const auto& pattern=pack->services[so::slotOf(d,0,0)-1];
        REQUIRE(current.id==trip.serviceId && current.pathId==pattern.pathId && current.calls.size()==pattern.calls.size());
        REQUIRE(current.speedBands.size()==pattern.speedBands.size() && current.seed==24000+slot-so::First);
        for(size_t n=0;n<current.calls.size();++n)REQUIRE(current.calls[n].nodeId==pattern.calls[n].nodeId);
        for(size_t n=0;n<current.speedBands.size();++n)
            REQUIRE(current.speedBands[n].limitMps==pattern.speedBands[n].limitMps);
        auto session=game::RunSession::start(pack,data::sha256Hex("tokyu"),trip.serviceId,"test");
        REQUIRE(session);
        const auto& run=session->state();
        const auto& path=run.resolvedPath();
        REQUIRE(path.totalLengthM==24600 && path.vertexNodeIds.size()==18);
        REQUIRE(path.vertexNodeIds.front()==(d?"so_yokohama":"so_ebina"));
        auto cars=game::renderConsist(run.resolvedFormation().cars);
        REQUIRE(int(cars.size())==item.cars && cars.back().tail==-20.f*item.cars);
        REQUIRE(!cars.front().layout.reverse && cars.back().layout.reverse);
        for(size_t n=0;n<cars.size();++n){
            const auto& car=cars[n];
            REQUIRE(car.layout.tokyuBody>=0 && (car.layout.kind==game::CarKind::Front)==(n==0 || n+1==cars.size()));
            REQUIRE(!car.layout.green() && car.layout.geometry().portals==4);
            for(int k=0;k<4;++k)REQUIRE(car.door(k)>car.tail+1.35 && car.door(k)<car.nose-1.35);
        }
        REQUIRE(board.trains(game::DepartureBoard::Sagami).size()==34 && so::slotOf(d,1,i+3)<0);
        if(argc>1 && i>1)continue;
        REQUIRE(session->setAutomatic(true));
        for(int step=0;step<55000 && run.currentSnapshot().phase!=sim::RunPhase::Completed;++step){
            REQUIRE(run.currentSnapshot().phase!=sim::RunPhase::Failed);
            session->advance(4./60.,{});
        }
        REQUIRE(run.currentSnapshot().phase==sim::RunPhase::Completed && run.stopRecords().size()==4);
        std::cout<<trip.serviceId<<" PASS "<<trip.cars<<" cars "<<run.currentSnapshot().tick/60.<<" s"<<std::endl;
    }
    REQUIRE(ids.size()==10);
    pack->units.back().carIds.pop_back();
    REQUIRE(!data::validateScenarioBundle(*pack).ok);
}
