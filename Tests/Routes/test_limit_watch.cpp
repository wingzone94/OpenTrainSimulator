#undef NDEBUG
#include "PointCall.h"
#include "LimitWatch.h"
#include "TravelRate.h"
#include "EbinaLocal.h"
#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
using namespace ot;
using game::LimitSource;using game::LimitCall;using Kind=LimitSource::Kind;
int main() {
    std::set<std::string> script;
    std::ifstream table(OT_REPO_ROOT "/docs/Announcements/script.csv");
    for(std::string row;std::getline(table,row);)script.insert(row.substr(0,row.find(',')));
    sim::Snapshot s;s.phase=sim::RunPhase::Running;s.limitMps=80/3.6;
    auto r=LimitSource::read(s,"svc_chiba_e235");
    assert(r.kind==Kind::Ats && r.kmh==80);
    assert(LimitSource::read(s,"svc_b3_ng_omiya").kind==Kind::Atc);
    s.displayPathM=23000;assert(LimitSource::read(s,"svc_b3_eo_ogawa_5050").kind==Kind::Ats);
    s.displayPathM=25000;assert(LimitSource::read(s,"svc_b3_eo_ogawa_5050").kind==Kind::Atc);
    s.displayPathM=58000;assert(LimitSource::read(s,"svc_b3_ek_kawagoe_e233").kind==Kind::Ats);
    s.displayPathM=70000;assert(LimitSource::read(s,"svc_b3_ek_kawagoe_e233").kind==Kind::Atc);
    s.displayPathM=90000;assert(LimitSource::read(s,"svc_b3_ek_kawagoe_e233").kind==Kind::Ats);
    s.mode=sim::SignalMode::Atc;s.commandMps=25/3.6;
    r=LimitSource::read(s,"svc_chiba_e235");assert(r.kind==Kind::Signal && r.kmh==25);
    r=LimitSource::read(s,"svc_b3_ng_omiya");assert(r.kind==Kind::Atc && r.kmh==25);
    s.commandMps=120/3.6;r=LimitSource::read(s,"svc_chiba_e235");assert(r.kind==Kind::Ats && r.kmh==80);
    s.limitMps.reset();s.commandMps.reset();s.mode=sim::SignalMode::Normal;
    assert(LimitSource::read(s,"svc_chiba_e235").kmh==-1);

    LimitCall call;using L=LimitCall::List;
    const LimitSource a{Kind::Ats,80},b{Kind::Ats,60},order{Kind::Signal,25},stop{Kind::Signal,0};
    s.tick=1;assert((call.step(1,s,a,-1,'F')==L{"SayF_Limit_80"}));
    s.tick=2;assert(call.step(1,s,a,-1,'F').empty());
    s.tick=3;assert((call.step(1,s,a,60,'M')==L{"SayM_LimitAhead","SayM_Limit_60"}));
    s.tick=4;assert(call.step(1,s,a,60,'M').empty());
    s.tick=5;assert(call.step(1,s,b,-1,'M').empty()); // already told
    s.tick=6;assert((call.step(1,s,a,-1,'F')==L{"SayF_Limit_80"}));
    s.tick=7;assert((call.step(1,s,order,-1,'F')==L{"SayF_Signal_25"}));
    s.tick=8;assert((call.step(1,s,stop,-1,'F')==L{"SayF_LimitStop"}));
    s.tick=9;assert((call.step(1,s,a,-1,'F')==L{"SayF_Limit_80"}));
    s.tick=2;assert((call.step(1,s,a,-1,'F')==L{"SayF_Limit_80"})); // rewound
    s.phase=sim::RunPhase::Stopped;s.tick=10;assert(call.step(1,s,b,-1,'F').empty());
    for(char v:{'F','M','D'})for(int k=0;k<=130;++k)if(LimitCall::spoken(k))
        assert(script.count(std::string("Say")+v+(k?"_Limit_"+std::to_string(k):"_LimitStop")));
    for(const char* n:{"SayF_LimitAhead","SayM_LimitAhead","SayD_LimitAhead","SayF_Signal_70","SayM_Signal_70","SayD_Signal_70",
        "SayF_Signal_45","SayM_Signal_45","SayD_Signal_45","SayF_Signal_25","SayM_Signal_25","SayD_Signal_25"})assert(script.count(n));

    {   // Pointing and calling along three stations, the middle one passed.
        data::Service train;data::ResolvedPath path;path.cumulativeM={0.,3000.,6000.,9000.};
        train.calls={{0,"a",100,100},{2,"c",400,430},{3,"d",600,600}};
        game::PointCall point;using P=game::PointCall::List;
        sim::Snapshot t;t.phase=sim::RunPhase::Stopped;t.tick=0;
        assert(point.step(7,t,train,path,false).empty());
        t.phase=sim::RunPhase::Running;t.tick=60;t.pathM=.1;assert((point.step(7,t,train,path,false)==P{"SayD_Point_Go"}));
        t.tick=120;t.pathM=200;assert((point.step(7,t,train,path,false)==P{"SayD_Point_NextPass"}));
        t.tick=180;t.pathM=2700;assert((point.step(7,t,train,path,false)==P{"SayD_Point_Pass"}));
        t.tick=240;t.pathM=3200;assert((point.step(7,t,train,path,false)==P{"SayD_Point_NextStop"}));
        t.tick=300;t.pathM=5500;assert((point.step(7,t,train,path,false)==P{"SayD_Point_Stop"}));
        t.tick=301;assert(point.step(7,t,train,path,false).empty());
        t.phase=sim::RunPhase::Stopped;t.callIndex=1;t.pathM=6000.5;t.tick=60*300;assert((point.step(7,t,train,path,false)==P{"SayD_Point_Mark"}));
        t.tick=60*320;assert((point.step(7,t,train,path,false)==P{"SayD_Point_Time"}));
        t.tick=60*327;assert((point.step(7,t,train,path,false)==P{"SayD_Point_Doors"}));
        t.phase=sim::RunPhase::Running;t.tick=60*331;assert((point.step(7,t,train,path,true)==P{"SayD_Point_CabGo"}));
        t.tick=60*340;t.pathM=6300;assert((point.step(7,t,train,path,true)==P{"SayD_Point_NextLast"}));
        for(const char* w:game::PointCall::Words)assert(script.count(std::string("SayD_Point_")+w));
    }
    // Skipping a wait gives the same state as sitting through it.
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    assert(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    assert(game::appendTokyo(*pack) && game::appendChiba(*pack) && game::appendDown(*pack));
    assert(game::sotetsu::append(*pack) && game::hapi::append(*pack));
    const auto digest=data::sha256Hex("skip");
    const auto& service=pack->services.at(game::hapi::Rapid-1);
    auto quick=game::RunSession::start(pack,digest,service.id,"skip"),slow=game::RunSession::start(pack,digest,service.id,"skip");
    assert(quick && slow);
    game::WaitSkip skip;
    skip.start(*quick);assert(!skip.on); // nothing to wait for yet
    quick->setAutomatic(true);slow->setAutomatic(true);
    const double dt=sim::kFixedDt*4;
    int guard=0;
    while(!game::WaitSkip::offered(*quick) && ++guard<200000)quick->advance(dt,{});
    assert(guard<200000);
    const auto before=quick->state().currentSnapshot().tick;
    skip.start(*quick);assert(skip.on);
    int frames=0;
    while(skip.on && ++frames<400)skip.advance(*quick);
    const auto& q=quick->state().currentSnapshot();
    const double left=game::WaitSkip::wait(quick->state());
    assert(q.phase==sim::RunPhase::Stopped && left<=5. && left>4.8 && frames<60);
    while(slow->state().currentSnapshot().tick<q.tick)slow->advance(dt,{});
    const auto& w=slow->state().currentSnapshot();
    assert(w.tick==q.tick && w.pathM==q.pathM && w.callIndex==q.callIndex);
    for(int i=0;i<200;++i){quick->advance(dt,{});slow->advance(dt,{});}
    assert(q.speedMps>0. && q.speedMps==w.speedMps && q.pathM==w.pathM);
    // Driving by hand, the wait passes as well and the train stays put.
    quick->setAutomatic(true);
    while(!game::WaitSkip::offered(*quick))quick->advance(dt,{});
    quick->setAutomatic(false);
    const double at=q.pathM;
    skip.start(*quick);
    while(skip.on)skip.advance(*quick);
    assert(!quick->automatic() && q.pathM==at && game::WaitSkip::wait(quick->state())<=5.);
    std::cout<<"PASS limit source, reading and skipped wait of "<<(q.tick-before)/60<<" s in "<<frames<<" frames\n";
}
