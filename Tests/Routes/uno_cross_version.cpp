// Built twice by check_uno_saves.sh. The writer has only Beta 3 headers,
// implementation and route data. The reader uses the current worktree.
#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "RouteRestrictions.h"
#include "RunSession.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace ot;
namespace branch=ot::game::expansion;
#define CHECK(v) do { if(!(v)){std::cerr<<"Uno tape "<<__LINE__<<" "<<#v<<"\n";return 1;} }while(false)

static std::string contents(const std::string& file) {
    std::ifstream f(file,std::ios::binary);
    std::ostringstream s;s<<f.rdbuf();
    return s.str();
}
static std::string sample(const game::RunSession& run) {
    const auto& train=run.state().service();
    const auto frame=run.state().currentSnapshot();
    std::ostringstream s;
    s<<std::setprecision(17)<<train.id<<" "<<train.formationId<<" "<<train.calls[0].depS
     <<" "<<run.state().resolvedFormation().cars.size()<<" "<<frame.tick
     <<" "<<frame.pathM<<" "<<frame.speedMps<<"\n";
    return s.str();
}
int main(int argc,char** argv) {
    CHECK(argc==3);
    for(int slot:{59,60,61}){
        auto pack=std::make_shared<data::ScenarioBundle>();
        std::vector<data::Diagnostic> errors;
        auto bytes=contents(std::string(argv[1])+"/Data/Routes/yokosuka_local.json");
        CHECK(data::loadScenarioBundleFromJson(bytes,*pack,errors));
        CHECK(game::appendTokyo(*pack) && game::appendChiba(*pack) && game::appendDown(*pack));
        CHECK(game::sotetsu::append(*pack) && game::hapi::append(*pack) && game::tokyu::append(*pack));
        bytes+=game::TokyoRevision;
        bytes+=game::ChibaRevision;
        bytes+=game::DownRevision;
        bytes+=game::sotetsu::Revision;
        bytes+=game::hapi::Revision;
        bytes+=game::tokyu::Revision;
#ifdef OT_UNO_BETA3_WRITER
        CHECK(branch::append(*pack));
        const auto epoch=branch::Revision;
#else
        CHECK(branch::previousUnoAvailable(slot));
        CHECK(branch::append(*pack,true));
        const auto epoch=branch::versionFor(slot,true);
#endif
        auto& service=pack->services.at(slot-1);
        CHECK(game::applyRestrictions(*pack,service) && data::validateScenarioBundle(*pack).ok);
        const auto digest=data::sha256Hex(bytes+epoch+"/route-limits-v1");
        const auto path=std::string(argv[2])+"/"+std::to_string(slot);
#ifdef OT_UNO_BETA3_WRITER
        auto run=game::RunSession::start(pack,digest,service.id,"compatibility");
        CHECK(run && run->setAutomatic(true));
        for(int i=0;i<900;++i)CHECK(run->advance(4./60.,{}));
        CHECK(run->state().currentSnapshot().pathM>30);
        std::ofstream(path+".otr",std::ios::binary)<<run->save();
        std::ofstream(path+".state",std::ios::binary)<<sample(*run);
        std::cout<<"Beta 3 "<<sample(*run);
#else
        const auto tape=contents(path+".otr"), state=contents(path+".state");
        const auto fresh=data::sha256Hex(bytes+branch::versionFor(slot)+"/route-limits-v1");
        CHECK(!game::RunSession::open(pack,fresh,service.id,tape,false));
        auto run=game::RunSession::open(pack,digest,service.id,tape,false);
        CHECK(run && !run->replaying() && sample(*run)==state);
        auto replay=game::RunSession::open(pack,digest,service.id,tape,true);
        CHECK(replay && replay->replaying());
        for(int n=0;n<4000 && !replay->finished();++n)CHECK(replay->advance(1./60.,{}));
        CHECK(replay->finished() && sample(*replay)==state);
        std::cout<<"PASS resume and playback "<<state;
        const auto next=run->save();
        CHECK(run->advance(1./60.,{}));
        auto reread=game::RunSession::open(pack,digest,service.id,next,false);
        CHECK(reread && reread->advance(1./60.,{}) && sample(*run)==sample(*reread));
#endif
    }
}
