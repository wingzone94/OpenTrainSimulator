// The choice screen of an incident, for every train of every line: valid rows,
// an early end at the chosen station, and the same after a save.
#include "DepartureBoard.h"
#include "Disruption.h"
#include "IncidentPanel.h"
#include "RouteRestrictions.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
using namespace ot;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;}}while(false)
int main(int argc,char** argv){
    // Two halves can run side by side: test_incident_choice 0|1
    const int half=argc>1?std::atoi(argv[1]):-1;int index=0;
    using D=game::Disruption;
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack)&&game::appendChiba(*pack)&&game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack)&&game::hapi::append(*pack)&&game::tokyu::append(*pack)&&game::expansion::append(*pack));
    for(auto& s:pack->services)REQUIRE(game::applyRestrictions(*pack,s));
    const auto hash=data::sha256Hex(raw.str());
    // Every train: the choices are valid, and an early end is kept in a save.
    int asked=0,ended=0,changed=0;
    std::set<std::string> forks;
    for(const auto& train:pack->services){
        if(half>=0 && index++%2!=half)continue;
        auto now=game::RunSession::start(pack,hash,train.id,"choice");
        REQUIRE(now && now->setAutomatic(true));
        D talk;uint64_t v=0;
        const auto good=[&](){for(const auto& e:talk.all())if(D::stops(e.kind))return &e==&talk.all().front();return false;};
        do talk.reset(now->state(),++v,D::Rate::Often);while(!good() && v<400);
        if(!good()){std::cout<<"never "<<train.id<<std::endl;continue;}
        const auto& t=now->state().currentSnapshot();
        while(talk.stage()!=D::Stage::Hold && t.phase!=sim::RunPhase::Completed){REQUIRE(t.phase!=sim::RunPhase::Failed && now->advance(4./60.,{}));talk.update(*now);}
        if(!talk.choosing()){std::cout<<"last leg "<<train.id<<std::endl;continue;}
        ++asked;
        const auto rows=talk.options();
        REQUIRE(rows.size()<=4 && rows[0].act==D::Option::Act::Wait);
        for(size_t i=0;i<rows.size();++i){
            const auto w=incident::words(talk,rows[i]);
            REQUIRE(!w.name.empty() && !w.note.empty());
            REQUIRE(incident::touch(300.f,incident::Panel::rowTop(int(i))+5.f,int(rows.size()))==int(i));
            if(rows[i].act==D::Option::Act::End)REQUIRE(rows[i].call>int(t.callIndex) && rows[i].call+1<int(train.calls.size()));
        }
        REQUIRE(incident::touch(300.f,incident::Panel::rowTop(int(rows.size()))+5.f,int(rows.size()))==-1);
        const bool through=std::any_of(train.calls.begin()+t.callIndex+1,train.calls.end(),[](const auto& c){return c.nodeId=="sk_hazawa";});
        if(through){
            const auto& last=rows.back();
            REQUIRE(rows.size()>=3 && rows[rows.size()-2].place=="羽沢横浜国大");
            REQUIRE(last.place=="新横浜" || last.act==D::Option::Act::Change);
            forks.insert(train.id);
        }
        // Take the last row, and drive to the new end.
        const int row=int(rows.size())-1;
        if(rows[row].act==D::Option::Act::Slow)continue;
        const auto kind=talk.event()->kind;
        const int wait=talk.event()->holdS;
        REQUIRE(talk.decide(*now,row) && now->curtailed() && !talk.choosing());
        REQUIRE(int(now->state().service().calls.size())==rows[row].call+1);
        if(kind==D::Kind::Injury)REQUIRE(talk.event()->holdS<=25 && wait>=100);
        // One train of each kind of ending is driven to its new terminus.
        if(rows[row].call-int(t.callIndex)>4 && !through)continue;
        while(t.phase!=sim::RunPhase::Completed){REQUIRE(t.phase!=sim::RunPhase::Failed && now->advance(4./60.,{}));talk.update(*now);}
        REQUIRE(int(t.callIndex)==rows[row].call && !talk.active());
        const auto tape=now->save();
        const auto again=game::RunSession::open(pack,hash,train.id,tape,false);
        REQUIRE(again && again->curtailed() && again->state().currentSnapshot().phase==sim::RunPhase::Completed);
        ++ended;
        if(rows[row].act==D::Option::Act::Change){REQUIRE(!talk.change().empty());++changed;}else REQUIRE(talk.change().empty());
    }
    std::cout<<asked<<" trains asked, "<<ended<<" ended early, "<<changed<<" changes of train, "<<forks.size()<<" through trains"<<std::endl;
    if(half<0)REQUIRE(asked>100 && ended>60 && changed>=2 && forks.size()>=5);
    std::cout<<"PASS incident choices"<<std::endl;
    return 0;
}
