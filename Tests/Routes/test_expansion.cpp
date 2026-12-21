#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "RouteRestrictions.h"
#include "RunSession.h"
#include "RouteGuide.h"
#include "Alignment.h"
#include "ConsistDatums.h"
#include "PlatformDoors.h"
#include "Announcement.h"
#include "BranchMeets.h"
#include "RegionalLots.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>

using namespace ot;
namespace ex=ot::game::expansion;
#define REQUIRE(x) do { if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;} }while(false)
int main(int argc,char** argv){
    const bool shortRun=argc>1 && std::string(argv[1])=="short";
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack)&&game::appendChiba(*pack)&&game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack)&&game::hapi::append(*pack)&&game::tokyu::append(*pack));
    game::DepartureBoard original;
    REQUIRE(original.read(*pack,false));
    auto previous=std::make_shared<data::ScenarioBundle>(*pack);
    REQUIRE(ex::append(*previous,true));
    REQUIRE(data::validateScenarioBundle(*previous).ok);
    REQUIRE(ex::append(*pack) && !ex::append(*pack));
    REQUIRE(pack->services.size()==ex::Last);
    for(auto& svc:pack->services)if(ex::working(svc.id))REQUIRE(game::applyRestrictions(*pack,svc));
    auto audit=data::validateScenarioBundle(*pack);
    for(auto& d:audit.diagnostics)std::cerr<<d.code<<" "<<d.message<<std::endl;
    REQUIRE(audit.ok);
    game::DepartureBoard board;
    REQUIRE(board.read(*pack,false));
    REQUIRE(board.options(0)==7);
    for(size_t i=0;i<original.services.size();++i){
        REQUIRE(original.services[i].slot==board.services[i].slot);
        REQUIRE(original.services[i].serviceId==board.services[i].serviceId);
    }
    std::set<int> picks;
    for(int line=0;line<board.options(0);++line){
        board.open=0;board.selectOption(line);
        REQUIRE(board.line()==line);
        for(int t=0;t<board.options(1);++t){
            board.open=1;board.selectOption(t);
            REQUIRE(board.value(1)==t);
            for(int m=0;m<(line?board.options(2):1);++m){
                if(line){board.open=2;board.selectOption(m);REQUIRE(board.value(2)==m);}
                REQUIRE(board.line()==line);
                picks.insert(board.current().slot);
            }
        }
    }
    REQUIRE(picks.size()==board.services.size());
    REQUIRE(ex::AirportSlot==62 && ex::AbikoSlot==63 && ex::Last==64);
    board.open=0;board.selectOption(0);board.open=0;board.selectOption(6);
    REQUIRE(board.current().slot==64 && board.options(2)==4);
    const int slots[]={64,59,60,61},models[]={ex::Uno115,ex::Uno113,ex::Uno223,ex::Uno227};
    const int starts[]={975,915,975,975},ends[]={1033,972,1032,1032},carCounts[]={3,4,2,3};
    for(int m=0;m<4;++m){
        board.open=2;board.selectOption(m);
        const int slot=slots[m];
        const auto& train=pack->services[slot-1];
        REQUIRE(board.current().slot==slot && board.current().cars==carCounts[m]);
        REQUIRE(ex::atSlot(slot)->model==models[m] && ex::unoRow(slot)==m);
        REQUIRE(train.calls.front().depS==starts[m]*60 && train.calls.back().arrS==ends[m]*60);
        REQUIRE(train.calls.size()==15 && train.calls[7].nodeId=="un_chayamachi");
        if(!m){REQUIRE(!ex::previousUnoAvailable(slot));continue;}
        auto& old=previous->services[slot-1];
        REQUIRE(game::applyRestrictions(*previous,old));
        REQUIRE(old.id==train.id && old.calls.front().depS==975*60 && old.seed==train.seed);
        REQUIRE(old.formationId==(m==1?"f_113_okayama":m==2?"f_223_5000":"f_227_500"));
        const auto oldHash=data::sha256Hex(raw.str()+ex::versionFor(slot,true));
        const auto nowHash=data::sha256Hex(raw.str()+ex::versionFor(slot));
        auto oldRun=game::RunSession::start(previous,oldHash,old.id,"beta3");
        REQUIRE(oldRun && oldRun->setAutomatic(true));
        for(int t=0;t<700;++t)REQUIRE(oldRun->advance(4./60.,{}));
        const auto tape=oldRun->save();
        REQUIRE(!game::RunSession::open(pack,nowHash,old.id,tape,false));
        auto resumed=game::RunSession::open(previous,oldHash,old.id,tape,false);
        REQUIRE(resumed && resumed->state().currentSnapshot().pathM==oldRun->state().currentSnapshot().pathM);
        auto cars=game::renderConsist(resumed->state().resolvedFormation().cars);
        REQUIRE(cars.size()==size_t(m==1?4:2));
        REQUIRE(cars.front().layout.kind==game::CarKind::Front && cars.back().layout.kind==game::CarKind::Front);
        REQUIRE(cars.front().layout.branch==models[m] && cars.back().tail==-20.*cars.size());
    }
    for(const auto& t:ex::Drivers){
        data::TrainSeries read{};
        REQUIRE(data::parseTrainSeries(t.code,read) && read==t.series);
        REQUIRE(data::trainSeriesToString(t.series)==t.code);
    }
    int pairs=0,forests=0,meadows=0,bridges=0;
    for(double m=12.5;m<24600.;m+=25.)for(int side:{-1,1}){
        const auto w=rail::lots::sagami(m,side,false);
        const auto e=rail::lots::sagami(24600.-m,-side,true);
        REQUIRE(w.strip==e.strip && w.side==e.side && w.seed()==e.seed());
        REQUIRE(w.near==e.near && w.far==e.far && w.water==e.water);
        ++pairs;
    }
    for(int k=0;k<rail::hokuriku::Count;++k){
        const auto& stop=game::hapi::Stops[k];
        const auto plan=rail::hokuriku::layout(k);
        const auto throat=rail::hokuriku::at(stop.m);
        REQUIRE(throat.plan.index==k && throat.influence==1.);
        REQUIRE(plan.faces>=2 && plan.faces<=6 && plan.roads<=6);
        REQUIRE(throat.lateral(plan.own)==0. && throat.far()>=4.);
        int serving=0;
        for(int f=0;f<plan.faces;++f)if(plan.serves(f))++serving;
        REQUIRE(serving==1);
        if(k==0 || k==7 || k==8)REQUIRE(!plan.right);
        if(k==4 || k==12)REQUIRE(plan.right);
        for(int road=0;road<plan.roads;++road){
            for(int isle=0;isle<plan.platforms;++isle)
                REQUIRE(std::abs(plan.tracks[road]-plan.slabs[isle])>4.839);
            if(road>0)REQUIRE(throat.lateral(road)-throat.lateral(road-1)>3.99);
        }
    }
    REQUIRE(rail::hokuriku::at(0.).plan.platforms==3 && rail::hokuriku::at(54000.).plan.roads==4);
    REQUIRE(rail::hokuriku::at(4300.).far()==4. && rail::hokuriku::at(16600.).plan.platforms==2);
    const auto& hp=rail::cover("hp");
    REQUIRE(hp.size==3372 && rail::cover("so").size==984);
    for(double m=12.5;m<84300.;m+=25.)for(int side:{-1,1}){
        const auto p=rail::lots::hokuriku(m,side);
        if(p.woods())++forests;
        if(p.meadow())++meadows;
        if(p.water)++bridges;
    }
    REQUIRE(pairs==1968 && forests>1200 && meadows>210 && bridges>50);
    std::cout<<"PASS "<<pairs<<" mirrored Sotetsu strips. Hokuriku raw cover: "<<forests
             <<" woods or parks, "<<meadows<<" fields or parks, "<<bridges<<" waterside samples\n";
    int passed=0,opponents=0;
    std::set<int> seenModels;
    static_assert(ex::MSE==ex::StockCount && ex::RSE>ex::StockCount,"Passing-only trains cannot be selected");
    const auto hash=data::sha256Hex(raw.str()+ex::Revision);
    for(int slot=ex::First;slot<=ex::Last;++slot){
        const auto& d=board.services[board.rowFor(slot)];
        const auto& w=*ex::atSlot(slot);
        REQUIRE(w.id==d.serviceId && &w==ex::working(d.serviceId));
        auto run=game::RunSession::start(pack,hash,d.serviceId,"expansion");
        REQUIRE(run);
        const auto& sim=run->state();
        const auto& s=sim.currentSnapshot();
        const auto& path=sim.resolvedPath();
        const auto& train=sim.service();
        const auto* c=ex::pathInfo(path.id);
        REQUIRE(c && c==ex::serviceInfo(d.serviceId));
        REQUIRE(path.totalLengthM==c->length()+c->offset());
        REQUIRE(d.stops==(w.route==ex::Route::Airport?36:c->count));
        REQUIRE(s.carCount==(w.model<0?11:ex::Drivers[w.model].cars));
        REQUIRE(train.calls.front().depS==w.minute*60);
        for(size_t k=1;k<train.calls.size();++k){
            const auto* sentence=ot::audio::sentence(train.calls[k-1].nodeId,train.calls[k].nodeId);
            REQUIRE(sentence && sentence->automatic[0] && sentence->crew[0]);
        }
        rail::Alignment alignment;
        alignment.reset(path);
        REQUIRE(alignment.Branch.profile && alignment.Branch.info==c);
        REQUIRE(alignment.Branch.profile->size==c->length()/25+1);
        using Track=rail::BranchTrack;
        for(int station=0;station<c->count;++station){
            const auto& track=alignment.Branch;
            const double at=track.mark(station);
            const auto p=track.station(station);
            REQUIRE(p.platforms>=1 && p.platforms<=2 && p.faces>=p.platforms && p.faces<=4);
            REQUIRE(p.roads>=1 && p.roads<=4 && p.other<p.roads);
            REQUIRE(std::abs(track.opposite(at)-p.tracks[p.other])<.001);
            REQUIRE(p.right==alignment.rightAtStop(at));
            int near=0;
            for(int f=0;f<p.faces;++f)if(p.serves(f))++near;
            REQUIRE(near==1);
            for(int a=0;a<p.platforms;++a)for(int j=0;j<p.roads;++j)
                REQUIRE(std::abs(p.tracks[j]-p.slabs[a])>4.839);
            for(int j=1;j<p.other;++j)REQUIRE(track.hasSiding(at,j) && std::abs(track.siding(at,j)-p.tracks[j])<.001);
            REQUIRE(!track.hasSiding(at,p.other));
            if(track.pattern(station)==Track::FencedTwin)REQUIRE(p.faces==2 && p.right);
        }
        if(w.route==ex::Route::Gotemba){
            REQUIRE(alignment.Branch.pattern(2)==Track::Opposed && !alignment.rightAtStop(13100.));
            REQUIRE(alignment.rightAtStop(38200.) && alignment.rightAtStop(57800.));
            REQUIRE(alignment.Branch.station(13).faces==2);
        }
        if(w.route==ex::Route::Airport){
            REQUIRE(!alignment.rightAtStop(99000.) && alignment.Gates.second.edge(0)<0.);
            REQUIRE(alignment.rightAtStop(100000.) && alignment.Gates.airport.edge(0)>0.);
            REQUIRE(alignment.Branch.station(5).roads==4);
            REQUIRE(!c->single(31299.) && c->single(31300.));
            REQUIRE(alignment.Branch.opposite(91050.)==4. && alignment.Branch.opposite(91300.)==0.);
            REQUIRE(alignment.Branch.opposite(91200.)>0. && alignment.Branch.opposite(91200.)<4.);
        }
        if(w.route==ex::Route::Abiko)REQUIRE(alignment.Branch.pattern(7)==Track::Opposed);
        if(w.route==ex::Route::Uno)REQUIRE(alignment.Branch.pattern(3)==Track::Opposed && alignment.Branch.pattern(12)==Track::Opposed);
        for(int j=0;j<c->length();j+=25) {
            const double x=c->offset()+j;
            const auto a=alignment.at(x),b=alignment.at(x+25);
            const double span=(b.p-a.p).length();
            REQUIRE(span>24.8 && span<25.01);
            REQUIRE(std::abs(alignment.Branch.level(x+25)-alignment.Branch.level(x))<=.702);
            REQUIRE(std::abs(alignment.Branch.heading(x+25)-alignment.Branch.heading(x))<6.01);
            REQUIRE(std::isfinite(alignment.carPitch(x)) && std::abs(alignment.carPitch(x))<4.);
            REQUIRE(std::isfinite(alignment.cab(x).p.x));
        }
        int expressCount=0;
        for(const auto& meet:ex::Traffic){
            if(meet.route!=w.route)continue;
            ++opponents;
            seenModels.insert(meet.model);
            const auto& line=alignment.Branch;
            const double center=meet.at(line);
            REQUIRE(center>line.info->offset() && center<path.totalLengthM);
            REQUIRE(meet.cars()>=2 && meet.cars()<=10);
            REQUIRE(meet.part(0)==ex::Passing::Front && meet.part(meet.cars()-1)==ex::Passing::Tail);
            if(meet.model>=ex::StockCount){
                REQUIRE(w.route==ex::Route::Gotemba && meet.loop());
                REQUIRE(meet.cars()==(meet.model==ex::MSE?6:7));
                REQUIRE(std::abs(meet.length()-(meet.model==ex::MSE?120.22:142.30))<.001);
                if(meet.model==ex::RSE)REQUIRE(meet.part(3)==ex::Passing::DoubleDeck && meet.part(4)==ex::Passing::DoubleDeck);
                ++expressCount;
            }
            const double time=ex::meetingTime(path,train,center);
            REQUIRE(time>0.);
            const auto testTick=uint64_t(time*60.);
            const auto active=ex::encounter(line,path,train,center,testTick);
            REQUIRE(active.train==&meet);
            const auto paused=ex::encounter(line,path,train,center,testTick);
            REQUIRE(paused.train==active.train && paused.front==active.front);
            double last=1.e9;
            for(int i=-160;i<=160;++i){
                const auto p=ex::position(line,meet,i*.25);
                REQUIRE(p.train==&meet && p.speedKmh>=0. && p.front<=last+.0001);
                last=p.front;
                for(double q=0;q<=meet.length();q+=2.)REQUIRE(line.opposite(p.front+q)>=3.41);
                REQUIRE(line.opposite(p.front+meet.length())>=3.41);
            }
        }
        REQUIRE(expressCount==(w.route==ex::Route::Gotemba?2:0));
        if(w.model>=0) {
            const auto& type=ex::Drivers[w.model];
            const auto& physical=sim.resolvedFormation().cars;
            auto cars=game::renderConsist(physical);
            REQUIRE(int(cars.size())==type.cars && cars.front().nose==0.f);
            REQUIRE(!cars.front().layout.reverse && cars.back().layout.reverse);
            REQUIRE(cars.back().tail==-type.cars*type.pitch);
            int collectors=0;
            for(size_t i=0;i<cars.size();++i) {
                const auto& car=cars[i];
                const auto& info=car.layout.geometry();
                REQUIRE(car.layout.branch==w.model && info.portals==type.doors);
                REQUIRE(car.layout.kind==((i==0||i+1==cars.size())?game::CarKind::Front:game::CarKind::Coach));
                if(car.layout.collector)collectors|=1<<(physical[i].unitNumber-1);
                for(int d=0;d<info.portals;++d) {
                    REQUIRE(car.door(d)>car.tail+1. && car.door(d)<car.nose-1.);
                    if(d)REQUIRE(std::abs(car.door(d)-car.door(d-1))>3.0);
                }
            }
            REQUIRE(collectors==type.pantographs);
            auto gates=game::doors::plan(physical,false,true,size_t(type.cars));
            REQUIRE(gates.served==type.doors*type.cars);
            REQUIRE(int(gates.bays.size())==type.cars*(type.series==data::TrainSeries::Series113_Okayama?4:type.doors));
        }
        if(w.route==ex::Route::Negishi)REQUIRE(d.end=="横浜" && d.end!=w.destination);
        double m=0;
        for(const auto& b:train.speedBands){
            REQUIRE(b.startM==m && b.endM>b.startM && b.limitMps>0. && b.limitMps<=120./3.6);
            m=b.endM;
        }
        REQUIRE(m==path.totalLengthM);
        for(const auto& call:train.calls)REQUIRE(path.vertexNodeIds[call.vertex]==call.nodeId);
        std::cout<<slot<<" "<<d.serviceId<<" "<<d.origin<<" to "<<d.end<<" "<<w.destination<<" "<<s.carCount<<" cars "<<d.stops<<" calls "<<m<<" m"<<std::endl;
        if(shortRun)continue;
        REQUIRE(run->setAutomatic(true));
        size_t previous=0;
        while(s.phase!=sim::RunPhase::Completed){
            if(s.phase==sim::RunPhase::Failed || s.tick>1200000 || !run->advance(4./60.,{})){
                std::cerr<<"Stopped "<<d.serviceId<<" phase "<<int(s.phase)<<" tick "<<s.tick<<" at "<<s.pathM<<" calls "<<s.callIndex<<std::endl;
                return 1;
            }
            if(previous!=s.callIndex){
                REQUIRE(s.callIndex==++previous);
                REQUIRE(s.displayPathM==path.cumulativeM[train.calls[previous].vertex]);
            }
        }
        REQUIRE(s.callIndex+1==train.calls.size());
        REQUIRE(s.carCount==(w.model<0?15:ex::Drivers[w.model].cars));
        REQUIRE(sim.stopRecords().size()==train.calls.size()-1);
        const auto saved=run->save();
        auto resumed=game::RunSession::open(pack,hash,d.serviceId,saved,false);
        REQUIRE(resumed && resumed->state().currentSnapshot().tick==s.tick);
        REQUIRE(resumed->state().currentSnapshot().pathM==s.pathM);
        std::cout<<"completed "<<s.tick<<" ticks, "<<sim.stopRecords().size()<<" stops and restored save"<<std::endl;
        ++passed;
    }
    REQUIRE(shortRun || passed==ex::Count);
    REQUIRE(seenModels.size()==ex::StockCount+2);
    std::cout<<"PASS "<<opponents<<" scheduled encounters and 12 appearances"<<std::endl;
    std::cout<<"PASS "<<picks.size()<<" options "<<passed<<" full journeys"<<std::endl;
}
