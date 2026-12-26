// Every service can be taken over at a later station, chosen in the menu.
#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "RouteRestrictions.h"
#include "RunSession.h"
#include "StationTravel.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>

using namespace ot;
namespace ex=ot::game::expansion;
int main(int argc,char** argv){
    const bool all=argc>1 && std::string(argv[1])=="all";
    const std::string part=argc>1 && !all?argv[1]:"0/1";const size_t share=size_t(part[2]-'0'),turn=size_t(part[0]-'0');
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    if(!data::loadScenarioBundleFromJson(raw.str(),*pack,errors) || !game::appendTokyo(*pack) || !game::appendChiba(*pack) ||
       !game::appendDown(*pack) || !game::sotetsu::append(*pack) || !game::hapi::append(*pack) || !game::tokyu::append(*pack) || !ex::append(*pack))return 2;
    for(auto& svc:pack->services)if(ex::working(svc.id) && !game::applyRestrictions(*pack,svc))return 2;
    int trips=0,bad=0;double slowest=0;std::string slowestId;
    for(size_t i=turn;i<pack->services.size();i+=share){
        const auto& svc=pack->services[i];
        const int last=int(svc.calls.size())-2;
        std::set<int> starts{std::min(1,last),last};
        if(all)starts.insert(last/2);
        auto live=game::RunSession::start(pack,data::sha256Hex(raw.str()),svc.id,"start-station");
        if(!live){std::cerr<<"FAIL load "<<svc.id<<"\n";++bad;continue;}
        for(int call:starts)if(call>0){
            const auto began=std::chrono::steady_clock::now();
            game::StationTravel travel;
            using Step=game::StationTravel::Step;
            auto step=travel.start(*live,call)?Step::Busy:Step::Failed;
            while(step==Step::Busy)step=travel.step(20000);
            std::unique_ptr<game::RunSession> run;
            if(step==Step::Arrived)run=travel.take();
            const double took=std::chrono::duration<double>(std::chrono::steady_clock::now()-began).count();
            if(took>slowest){slowest=took;slowestId=svc.id;}
            ++trips;
            const bool stands=run && run->state().currentSnapshot().callIndex==size_t(call) && !run->automatic() &&
                run->state().currentSnapshot().speedMps<.01;
            // From there the same train still reaches the next station.
            bool onward=false;
            if(stands && run->setAutomatic(true)){
                for(int t=0;t<60*60*60 && !onward;++t){
                    run->advance(sim::kFixedDt,{});
                    const auto& s=run->state().currentSnapshot();
                    if(s.phase==sim::RunPhase::Failed)break;
                    onward=s.callIndex>size_t(call);
                }
            }
            if(!stands || !onward){++bad;std::cerr<<"FAIL slot "<<i+1<<" "<<svc.id<<" call "<<call<<" "<<svc.calls[call].nodeId<<(stands?" onward":" start")<<"\n";}
        }
    }
    std::cout<<(bad?"FAIL ":"PASS ")<<trips<<" starts, "<<bad<<" bad, slowest "<<slowest<<" s "<<slowestId<<"\n";
    return bad?1:0;
}
