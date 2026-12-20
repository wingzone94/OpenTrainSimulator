#include "DepartureBoard.h"
#include "RunSession.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "ConsistDatums.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <set>
using namespace ot;
#define REQUIRE(x) do { if(!(x)){std::cerr<<"failure line "<<__LINE__<<" "<<#x<<std::endl;return 1;} } while(false)
int main(int argc,char**) {
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack)&&game::appendChiba(*pack)&&game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack)&&!game::sotetsu::append(*pack));
    const auto check=data::validateScenarioBundle(*pack);
    if(!check.ok)for(const auto& e:check.diagnostics)std::cerr<<e.code<<" "<<e.message<<std::endl;
    REQUIRE(check.ok);
    game::DepartureBoard board;
    REQUIRE(board.read(*pack,false)&&board.services.size()==40);
    std::set<std::string> ids;
    const int stops[]={5,10,12,18};
    for(int i=0;i<24;++i){
        int d=i/12,k=i%12/3,j=i%3;
        board.open=0;board.selectOption(1+d);
        board.open=1;board.selectOption(k);
        board.open=2;board.selectOption(j);
        const auto& trip=board.current();
        REQUIRE(trip.slot==16+i && trip.series==3+j && trip.cars==10 && trip.stops==stops[k]);
        REQUIRE(ids.insert(trip.serviceId).second);
        auto session=game::RunSession::start(pack,data::sha256Hex("sotetsu"),trip.serviceId,"test");
        REQUIRE(session);
        const auto& run=session->state();
        const auto& path=run.resolvedPath();
        REQUIRE(path.totalLengthM==24600 && path.vertexNodeIds.size()==18);
        REQUIRE(path.vertexNodeIds.front()==(d?"so_yokohama":"so_ebina"));
        auto cars=game::renderConsist(run.resolvedFormation().cars);
        REQUIRE(cars.size()==10 && cars.back().tail==-200.f);
        for(const auto& c:cars)REQUIRE(!c.layout.green() && c.layout.geometry().portals==4);
        double m=0.;
        for(const auto& b:run.service().speedBands) {
            REQUIRE(b.startM==m && b.endM>m && b.limitMps>0 && b.limitMps<=100./3.6);
            m=b.endM;
        }
        REQUIRE(m==24600.);
        if(argc>1 && i)continue;
        REQUIRE(session->setAutomatic(true));
        for(int step=0;step<65000 && run.currentSnapshot().phase!=sim::RunPhase::Completed;++step){
            REQUIRE(run.currentSnapshot().phase!=sim::RunPhase::Failed);
            session->advance(4./60.,{});
        }
        REQUIRE(run.currentSnapshot().phase==sim::RunPhase::Completed);
        REQUIRE(int(run.stopRecords().size())==trip.stops-1);
        std::cout<<trip.serviceId<<" PASS "<<trip.stops<<std::endl;
    }
    REQUIRE(ids.size()==24);
    std::cout<<"24 selections PASS"<<std::endl;
}
