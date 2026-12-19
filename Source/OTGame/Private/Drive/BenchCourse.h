#pragma once
#include "RunSession.h"
#include "TokyoService.h"
#include "Data/OTDigest.h"
#include "Data/OTDataValidator.h"
#include <cmath>

namespace ot::bench {
// Independent service, owned only by this measurement. The driver's
// simulation, input log, save slot, schedule and controller remain intact.
class Course {
public:
    static constexpr std::size_t Origin=9,Destination=10;
    static constexpr double Start=18460.,End=20050.;
    enum class Step { Busy, Ready, Arrived, Failed };
    bool load(const std::string& json) {
        clear();
        auto next=std::make_shared<data::ScenarioBundle>();
        std::vector<data::Diagnostic> errors;
        if (!data::loadScenarioBundleFromJson(json,*next,errors) || !game::appendTokyo(*next) ||
            !data::validateScenarioBundle(*next).ok)return false;
        name=next->services.back().id;
        digest=data::sha256Hex(json+game::TokyoRevision);
        pack=next;
        return restart();
    }
    bool restart() {
        clock=0.;ready=false;
        if(!pack)return false;
        run=game::RunSession::start(pack,digest,name,"ot_bench_kosugi_nishioi");
        if(!run || !run->setAutomatic(true))return false;
        const auto& p=run->state().resolvedPath();
        return p.vertexNodeIds.size()==14 && p.edgeIds.size()==13 && p.edgeIds.at(Origin)=="e_09c" &&
            p.vertexNodeIds[Origin]=="musashi_kosugi" && p.vertexNodeIds[Destination]=="nishi_oi" &&
            p.cumulativeM[Origin]==Start && p.cumulativeM[Destination]==End;
    }
    void clear() {
        run.reset();pack.reset();name.clear();digest.clear();clock=0.;ready=false;
    }
    const game::RunSession* session() const {return run.get();}
    double position() const {return run?run->state().currentSnapshot().pathM:0.;}
    std::uint64_t tick() const {return run?run->state().currentSnapshot().tick:0;}
    Step seek(int limit) {
        if (!run || limit<=0)return Step::Failed;
        if(ready)return Step::Ready;
        const auto& s=run->state().currentSnapshot();
        for(int j=0;j<limit;++j) {
            if(!one() || s.tick>240000 || s.callIndex>Origin)return Step::Failed;
            if(s.pathM>=Start && s.callIndex==Origin) {
                ready=true;
                return Step::Ready;
            }
        }
        return Step::Busy;
    }
    Step advance(double dt) {
        if(!ready || !run || !std::isfinite(dt) || dt<0 || dt>=2.)return Step::Failed;
        const auto& s=run->state().currentSnapshot();
        if(s.callIndex>=Destination)return Step::Arrived;
        clock+=dt;
        while(clock+1.e-10>=sim::kFixedDt) {
            clock-=sim::kFixedDt;
            if(!one() || s.tick>260000)return Step::Failed;
            if(s.callIndex>=Destination)
                return std::abs(s.pathM-End)<=.5?Step::Arrived:Step::Failed;
        }
        return Step::Busy;
    }
private:
    game::RunSession::Pack pack;
    std::unique_ptr<game::RunSession> run;
    std::string name,digest;
    double clock=0.;
    bool ready=false;
    bool one() {
        return run->advance(sim::kFixedDt,{})==1 &&
            run->state().currentSnapshot().phase!=sim::RunPhase::Failed;
    }
};
}
