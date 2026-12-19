#include "StationTravel.h"
#include "AreaNetwork.h"
#include <set>
#include "ChibaService.h"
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
int main(int argc,char** argv){
    // Permit separate, guarded runs of the older saves and the three new diagrams.
    const bool through=argc==2 && std::string(argv[1])=="chiba";
    const bool old=argc==2 && std::string(argv[1])=="legacy";
    require(argc==1 || through || old,"expected chiba or legacy");
    namespace ar=ot::game::area;
    int services=0,stops=0,joins=0,cuts=0,splits=0;
    for(int i=0;i<37;++i)require(ot::game::stationIndex(ar::through[i].name)==i,"station sequence");
    for(int i=0;i<ar::sizeOf(ar::local);++i) {
        const int rapid=ar::rapidAtLocal[i];
        if(rapid)require(std::string(ar::local[i].name)==ar::through[rapid-1].name,"local/rapid interchange");
    }
    require(ar::tozaiJunction==9 && std::string(ar::local[ar::tozaiJunction].name)=="西船橋","Tozai junction");
    require(std::string(ar::mainEast[15].name)==ar::naritaEast[13].name,"Matsugishi");
    for(const std::string file:{"Slice/kurihama_zushi_slice","Routes/yokosuka_local","Routes/yokosuka_sobu_network"}) {
        std::ifstream f(std::string(OT_REPO_ROOT)+"/Data/"+file+".json");
        std::stringstream body;body<<f.rdbuf();
        auto pack=std::make_shared<data::ScenarioBundle>();
        std::vector<data::Diagnostic> errors;
        require(data::loadScenarioBundleFromJson(body.str(),*pack,errors),"data");
        if(file=="Routes/yokosuka_local")require(appendTokyo(*pack) && appendChiba(*pack),"Tokyo + Chiba");
        require(data::validateScenarioBundle(*pack).ok,"valid routes");
        for(const auto& service:pack->services){
            const std::string id=service.id;
            const bool toChiba=id.find("svc_chiba_")==0;
            if((through && !toChiba) || (old && toChiba))continue;
            std::string revision=body.str();
            if(id=="svc_zushi_tokyo_e235" || toChiba)revision+=TokyoRevision;
            if(toChiba)revision+=ChibaRevision;
            const auto digest=data::sha256Hex(revision);
            const ar::Projection network(service.calls);
            require(network.supports(),id+" network");
            std::set<int> enabled;
            auto checkLine=[&](const auto& line,bool reference=false) {
                for(auto point:line) {
                    const int index=network.call(point);
                    if(reference)require(index==-1,id+" another platform cannot be selected");
                    if(index<0)continue;
                    require(service.calls[size_t(index)].nodeId==point.id,id+" stop id");
                    enabled.insert(index);
                }
            };
            checkLine(ar::through);checkLine(ar::local,true);
            checkLine(ar::naritaEast);checkLine(ar::abiko);checkLine(ar::mainEast);checkLine(ar::kashima);
            checkLine(ar::boso);checkLine(ar::uchibo);checkLine(ar::sotobo);
            require(enabled.size()==service.calls.size(),id+" every and only live stop");
            if(toChiba)require(network.throughCall(1)==0 && network.throughCall(19)==18 && network.throughCall(28)==27 &&
                network.throughCall(29)<0 && network.call(ar::local[9])<0,id+" highlight");
            auto live=RunSession::start(pack,digest,id,"travel");
            auto ref=RunSession::start(pack,digest,id,"travel");
            require(live && ref && ref->setAutomatic(true),"sessions");
            StationTravel t;
            require(!t.start(*live,-1) && !t.start(*live,int(service.calls.size())),"bounds");
            Command pause;pause.pauseToggle=true;
            if(toChiba){
                auto fromOrigin=RunSession::start(pack,digest,id,"backward");
                require(fromOrigin && fromOrigin->setAutomatic(true),"auto start");
                auto end=jump(*fromOrigin,26);
                const auto atEnd=end->save();
                require(end->automatic() && t.start(*end,5) && !t.start(*end,6) &&
                    t.step(1000)==StationTravel::Step::Busy && t.progress()>0.,"rewind partial");
                t.cancel();
                require(!t.busy() && end->save()==atEnd,"rewind cancelled");
                auto zushi=jump(*end,5);
                require(zushi->automatic() && zushi->state().currentSnapshot().carCount==11,"auto rewind");
                auto tokyo=jump(*zushi,18);
                auto again=jump(*tokyo,27);
                require(!again->automatic() && again->state().currentSnapshot().phase==RunPhase::Completed &&
                    again->state().currentSnapshot().tick>end->state().currentSnapshot().tick &&
                    again->state().currentSnapshot().carCount==(id=="svc_chiba_113"?11:15),"repeat to Chiba");
            }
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
    require(cuts && joins && (through || splits),"event coverage");
    require(services==(through?3:old?17:20) && stops==(through?81:old?218:299),"service and stop coverage");
    std::cout<<"PASS services="<<services<<" stops="<<stops<<" cut="<<cuts<<" join="<<joins<<" detach="<<splits<<"\n";
}
