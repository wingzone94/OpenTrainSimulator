#include "RunSession.h"
#include "AutoDrive.h"
#include "RouteGuide.h"
#include "StationNames.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace ot::data;
using namespace ot::sim;
using namespace ot::game;

int main() {
    int passed=0,failed=0;
    auto check=[&](bool ok,const char* title) {
        std::cout<<(ok?"PASS ":"FAIL ")<<title<<"\n";
        ok?++passed:++failed;
    };
    for (const char* path:{"Slice/kurihama_zushi_slice","Routes/yokosuka_sobu_network","Routes/yokosuka_local"}) {
        std::ifstream in(std::string(OT_REPO_ROOT)+"/Data/"+path+".json",std::ios::binary);
        std::ostringstream bytes;bytes<<in.rdbuf();
        auto pack=std::make_shared<ScenarioBundle>();
        std::vector<Diagnostic> errors;
        if (!loadScenarioBundleFromJson(bytes.str(),*pack,errors))return 2;
        const auto digest=sha256Hex(bytes.str());
        for (const auto& service:pack->services) {
            auto start=[&](){return RunSession::start(pack,digest,service.id,"automatic");};
            auto run=start();
            if (!run)return 2;
            const auto& sim=run->state();
            const auto& s=sim.currentSnapshot();
            const bool local=std::string_view(path)=="Routes/yokosuka_local";
            const bool ofuna=service.id=="svc_ofuna_e235";
            if (local) {
                RouteGuide g;
                g.build(sim.resolvedPath(),service,sim.nodeNames());
                int stops=0, adjacent=0;
                bool order=stationIndex(sim.nodeNames().at(service.calls.front().nodeId))==0;
                for (const auto& pt:g.points) {
                    if (pt.kind==GuideKind::Parallel) { ++adjacent;continue; }
                    const int slot=stationIndex(pt.name);
                    if (slot>=0 && slot<=18) {
                        order=order && pt.kind==GuideKind::Stop && slot==++stops;
                    }
                    if (slot==18)break;
                }
                check(order && stops==(ofuna?8:18) && adjacent==(ofuna?0:6),
                      "stations called in order, neighbouring tracks remain parallel");
                check(service.calls.at(8).nodeId=="ofuna" && service.calls.at(8).arrS==2340 &&
                      (!ofuna || (service.calls.size()==9 && service.calls.back().depS==2340 &&
                       sim.resolvedPath().cumulativeM.back()==19500 && sim.resolvedFormation().cars.size()==11)),
                      "Ofuna arrival, train and path");
            }
            check(!run->automatic() && run->setAutomatic(true),"manual default, auto enabled");
            bool overspeed=false,departedEarly=false,overlap=false,badDetach=false;
            int blackout=0;
            while (s.tick<(local?600000:520000) && s.phase!=RunPhase::Completed && s.phase!=RunPhase::Failed) {
                const auto dwell=waitForDeparture(sim);
                const auto prevPhase=s.phase;
                if (run->advance(kFixedDt,{})!=1) return 3;
                if (s.limitMps && s.speedMps>*s.limitMps+.001)overspeed=true;
                if (run->controls().throttle>0. && run->controls().brake>0.)overlap=true;
                if (prevPhase==RunPhase::Stopped && dwell>.0001 && s.phase==RunPhase::Running)departedEarly=true;
                if (local && prevPhase==RunPhase::Running && s.phase!=prevPhase && ofuna)
                    std::cout<<service.calls.at(s.callIndex).nodeId<<" at "<<s.tick/60.<<" scheduled "
                             <<service.calls.at(s.callIndex).arrS<<"\n";
                if (s.detachBlackout) {
                    ++blackout;
                    if (s.speedMps>0.)badDetach=true;
                }
            }
            double worst=0;
            for (const auto& stop:sim.stopRecords())worst=std::max(worst,std::abs(stop.errorM));
            std::cout<<service.id<<" tick="<<s.tick<<" m="<<s.pathM<<" v="<<s.speedMps<<" worst="<<worst<<" stops="<<s.callIndex
                     <<" cut="<<sim.autoCutTriggerCount()<<" join="<<sim.rhythmJoinSuccessCount()<<" blackout="<<blackout<<"\n";
            check(s.phase==RunPhase::Completed && !run->automatic() && sim.stopRecords().size()+1==service.calls.size(),
                  "calls complete and assistance released at terminus");
            check(!overlap && !departedEarly && !overspeed,"exclusive controls, no early departure or speeding");
            check(worst<=.5 && sim.stopRecords().size()>0,"maximum stopping error within half a metre");
            const auto eventCount=[&](const char* prefix) {
                return std::count_if(service.events.begin(),service.events.end(),[&](const auto& e){
                    return e.id.find(prefix)!=std::string::npos;});
            };
            check(eventCount("cut")==sim.autoCutTriggerCount() && eventCount("join")==sim.rhythmJoinSuccessCount() &&
                  !badDetach && blackout==eventCount("detach")*kDetachBlackoutTicks,"automatic station events");
            const auto save=run->save();
            std::cout<<"bytes="<<save.size()<<"\n";
            check(!save.empty() && save.size()<8*1024*1024,"compact automatic tape");
            auto replay=RunSession::open(pack,digest,service.id,save,true);
            if (!replay)return 4;
            const bool locked=!replay->setAutomatic(true);
            while(!replay->finished() && replay->advance(kFixedDt*3,{})>0){}
            const auto& end=replay->state().currentSnapshot();
            check(locked && replay->finished() && end.tick==s.tick && end.pathM==s.pathM &&
                  end.generation==s.generation && end.phase==s.phase,"same tape at 20 FPS, no takeover during replay");
            if (pack->services.size()==1) {
                auto a=start(),b=start();
                a->setAutomatic(true);b->setAutomatic(true);
                for(int n=0;n<2000;++n) {
                    a->advance(kFixedDt*4,{});
                    for (int j=0;j<4;++j)b->advance(kFixedDt,{});
                }
                check(a->save()==b->save(),"automatic input independent of rendering frequency");
                Command toggle;toggle.pauseToggle=true;
                a->advance(0,toggle);
                const auto tick=a->state().currentSnapshot().tick;
                a->advance(.1,{});
                check(a->state().currentSnapshot().tick==tick && a->automatic(),"pause freezes automatic driving");
                a->advance(0,toggle);
                Command brake; brake.brake=.615;
                a->advance(kFixedDt,brake);
                check(!a->automatic() && a->controls().brake==brake.brake,"manual brake wins immediately");
                Command go;go.throttle=.26;
                a->setAutomatic(true);a->advance(kFixedDt*.1,go);
                check(!a->automatic(),"traction takeover even before next physics tick");
                auto c=start();
                c->signal(SignalMode::Atc,0.);c->setAutomatic(true);
                for(int k=0;k<180;++k)c->advance(kFixedDt,{});
                check(c->state().currentSnapshot().pathM==0.,"ATC zero holds a stopped train");
                c->signal(SignalMode::Atc,7.);
                for(int k=0;k<1200;++k)c->advance(kFixedDt,{});
                check(c->state().currentSnapshot().speedMps<=7. && c->state().currentSnapshot().speedMps>6.,
                      "ATC lower than posted limit has priority");
                auto d=RunSession::open(pack,digest,service.id,c->save(),false);
                check(d && !d->automatic() && d->state().currentSnapshot().pathM==c->state().currentSnapshot().pathM,
                      "loaded game retains position and returns controls to driver");
            }
        }
    }
    std::cout<<passed<<" passed, "<<failed<<" failed\n";
    return failed!=0;
}
