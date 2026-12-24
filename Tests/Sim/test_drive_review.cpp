// Control response, save compatibility and per-stop marks.
#include "RunSession.h"
#include "StationTravel.h"
#include "TestDriver.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace ot::game;
using namespace ot::data;
using namespace ot::sim;

int main() {
    int failed=0;
    auto check=[&](bool ok,const char* name) {
        std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';
        failed+=!ok;
    };
    auto pack=std::make_shared<ScenarioBundle>();
    std::vector<Diagnostic> d;
    std::ifstream f(OT_REPO_ROOT "/Data/Slice/kurihama_zushi_slice.json",std::ios::binary);
    std::ostringstream raw;raw<<f.rdbuf();
    if(!loadScenarioBundleFromJson(raw.str(),*pack,d))return 2;
    const std::string hash=sha256Hex(raw.str()),id="g1_local_113_mix";
    Command go,stop,off;
    go.throttle=1.;stop.brake=1.;

    // Ramps: monotonic, exact at the end, and slower than the old model.
    auto fresh=RunSession::start(pack,hash,id,"new");
    auto legacy=RunSession::start(pack,hash,id,"old",false);
    if(!fresh || !legacy)return 3;
    const auto& s=fresh->state().currentSnapshot();
    double previous=0.;
    bool rising=true;
    int full=0;
    for(int i=1;i<=240;++i){
        fresh->advance(kFixedDt,go);legacy->advance(kFixedDt,go);
        rising&=s.appliedPower>=previous && s.appliedPower-previous<.02;
        previous=s.appliedPower;
        if(!full && s.appliedPower==1.)full=i;
    }
    const double rise=fresh->state().response().powerRiseS;
    check(rising && std::abs(full/60.-rise)<.05,"traction rises over the stated time");
    check(legacy->state().currentSnapshot().appliedPower==1. && s.speedMps<legacy->state().currentSnapshot().speedMps,
          "earlier model stays instantaneous");
    Command both=go;both.brake=.5;
    for(int i=0;i<120;++i)fresh->advance(kFixedDt,both);
    check(s.appliedPower==0. && s.appliedBrake==.5,"brake demand cuts traction and settles exactly");
    for(int i=0;i<120;++i)fresh->advance(kFixedDt,off);
    check(s.appliedBrake==0.,"brake releases completely");

    // Formats: a legacy tape keeps its physics when saved again.
    const auto tape=legacy->save(),current=fresh->save();
    auto old=RunSession::open(pack,hash,id,tape,false);
    auto now=RunSession::open(pack,hash,id,current,false);
    check(old && !old->state().controlResponse() && old->save()==tape && tape.find(" physics2 ")!=std::string::npos,
          "physics2 round trip");
    check(now && now->state().controlResponse() && now->save()==current && current.find(" physics4 ")!=std::string::npos &&
          now->state().currentSnapshot().appliedBrake==s.appliedBrake,"physics4 round trip");
    // Continue mid-ramp from a save: identical to never having saved.
    for(int i=0;i<20;++i)fresh->advance(kFixedDt,stop);
    auto resumed=RunSession::open(pack,hash,id,fresh->save(),false);
    if(!resumed)return 4;
    for(int i=0;i<200;++i){fresh->advance(kFixedDt,off);resumed->advance(kFixedDt,off);}
    check(s.pathM==resumed->state().currentSnapshot().pathM && s.speedMps==resumed->state().currentSnapshot().speedMps,
          "resume in the middle of a brake application");
    StationTravel travel;
    check(travel.start(*old,1),"travel from a legacy run");
    while(travel.step(10000)==StationTravel::Step::Busy) {}
    auto arrived=travel.take();
    check(arrived && !arrived->state().controlResponse(),"travel keeps the physics of its run");

    // Marks: manual legs are scored, assisted legs are listed but excluded.
    auto run=RunSession::start(pack,hash,id,"marks");
    auto drive=[&](size_t call,int limit=60000){
        while(limit-->0 && run->state().currentSnapshot().callIndex<call &&
              run->state().currentSnapshot().phase!=RunPhase::Failed)
            run->advance(kFixedDt,computeAutopilotCommand(run->state()));
    };
    drive(1);
    check(run->review().legs().size()==1 && run->review().scored()==1 && !run->review().latest()->assisted,"one manual leg");
    const auto first=*run->review().latest();
    check(first.errorM==run->state().stopRecords().back().errorM && first.stop>=0 && first.stop<=40 &&
          first.time<=20 && first.speed<=20 && first.comfort<=20,"bounded components");
    run->setAutomatic(true);
    for(int i=0;i<60000 && run->state().currentSnapshot().callIndex<2;++i)run->advance(kFixedDt,{});
    check(run->review().legs().size()==2 && run->review().latest()->assisted && run->review().scored()==1 &&
          run->review().average()==first.total(),"assisted leg is not scored");
    auto again=RunSession::open(pack,hash,id,run->save(),false);
    auto replay=RunSession::open(pack,hash,id,run->save(),true);
    while(replay && !replay->finished())if(!replay->advance(4*kFixedDt,{}))break;
    auto equal=[&](const RunSession* other){
        if(!other || other->review().legs().size()!=2)return false;
        for(size_t i=0;i<2;++i){
            const auto& a=run->review().legs()[i];const auto& b=other->review().legs()[i];
            if(a.total()!=b.total() || a.assisted!=b.assisted || a.errorM!=b.errorM || a.roughS!=b.roughS)return false;
        }
        return true;
    };
    check(equal(again.get()) && equal(replay.get()),"marks survive save and replay");

    // Overrun, retry and its penalty.
    auto hasty=RunSession::start(pack,hash,id,"overrun");
    for(int i=0;i<60000 && hasty->state().currentSnapshot().phase!=RunPhase::Failed;++i)hasty->advance(kFixedDt,go);
    check(hasty->review().legs().empty(),"no marks for an overrun");
    hasty->retry();
    run=std::move(hasty);
    drive(1);
    check(run->review().latest() && run->review().latest()->retries==1 &&
          run->review().latest()->overKmh<5.,"retry is remembered, its speeding is not");
    DriveReview::Leg best,worst;
    best.errorM=.1;best.lateS=3;DriveReview::mark(best);
    worst.errorM=1.99;worst.lateS=400;worst.overKmh=30;worst.roughS=9;worst.retries=2;DriveReview::mark(worst);
    check(best.total()==100 && worst.total()==0,"range of the scale");
    std::cout<<(failed?"FAILED":"ok")<<'\n';
    return failed?1:0;
}
