#include "StationTravel.h"
#include "TokyoService.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <sstream>
using namespace ot;
using namespace ot::game;
using namespace ot::sim;
static void require(bool ok,const std::string& where) {
    if (!ok) {std::cerr<<"FAIL "<<where<<std::endl;std::exit(1);}
}
static std::unique_ptr<RunSession> jump(const RunSession& run,int call) {
    StationTravel t;
    const auto& id=run.state().service().id;
    require(t.start(run,call),id+" start "+std::to_string(call));
    for(int i=0;i<5100;++i) {
        auto result=t.step(985);
        if(result==StationTravel::Step::Busy)continue;
        require(result==StationTravel::Step::Arrived,id+" step "+std::to_string(call));
        auto arrived=t.take();
        require(arrived && arrived->state().currentSnapshot().callIndex==size_t(call),id+" destination");
        return arrived;
    }
    require(false,"deadline");return {};
}
int main(){
    int services=0,stops=0,joins=0,cuts=0,splits=0;
    for(const std::string file:{"Slice/kurihama_zushi_slice","Routes/yokosuka_local","Routes/yokosuka_sobu_network"}) {
        std::ifstream f(std::string(OT_REPO_ROOT)+"/Data/"+file+".json");
        std::stringstream body;body<<f.rdbuf();
        auto pack=std::make_shared<data::ScenarioBundle>();
        std::vector<data::Diagnostic> errors;
        require(data::loadScenarioBundleFromJson(body.str(),*pack,errors),"data");
        if(file=="Routes/yokosuka_local")require(appendTokyo(*pack),"Tokyo");
        auto digest=data::sha256Hex(body.str());
        for(const auto& service:pack->services){
            const std::string id=service.id;
            auto live=RunSession::start(pack,digest,id,"travel");
            auto ref=RunSession::start(pack,digest,id,"travel");
            require(live && ref && ref->setAutomatic(true),"sessions");
            StationTravel t;
            require(!t.start(*live,-1) && !t.start(*live,int(service.calls.size())),"bounds");
            Command pause;pause.pauseToggle=true;
            if(id=="svc_zushi_tokyo_e235") {
                auto slow=RunSession::start(pack,digest,id,"slow");
                slow->advance(1./9.,{});slow->advance(1./9.,{});
                slow->advance(0,pause);
                const auto paused=slow->save();
                require(slow->state().exportSaveState().accumulatorS>kFixedDt,"slow frame backlog");
                auto nishi=jump(*slow,10);
                require(paused==slow->save() && nishi->state().currentSnapshot().callIndex==10,"low fps branch");
                auto kosugi=jump(*nishi,9);
                auto loaded=RunSession::open(pack,digest,id,kosugi->save(),false);
                require(loaded && loaded->state().currentSnapshot().pathM==kosugi->state().currentSnapshot().pathM,"backlog reload");
            }
            live->advance(0,pause);
            auto before=live->save();
            require(t.start(*live,1) && t.step(20)==StationTravel::Step::Busy && !t.take(),"partial");
            t.cancel();require(!t.busy() && before==live->save(),"cancel leaves paused run byte identical");
            const auto last=int(service.calls.size()-1);
            for(int i=1;i<=last;++i) {
                const auto& rs=ref->state().currentSnapshot();
                while (rs.callIndex<size_t(i)) {
                    require(rs.phase!=RunPhase::Failed && rs.tick<4000000 && ref->advance(kFixedDt,{})==1,id+" ref");
                }
                live=jump(*live,i);
                const auto& s=live->state().currentSnapshot();
                require(!live->automatic() && s.tick==rs.tick && s.pathM==rs.pathM && s.speedMps==0 &&
                    s.phase==rs.phase && s.carCount==rs.carCount && s.detachBlackout==rs.detachBlackout &&
                    bool(s.activeDoorCut)==bool(rs.activeDoorCut) && bool(s.joinPrompt)==bool(rs.joinPrompt),id+" state "+std::to_string(i));
                joins+=bool(s.joinPrompt);cuts+=bool(s.activeDoorCut);splits+=s.detachBlackout;
                ++stops;
                if(i!=last)live->advance(0,pause);
            }
            auto saved=live->save();
            auto resumed=RunSession::open(pack,digest,id,saved,false);
            require(resumed && resumed->state().currentSnapshot().phase==live->state().currentSnapshot().phase &&
                resumed->state().currentSnapshot().tick==live->state().currentSnapshot().tick,id+" reload");
            auto rewind=jump(*resumed,last/2);
            require(rewind->state().currentSnapshot().tick==live->state().stopRecords()[size_t(last/2-1)].tick,"rewind exact");
            auto replay=RunSession::open(pack,digest,id,rewind->save(),true);
            require(bool(replay),"replay seek tape");
            while(!replay->finished())require(replay->advance(kFixedDt,{})==1,"replay tick");
            require(replay->state().currentSnapshot().tick==rewind->state().currentSnapshot().tick,"replay time");
            auto first=jump(*replay,0);
            require(first->state().currentSnapshot().tick==0 && !first->replaying(),"reset origin");
            auto direct=jump(*first,last);
            require(direct->state().currentSnapshot().tick==live->state().currentSnapshot().tick,"multi-stop");
            ++services;std::cout<<"PASS "<<id<<" calls="<<service.calls.size()<<std::endl;
        }
    }
    require(cuts && joins && splits && services>=17,"event coverage");
    std::cout<<"PASS services="<<services<<" stops="<<stops<<" cut="<<cuts<<" join="<<joins<<" detach="<<splits<<"\n";
}
