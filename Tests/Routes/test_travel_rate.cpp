#include "TravelRate.h"
#include "EbinaLocal.h"
#include "PassTiming.h"
#include "DepartureBoard.h"
#include "RunSession.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <set>
#include <string_view>

using namespace ot;
#define REQUIRE(x) do { if(!(x)){std::cerr<<"failure line "<<__LINE__<<" "<<#x<<std::endl;return 1;} }while(false)
int main(){
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack) && game::appendChiba(*pack) && game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack) && game::hapi::append(*pack) && game::tokyu::append(*pack));
    REQUIRE(data::validateScenarioBundle(*pack).ok);
    const auto& service=pack->services.at(game::hapi::Rapid-1);
    const auto digest=data::sha256Hex("clock");
    auto create=[&](){return game::RunSession::start(pack,digest,service.id,"ticks");};
    {
        game::DepartureClock clock;
        auto run=create();REQUIRE(run);
        game::TravelRate pace;
        const auto& state=run->state().currentSnapshot();
        REQUIRE(!clock.pending() && clock.sample(.72)==.72);
        clock.begin();
        const double waits[]={.540352164,1.4419};
        for(double delay:waits){
            REQUIRE(pace.advance(*run,clock.sample(delay),{},false)==0);
            REQUIRE(state.tick==0 && !state.timingFaultRecorded && state.phase!=sim::RunPhase::Paused);
        }
        REQUIRE(!clock.pending() && pace.advance(*run,clock.sample(sim::kFixedDt),{},false)==1);
        REQUIRE(state.tick==1);
        // The same delay after starting the trip must still stop the run.
        REQUIRE(pace.advance(*run,clock.sample(.540352164),{},false)==0);
        REQUIRE(state.tick==1 && state.timingFaultRecorded && state.phase==sim::RunPhase::Paused);
    }
    for(int fps:{9,15,30,60,120}){
        for(int multiplier:{1,2,4,8,12}){
            auto live=create(),normal=create();
            REQUIRE(live && normal && live->setAutomatic(true) && normal->setAutomatic(true));
            game::TravelRate rate;
            while(rate.factor!=multiplier)rate.change(live->state(),1);
            REQUIRE(rate.factor==multiplier);
            for(int frame=0;frame<fps*6;++frame)rate.advance(*live,1./fps,{},false);
            for(int tick=0;tick<360*multiplier;++tick)REQUIRE(normal->advance(sim::kFixedDt,{})==1);
            const auto& a=live->state().currentSnapshot();
            const auto& b=normal->state().currentSnapshot();
            REQUIRE(a.tick==b.tick && a.tick==360u*multiplier);
            REQUIRE(a.pathM==b.pathM && a.speedMps==b.speedMps && a.phase==b.phase);
            auto tape=live->save();
            auto loaded=game::RunSession::open(pack,digest,service.id,tape,false);
            REQUIRE(loaded && loaded->state().currentSnapshot().pathM==a.pathM);
            auto replay=game::RunSession::open(pack,digest,service.id,tape,true);
            REQUIRE(replay);
            game::TravelRate playRate;
            playRate.change(replay->state(),-1);
            for(int f=0;!replay->finished() && f<600;++f)playRate.advance(*replay,1./30.,{},false);
            const auto& c=replay->state().currentSnapshot();
            REQUIRE(replay->finished() && c.tick==a.tick && c.pathM==a.pathM && c.speedMps==a.speedMps);
        }
    }
    std::cout<<"25 clock pairs passed. Original, save and replay path and speed match."<<std::endl;
    auto live=create();game::TravelRate rate;
    REQUIRE(live && live->setAutomatic(true));
    rate.change(live->state(),1);
    REQUIRE(rate.factor==2);
    rate.change(live->state(),1);
    REQUIRE(rate.factor==4);
    for(int f=0;f<90;++f)rate.advance(*live,1./30.,{},false);
    const auto& s=live->state().currentSnapshot();
    REQUIRE(s.tick==720 && !s.timingFaultRecorded);
    sim::Command pause;pause.pauseToggle=true;
    live->advance(0.,pause);
    REQUIRE(s.phase==sim::RunPhase::Paused);
    rate.advance(*live,.33,{},false);
    REQUIRE(s.tick==720);
    rate.change(live->state(),-1);
    REQUIRE(rate.factor==2);
    live->advance(0.,pause);
    rate.change(live->state(),1);
    REQUIRE(rate.factor==4);
    // The speed holds through the first stop and beyond it.
    for(int f=0;f<30000 && s.callIndex<1;++f){rate.advance(*live,1./30.,{},false);REQUIRE(rate.factor==4);}
    const auto& route=live->state().resolvedPath();
    std::cout<<"still x"<<rate.factor<<" at the stop, "<<s.pathM<<" m"<<std::endl;
    REQUIRE(s.callIndex==1 && s.phase==sim::RunPhase::Stopped && rate.factor==4);
    const auto before=s.tick;
    // A slow visual frame at an ordinary intermediate stop must still pause
    // simulation, but must not discard the selected playback multiplier.
    REQUIRE(rate.advance(*live,.51,{},false)==0);
    REQUIRE(s.phase==sim::RunPhase::Paused && s.timingFaultRecorded && s.tick==before);
    REQUIRE(rate.factor==4);
    // Mirrors the UI's unscaled pause/resume path; no automatic recovery.
    REQUIRE(rate.advance(*live,1./30.,{},false)==0 && s.tick==before && rate.factor==4);
    live->advance(0.,pause);
    REQUIRE(s.phase==sim::RunPhase::Stopped && rate.factor==4);
    REQUIRE(rate.advance(*live,1./30.,{},false)>0 && s.tick>before);
    for(int f=0;f<10000 && s.phase==sim::RunPhase::Stopped;++f){
        rate.advance(*live,1./30.,{},false);
        REQUIRE(rate.factor==4);
    }
    REQUIRE(s.phase==sim::RunPhase::Running && rate.factor==4);
    rate.change(live->state(),1);
    REQUIRE(rate.factor==8);
    auto over=create();
    sim::Command power;power.throttle=1.;
    const auto& pos=over->state().currentSnapshot();
    for(int f=0;f<50000 && pos.phase!=sim::RunPhase::Failed;++f)over->advance(1./15.,power);
    const auto when=pos.tick;
    REQUIRE(over->correctOvershoot() && !over->correctOvershoot());
    REQUIRE(pos.tick==when && pos.callIndex==1 && pos.speedMps==0. && pos.pathM==route.cumulativeM[service.calls.at(1).vertex]);
    auto corrected=game::RunSession::open(pack,digest,service.id,over->save(),false);
    REQUIRE(corrected && corrected->state().currentSnapshot().pathM==pos.pathM);
    auto delayed=create();
    rate.change(delayed->state(),-1);
    rate.advance(*delayed,.51,{},false);
    REQUIRE(rate.factor==1 && delayed->state().currentSnapshot().phase==sim::RunPhase::Paused);
    REQUIRE(delayed->state().currentSnapshot().timingFaultRecorded);
    namespace eb=game::ebina;
    int totals[3]={};
    for(const auto& svc:pack->services){
        const int model=eb::stock(svc.id);
        if(svc.id.find("svc_so_yokohama_")==0){
            REQUIRE(model>=0 && model<3);
            ++totals[model];
        }else REQUIRE(model<0);
    }
    REQUIRE(totals[0]+totals[1]+totals[2]==17 && totals[0] && totals[1] && totals[2]);
    REQUIRE(eb::front(0)>130 && eb::front(60*18)<0);
    REQUIRE(eb::visible(eb::front(0),0.) && !eb::visible(eb::front(60*100),0.));
    std::cout<<"Ebina stock choices "<<totals[0]<<" / "<<totals[1]<<" / "<<totals[2]<<std::endl;
}
