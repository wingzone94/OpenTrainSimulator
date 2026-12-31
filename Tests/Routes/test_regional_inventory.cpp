#include "DepartureBoard.h"
#include "Crowd.h"
#include "Data/OTDataValidator.h"
#include "RouteRestrictions.h"
#include "KosugiDistance.h"
#include "Transfers.h"
#include "Data/OTDigest.h"
#include "RunSession.h"
#include "GroundLevel.h"
#include "BranchTerrain.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
using namespace ot;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<std::endl;return 1;} } while(false)
int main(int argc,char** argv){
    const bool drive=argc>1 && std::string(argv[1])=="drive";
    const bool trials=drive || (argc>1 && std::string(argv[1])=="trials");
    namespace ex=game::expansion;
    game::DepartureBoard board;
    std::set<std::string> paths,services;
    std::set<int> slots;
    size_t withTransfers=0,calls=0;
    for(bool slice:{false,true}){
        std::ifstream f(std::string(OT_REPO_ROOT)+(slice?"/Data/Slice/kurihama_zushi_slice.json":"/Data/Routes/yokosuka_local.json"));
        std::ostringstream raw;raw<<f.rdbuf();
        auto dataPack=std::make_shared<data::ScenarioBundle>();
        auto& pack=*dataPack;
        std::vector<data::Diagnostic> errors;
        CHECK(f && data::loadScenarioBundleFromJson(raw.str(),pack,errors));
        if(!slice){
            CHECK(game::appendTokyo(pack)&&game::appendChiba(pack)&&game::appendDown(pack));
            CHECK(game::sotetsu::append(pack)&&game::hapi::append(pack)&&game::tokyu::append(pack));
            CHECK(game::expansion::append(pack)&&game::extendKosugi(pack));
            if(trials)CHECK(ex::appendTrials(pack));
        }
        for(auto& trip:pack.services)CHECK(game::applyRestrictions(pack,trip));
        CHECK(data::validateScenarioBundle(pack).ok);
        CHECK(board.read(pack,slice));
        auto hash=data::sha256Hex(raw.str()+"/trial");
        for(const auto& t:pack.services){
            CHECK(services.insert(t.id).second);
            paths.insert(t.pathId);
            const auto row=std::find_if(board.services.begin(),board.services.end(),[&](const auto& x){return x.serviceId==t.id;});
            CHECK(row!=board.services.end() && slots.insert(row->slot).second);
            const auto& d=*row;
            CHECK(game::crowdOf(d)>=5 && game::crowdOf(d)<=180);
            const auto group=game::DepartureBoard::routeOf(d);
            int changes=0;
            CHECK(t.calls.size()==d.calls.size() && t.calls.size()>=2);
            for(size_t i=1;i<t.calls.size();++i){
                const auto& c=t.calls[i];
                CHECK(c.vertex>t.calls[i-1].vertex && c.arrS>=t.calls[i-1].depS);
                if(game::connections(c.nodeId,t.calls.back().nodeId,t.id).count)++changes;
            }
            if(d.slot>ex::Last){
                const auto* w=ex::atSlot(d.slot);
                const auto* c=ex::pathInfo(t.pathId);
                CHECK(w && c && ex::pilot(w->route) && c==ex::serviceInfo(t.id) && c==ex::get(w->route));
                CHECK(group>=game::DepartureBoard::TrialGroup0 && d.end==w->destination);
                CHECK(w->model>=0 && d.cars==ex::stockCars(w->model));
                auto run=game::RunSession::start(dataPack,hash,d.serviceId,"regional");
                CHECK(run && run->setAutomatic(true));
                const auto& sim=run->state();
                const auto& path=sim.resolvedPath();
                const auto& state=sim.currentSnapshot();
                rail::BranchTerrain terrain;
                terrain.load(path);
                CHECK(terrain.profile && terrain.profile->size==c->length()/25+1);
                CHECK(path.totalLengthM==c->length() && d.cars<=terrain.cars());
                for(int i=0;i<c->count;++i){
                    CHECK(c->stops[i].m==path.cumulativeM[i] && c->stops[i].id==path.vertexNodeIds[i]);
                    CHECK(std::isfinite(terrain.heading(path.cumulativeM[i])));
                    (void)terrain.station(i);
                    (void)terrain.board(i);
                }
                for(int m=0;m<c->length();m+=25){
                    CHECK(std::abs(terrain.heading(m+25)-terrain.heading(m))<=5.501);
                    CHECK(std::abs(terrain.level(m+25)-terrain.level(m))<=.626);
                    const auto& leg=ex::pilotLeg(w->route,m);
                    CHECK(leg.route==w->route && leg.start<=m && m<leg.end);
                    CHECK(leg.wired || w->model==ex::stock(data::TrainSeries::SeriesHC85));
                }
                if(w->route==ex::Route::PilotZA){
                    CHECK(d.origin=="八王子" && d.end=="大宮" && d.calls.size()==11);
                    CHECK(!terrain.station(5).right && terrain.station(10).right);
                    CHECK(terrain.base(23000.)==4.);
                    int covered=0;
                    terrain.tunnels([&](const rail::RegionBore& span){if(span.start<span.end && span.end<path.totalLengthM)++covered;});
                    CHECK(covered==3);
                }
                if(w->route==ex::Route::PilotZ0 || w->route==ex::Route::PilotZ2){
                    CHECK(d.origin=="東京" && d.end==(w->route==ex::Route::PilotZ0?"勝浦":"成東"));
                    for(const auto& name:{"蘇我","誉田","大網"})CHECK(std::find(d.calls.begin(),d.calls.end(),name)!=d.calls.end());
                }
                if(drive){
                    bool saved=false;
                    while(state.phase!=sim::RunPhase::Completed){
                        CHECK(state.phase!=sim::RunPhase::Failed && state.tick<3000000 && run->advance(4./60.,{}));
                        if(!saved && state.pathM>500.){
                            auto copy=game::RunSession::open(dataPack,hash,d.serviceId,run->save(),false);
                            CHECK(copy && copy->state().currentSnapshot().pathM==state.pathM);
                            saved=true;
                        }
                    }
                    CHECK(saved && sim.stopRecords().size()+1==t.calls.size());
                    CHECK(state.callIndex+1==t.calls.size() && state.displayPathM==path.totalLengthM);
                }
            }
            calls+=t.calls.size();
            if(changes)++withTransfers;
            std::cout<<d.slot<<'\t'<<t.pathId<<'\t'<<t.id<<'\t'<<game::DepartureBoard::info[group].name
                <<'\t'<<d.calls.front()<<'\t'<<d.calls.back()<<'\t'<<t.formationId<<'\t'<<d.cars
                <<'\t'<<d.kind()<<'\t'<<t.calls.size()<<'\t'<<changes<<'\n';
        }
    }
    std::cerr<<paths.size()<<" paths "<<services.size()<<" services "<<calls<<" calls "<<withTransfers<<" services with interchanges\n";
    const int last=trials?ex::LastTrial:ex::Last;
    CHECK(paths.size()==107+(trials?std::size(ex::Pilots):0));
    CHECK(services.size()==size_t(last+1) && *slots.begin()==0 && *slots.rbegin()==last);
}
