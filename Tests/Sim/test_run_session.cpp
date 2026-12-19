#include "RunSession.h"
#include "MasterController.h"
#include "TestDriver.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>

using namespace ot::game;
using namespace ot::data;
using namespace ot::sim;

static bool same(const Simulation& a,const Simulation& b) {
    const auto& x=a.currentSnapshot();
    const auto& y=b.currentSnapshot();
    return x.tick==y.tick && x.pathM==y.pathM && x.speedMps==y.speedMps &&
        x.phase==y.phase && x.callIndex==y.callIndex && x.totalMassKg==y.totalMassKg &&
        x.formationId==y.formationId && x.generation==y.generation && x.mode==y.mode &&
        x.commandMps==y.commandMps && x.failReason==y.failReason &&
        x.timingFaultRecorded==y.timingFaultRecorded && bool(x.activeDoorCut)==bool(y.activeDoorCut) &&
        bool(x.joinPrompt)==bool(y.joinPrompt) && (!x.joinPrompt ||
        (x.joinPrompt->startTick==y.joinPrompt->startTick && x.joinPrompt->attempts==y.joinPrompt->attempts)) &&
        a.autoCutTriggerCount()==b.autoCutTriggerCount() && a.rhythmJoinSuccessCount()==b.rhythmJoinSuccessCount();
}

int main() {
    int passed=0,failed=0;
    auto check=[&](bool ok,const char* name) {
        std::cout << (ok?"PASS ":"FAIL ") << name << '\n';
        if(ok) ++passed; else ++failed;
    };
    auto pack=std::make_shared<ScenarioBundle>();
    std::vector<Diagnostic> d;
    std::ifstream f(OT_REPO_ROOT "/Data/Slice/kurihama_zushi_slice.json",std::ios::binary);
    std::ostringstream raw; raw<<f.rdbuf();
    if(!loadScenarioBundleFromJson(raw.str(),*pack,d)) return 2;
    const std::string hash=sha256Hex(raw.str()), id="g1_local_113_mix";
    auto init=[&](){return RunSession::start(pack,hash,id,"slice");};
    auto open=[&](const std::string& text,bool play=false){return RunSession::open(pack,hash,id,text,play);};
    auto live=init();
    if (!live) return 2;
    auto roundtrip=[&](const char* name){
        auto resumed=open(live->save());
        check(resumed && same(resumed->state(),live->state()) && resumed->save()==live->save(),name);
    };
    Command pause,go;
    pause.pauseToggle=true;
    go.throttle=1;
    live->advance(.51,go);
    roundtrip("timing fault");
    live->advance(0,pause);
    for (int i=0;i<20000 && live->state().currentSnapshot().phase!=RunPhase::Failed;++i)
        live->advance(kFixedDt,go);
    check(live->state().currentSnapshot().phase==RunPhase::Failed,"failed before retry");
    roundtrip("failed save");
    live->retry();
    live->signal(SignalMode::Atc,0.);
    live->advance(0,pause);
    roundtrip("pause + explicit ATC zero");
    live->advance(0,pause);
    bool door=false, join=false, before=false;
    for(int i=0;i<60000;++i) {
        const auto& s=live->state().currentSnapshot();
        if(s.phase==RunPhase::Completed) break;
        if(s.activeDoorCut && !door) { door=true; roundtrip("Taura"); }
        if(s.callIndex==4 && !before) { before=true; roundtrip("before join"); }
        if(s.joinPrompt && !join) {
            join=true;
            live->advance(0,pause);
            roundtrip("paused in join");
            live->advance(0,pause);
            roundtrip("join");
            MasterController handle;
            auto tryJoin=[&](bool up,bool down) {
                const auto out=handle.input(up,down,true,0.,0.);
                Command c;
                c.joinInput=out.join; c.retryJoin=out.retry;
                live->advance(kFixedDt,c);
            };
            tryJoin(true,false);
            check(s.joinPrompt && s.joinPrompt->lastAttemptFailed && s.carCount==11,"early up rejected");
            tryJoin(false,true);
            check(s.joinPrompt && !s.joinPrompt->lastAttemptFailed && s.tick==s.joinPrompt->startTick,"down resets window");
            roundtrip("retry restores gauge");
        }
        auto cmd=computeAutopilotCommand(live->state());
        if(cmd.joinInput) {
            auto& j=*s.joinPrompt;
            auto gauge=CouplingGauge::at(s.tick-j.startTick,j.targetTick,j.halfWindowTicks);
            check(gauge.ready && gauge.metres==0,"coupler contact matches command tick");
            cmd.joinInput=MasterController{}.input(true,false,true,0.,0.).join;
            live->advance(.002,cmd);
            roundtrip("pending edge at zero steps");
            live->advance(kFixedDt-.002,{});
        } else live->advance(kFixedDt,cmd);
    }
    check(door && join && before && live->state().currentSnapshot().phase==RunPhase::Completed &&
        live->state().currentSnapshot().carCount==15,"completed mixed 15");
    roundtrip("completed");
    const auto bytes=live->save();
    check(!open(bytes.substr(0,bytes.size()-1)) && !open("old") &&
        !RunSession::open(pack,hash+"x",id,bytes,false),"corruption and pack mismatch");
    auto at60=open(bytes,true), at30=open(bytes,true), uneven=open(bytes,true);
    if(!at60 || !at30 || !uneven) return 3;
    bool equal=true;
    const double intervals[]={.002,.011,.023,.031,.048,.016,.1};
    Command intruder;
    intruder.joinInput=true;
    intruder.brake=1;
    for(int i=0;i<80000 && !uneven->finished();++i) {
        const int steps=uneven->advance(intervals[i%7],intruder);
        if(steps>4) equal=false;
        for(int j=0;j<steps;++j) at60->advance(kFixedDt,{});
        if(!same(at60->state(),uneven->state())) equal=false;
        at30->advance(2*kFixedDt,go);
    }
    check(equal && at30->finished() && uneven->finished() && same(live->state(),at30->state()) &&
        same(live->state(),uneven->state()),"30/60/uneven playback + live input isolation");
    Simulation sim;
    if(!sim.initialize(*pack,id,"target",d)) return 4;
    go.targetTick=3;
    sim.advanceFrame(0,go);
    sim.advanceFrame(kFixedDt*2,{});
    const auto saved=sim.exportSaveState();
    const bool idle=sim.currentSnapshot().pathM==0;
    sim.advanceFrame(kFixedDt,{});
    check(idle && sim.currentSnapshot().pathM>0 && saved.scheduled.size()==1,"targetTick");
    auto invalid=saved;
    invalid.formationGeneration=3;
    check(!sim.restoreSaveState(invalid,d) && sim.currentSnapshot().tick==3,"reject generation mismatch");
    ScenarioBundle bad=*pack;
    auto extra=bad.services[0].events.back();
    extra.id="second_join";
    extra.callIndex=2;
    bad.services[0].events.push_back(extra);
    check(!validateScenarioBundle(bad).ok,"chronological extra join rejected");
    ScenarioBundle end=*pack;
    auto& svc=end.services.front();
    svc.calls={svc.calls.front(),svc.calls.back()};
    svc.events.clear();
    if(!sim.initialize(end,id,"end",d)) return 5;
    go.targetTick=0;
    for(int i=0;i<60000 && sim.currentSnapshot().phase!=RunPhase::Failed;++i) sim.stepFixedTick(go);
    check(sim.currentSnapshot().phase==RunPhase::Failed && sim.exportSaveState().beyondEndM>2 &&
        sim.currentSnapshot().pathM==12000,"unclamped terminal overrun");
    std::cout<<"M5 Session: "<<passed<<" passed, "<<failed<<" failed\n";
    return failed ? 1 : 0;
}
