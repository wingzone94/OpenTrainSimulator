// Incidents: planned between stations, obeyed by the assisted driver, kept on
// the input tape, resumed from a save and excused in the punctuality marks.
#include "DepartureBoard.h"
#include "Disruption.h"
#include "RouteRestrictions.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
using namespace ot;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;}}while(false)
int main(){
    using D=game::Disruption;
    for(auto k:{D::Kind::Dash,D::Kind::Crossing}){
        for(auto id:{"svc_b3_tz_tsudanuma_05","svc_b3_ty_katsutadai","svc_b3_z4_4","svc_b3_z5_0"})
            REQUIRE(D::along(id,k)==D::Kind::Vehicle);
        REQUIRE(D::along("svc_b3_z0_0",k)==k);
        REQUIRE(D::along("svc_b3_tz_tsudanuma_05",D::Kind::Injury)==D::Kind::Injury);
    }
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack)&&game::appendChiba(*pack)&&game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack)&&game::hapi::append(*pack)&&game::tokyu::append(*pack)&&game::expansion::append(*pack));
    for(auto& s:pack->services)REQUIRE(game::applyRestrictions(*pack,s));
    const auto hash=data::sha256Hex(raw.str());
    std::set<int> kinds;
    int planned=0;
    for(const auto& train:pack->services)for(uint64_t v=0;v<6;++v){
        auto run=game::RunSession::start(pack,hash,train.id,"incident");
        REQUIRE(run);
        std::vector<double> at;
        for(const auto& c:train.calls)at.push_back(run->state().resolvedPath().cumulativeM[size_t(c.vertex)]);
        // Fair weather, a gale, heavy rain and a thunderstorm in turn.
        const D::Sky sky(v%4==1,v%4>=2,v%4==3);
        const auto a=D::plan(train.seed^v,at,D::Rate::Often,sky),b=D::plan(train.seed^v,at,D::Rate::Often,sky);
        REQUIRE(D::plan(train.seed^v,at,D::Rate::Off).empty() && a.size()==b.size());
        for(size_t i=0;i<a.size();++i){
            REQUIRE(a[i].at==b[i].at && a[i].kind==b[i].kind);
            const auto to=std::upper_bound(at.begin(),at.end(),a[i].at);
            REQUIRE(to!=at.begin() && to!=at.end());
            const double leg=*to-*(to-1);
            REQUIRE(a[i].at-*(to-1)>=D::clearOut(leg)-1. && *to-a[i].at>=D::clearIn(leg)-1.);
            REQUIRE(D::stops(a[i].kind)==(a[i].holdS>0) && a[i].cautionM>=300.);
            using K=D::Kind;const auto k=a[i].kind;
            REQUIRE((k!=K::Gale || sky.wind) && (k!=K::Rain || sky.rain) && (k!=K::Lightning || sky.thunder));
            kinds.insert(int(k));++planned;
        }
    }
    REQUIRE(kinds.size()==size_t(D::Kind::Count) && planned>300);
    // One complete assisted journey under frequent incidents.
    int stages=0,held=0,resumed=0;
    auto run=game::RunSession::start(pack,hash,"svc_b3_su_karuizawa_189","incident");
    REQUIRE(run && run->setAutomatic(true));
    D director;
    uint64_t variation=0;
    do director.reset(run->state(),++variation,D::Rate::Often);
    while(director.all().size()<3 && variation<200);
    REQUIRE(director.all().size()>=3);
    auto before=director.stage();
    const auto& s=run->state().currentSnapshot();
    while(s.phase!=sim::RunPhase::Completed){
        REQUIRE(s.phase!=sim::RunPhase::Failed && s.tick<900000 && run->advance(4./60.,{}));
        director.update(*run);
        if(director.stage()==before)continue;
        ++stages;before=director.stage();
        if(before==D::Stage::Hold){
            ++held;
            REQUIRE(s.speedMps<=.05 && *s.commandMps==0. && *director.instruction() && director.remaining(s.tick)>0);
        }
        if(before==D::Stage::Caution && !resumed){
            ++resumed;
            const auto tape=run->save();
            auto again=game::RunSession::open(pack,hash,"svc_b3_su_karuizawa_189",tape,false);
            REQUIRE(again && again->state().currentSnapshot().tick==s.tick && again->state().currentSnapshot().commandMps==s.commandMps);
            D restored;restored.reset(again->state(),variation,D::Rate::Often);
            REQUIRE(restored.stage()==D::Stage::Caution && restored.event()->at==director.event()->at);
        }
    }
    REQUIRE(stages>=6 && resumed==1 && !director.active() && s.mode==sim::SignalMode::Normal);
    const auto& last=run->review().legs().back();
    REQUIRE(last.excusedS>20);
    std::cout<<"PASS "<<planned<<" planned incidents, "<<stages<<" stages, "<<held<<" holds, "<<last.lateS<<" s late with "<<last.excusedS<<" s excused, time marks "<<last.time<<std::endl;
}
