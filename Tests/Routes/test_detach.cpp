#include "../Sim/TestDriver.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "RunSession.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace ot::sim;
using namespace ot::data;
using ot::game::RunSession;

int main() {
    int passed=0,failed=0;
    auto check=[&](bool ok, const char* label) {
        if (ok) ++passed; else ++failed;
        std::cout<<(ok?"PASS ":"FAIL ")<<label<<"\n";
    };
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_sobu_network.json",std::ios::binary);
    std::ostringstream raw;
    raw<<file.rdbuf();
    auto pack=std::make_shared<ScenarioBundle>();
    std::vector<Diagnostic> d;
    if (!loadScenarioBundleFromJson(raw.str(),*pack,d)) return 2;
    const std::string id="svc_tateyama_113_classic", digest=sha256Hex(raw.str());
    auto run=RunSession::start(pack,digest,id,"tateyama");
    if (!run) return 2;
    const auto& live=run->state();
    const auto& s=live.currentSnapshot();
    check(s.carCount==15 && s.totalMassKg==546000 && s.totalLengthM==300 &&
          live.resolvedFormation().cars.front().series==TrainSeries::Series113 &&
          live.resolvedFormation().cars.back().series==TrainSeries::SeriesE217,"initial 11 + 4");
    for (int i=0;i<400000 && !s.detachBlackout;++i)
        run->advance(kFixedDt,computeAutopilotCommand(live));
    if (!s.detachBlackout || live.stopRecords().empty()) return 3;
    check(live.stopRecords().size()==3 && live.stopRecords().back().nodeId=="kisarazu" &&
          s.displayPathM==76500 && s.phase==RunPhase::Stopped && !s.joinPrompt,"Kisarazu stop");
    const auto arrival=s.tick;
    const double position=s.pathM;
    Command go,toggle;
    go.throttle=1;
    go.joinInput=true;
    toggle.pauseToggle=true;
    bool blocked=true;
    for (int elapsed=0;elapsed<60;++elapsed) {
        blocked &= s.detachBlackout && s.phase==RunPhase::Stopped && s.speedMps==0 &&
            s.pathM==position && s.tick==arrival+elapsed && !s.joinPrompt;
        if (elapsed==29 || elapsed==30) {
            const bool split=elapsed==30;
            check(s.generation==unsigned(split) && s.carCount==(split?4:15) &&
                s.totalMassKg==(split?128000:546000) && s.totalLengthM==(split?80:300),
                split?"changed under blackout":"unchanged before midpoint");
            run->advance(0,toggle);
            run->advance(0.2,go);
            auto other=RunSession::open(pack,digest,id,run->save(),false);
            if (!other) return 4;
            other->advance(0,toggle);
            const auto& restored=other->state().currentSnapshot();
            check(restored.tick==arrival+elapsed && restored.carCount==s.carCount &&
                restored.generation==s.generation && restored.detachBlackout && restored.phase==RunPhase::Stopped,
                split?"resume after detach":"resume before detach");
            run->advance(0,toggle);
            Simulation resumed;
            auto state=live.exportSaveState();
            if(!resumed.initialize(*pack,id,"restore",d) || !resumed.restoreSaveState(state,d)) return 5;
            state.consumedEventKeys.clear();
            if(!split) state.consumedEventKeys.insert("tateyama:kisarazu_detach");
            check(!resumed.restoreSaveState(state,d) && resumed.currentSnapshot().generation==s.generation,
                  split?"missing consumption rejected":"early consumption rejected");
        }
        run->advance(kFixedDt,go);
    }
    check(blocked && !s.detachBlackout && s.tick==arrival+60 && s.phase==RunPhase::Stopped,
          "exactly 60 blackout ticks without departure");
    run->advance(kFixedDt,go);
    check(s.phase==RunPhase::Running && s.generation==1 && s.carCount==4 &&
        std::all_of(live.resolvedFormation().cars.begin(),live.resolvedFormation().cars.end(),
        [](const PhysicalCar& c){return c.series==TrainSeries::SeriesE217 && !c.reversed;}),
        "depart as four E217 cars");
    for(int i=0;i<160000 && s.phase!=RunPhase::Completed;++i)
        run->advance(kFixedDt,computeAutopilotCommand(live));
    check(s.phase==RunPhase::Completed && s.generation==1 && s.carCount==4 &&
        live.stopRecords().size()==5 && live.rhythmJoinSuccessCount()==0 &&
        live.exportSaveState().consumedEventKeys==std::set<std::string>{"tateyama:kisarazu_detach"},
        "Tateyama and exactly one detach");
    auto play=RunSession::open(pack,digest,id,run->save(),true);
    if(!play) return 6;
    int black=0;
    bool identical=true;
    for (uint64_t i=1;i<=s.tick;++i) {
        if(play->advance(kFixedDt,{})!=1) { identical=false; break; }
        const auto& replay=play->state().currentSnapshot();
        if(replay.detachBlackout) ++black;
        identical &= replay.tick==i && replay.generation==unsigned(i>=arrival+30) &&
            replay.carCount==(i>=arrival+30?4:15) && replay.detachBlackout==(i>=arrival && i<arrival+60);
    }
    check(identical && black==60 && play->finished() && play->state().currentSnapshot().phase==RunPhase::Completed,
        "persistent replay matches exact blackout and exchange ticks");
    auto wrong=*pack;
    for(auto& service:wrong.services) if(service.id==id) service.events.at(0).detachUnitId="u_e235_11";
    check(!validateScenarioBundle(wrong).ok,"reject missing unit");
    std::cout<<"M8 Kisarazu: "<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
