#include "RouteRestrictions.h"
#include "Alignment.h"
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
    REQUIRE(game::hapi::append(*pack) && !game::hapi::append(*pack));
    REQUIRE(game::applyRestrictions(*pack,pack->services.back()));
    const auto check=data::validateScenarioBundle(*pack);
    if(!check.ok)for(const auto& e:check.diagnostics)std::cerr<<e.code<<" "<<e.message<<std::endl;
    REQUIRE(check.ok);
    game::DepartureBoard board;
    REQUIRE(board.read(*pack,false)&&board.services.size()==42);
    for(int rapid : {1,0}){
        board.open=0;board.selectOption(3);
        board.open=1;board.selectOption(rapid);
        const auto& trip=board.current();
        REQUIRE(board.line()==3 && board.value(1)==rapid && board.options(2)==1);
        REQUIRE(trip.slot==40+rapid && trip.cars==2 && trip.stops==(rapid?5:20));
        auto session=game::RunSession::start(pack,data::sha256Hex("hapi"),trip.serviceId,"test");
        REQUIRE(session);
        const auto& run=session->state();
        const auto& path=run.resolvedPath();
        REQUIRE(path.totalLengthM==(rapid?54000:84300));
        rail::Alignment line;line.reset(path);
        REQUIRE(line.enclosed(8000.) && !line.enclosed(17000.) && !line.coastal(0.));
        REQUIRE(line.at(410.).axis.degrees()>0);
        if(rapid){
            REQUIRE(trip.seconds==2460 && trip.serviceId=="svc_hp_1023m");
            const int times[]={29040,30120,30540,30900,31500};
            const int stops[]={0,4,7,8,12};
            for(int i=0;i<5;++i){
                REQUIRE(run.service().calls[i].vertex==stops[i]);
                REQUIRE(run.service().calls[i].arrS==times[i]);
            }
        }
        std::set<int> styles;
        for(auto t:game::hapi::Meets)if(t.at<path.totalLengthM){
            REQUIRE(game::hapi::front(t,0,rapid)>game::hapi::front(t,1,rapid));
            styles.insert(t.style);
        }
        REQUIRE(styles.size()==5);
        if(argc>1)continue;
        REQUIRE(session->setAutomatic(true));
        for(int step=0;step<110000 && run.currentSnapshot().phase!=sim::RunPhase::Completed;++step){
            REQUIRE(run.currentSnapshot().phase!=sim::RunPhase::Failed);
            session->advance(4./60.,{});
        }
        REQUIRE(run.currentSnapshot().phase==sim::RunPhase::Completed);
        REQUIRE(int(run.stopRecords().size())==trip.stops-1);
    }
}
