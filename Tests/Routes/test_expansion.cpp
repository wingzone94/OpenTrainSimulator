#include "GroundLevel.h"
#include "BranchLand.h"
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
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>

// Expresses with one door a side: on the middle cars, or on the leading cars.
static bool single(ot::data::TrainSeries s,bool middle) {
    using T=ot::data::TrainSeries;
    if(middle)return s==T::SeriesE257_2000 || s==T::SeriesE257_0;
    return s==T::Series383;
}

using namespace ot;
namespace ex=ot::game::expansion;
#define REQUIRE(x) do { if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;} }while(false)
int main(int argc,char** argv){
    const bool shortRun=argc>1 && std::string(argv[1])=="short";
    const bool eastOnly=argc>1 && std::string(argv[1])=="tozai";
    // "0/2" and "1/2" drive every second train; all static checks run in both.
    const std::string part=argc>1 && !shortRun && !eastOnly?argv[1]:"0/1";
    REQUIRE(part.size()==3 && part[1]=='/');
    const int share=part[2]-'0',turn=part[0]-'0';
    REQUIRE(share>0 && turn>=0 && turn<share);int left=0;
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
    for(size_t i=0;i<original.services.size();++i){
        REQUIRE(original.services[i].slot==board.services[i].slot);
        REQUIRE(original.services[i].serviceId==board.services[i].serviceId);
    }
    std::set<int> picks;
    for(auto line:board.lines(0)){
        REQUIRE(!board.trains(line).empty());
        for(int row:board.trains(line)){
            board.choose(row);
            REQUIRE(board.line()==line && board.selection==row);
            REQUIRE(picks.insert(board.current().slot).second);
        }
    }
    REQUIRE(picks.size()==pack->services.size()); // slot 0 is in the other pack
    REQUIRE(ex::AirportSlot==62 && ex::AbikoSlot==63 && ex::ShinetsuFirst==65 && ex::working("svc_b3_sd_ueno_189")==ex::atSlot(84));
    REQUIRE(board.trains(game::DepartureBoard::Uno).size()==8);
    const int slots[]={64,59,60,61},models[]={ex::Uno115,ex::Uno113,ex::Uno223,ex::Uno227};
    const int starts[]={975,915,975,975},ends[]={1033,972,1032,1032},carCounts[]={3,4,2,3};
    for(int m=0;m<4;++m){
        const int slot=slots[m];
        board.pick(slot);
        const auto& train=pack->services[slot-1];
        REQUIRE(board.current().slot==slot && board.current().cars==carCounts[m]);
        REQUIRE(ex::atSlot(slot)->model==models[m] && ex::unoRow(slot)==m);
        REQUIRE(train.calls.front().depS==starts[m]*60);
        // Only a leg far longer than its running time may be shortened.
        REQUIRE(m?train.calls.back().arrS==ends[m]*60:
            train.calls.back().arrS<=ends[m]*60 && train.calls.back().arrS>=ends[m]*60-90);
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
    int passed=0,opponents=0,goods=0;
    int tsudanuma=0,katsutadai=0,rapids=0;
    std::set<int> seenModels;
    static_assert(ex::MSE==ex::StockCount && ex::RSE>ex::StockCount,"Passing-only trains cannot be selected");
    const auto hash=data::sha256Hex(raw.str()+ex::Revision);
    for(int slot=ex::First;slot<=ex::Last;++slot){
        const auto& d=board.services[board.rowFor(slot)];
        const auto& w=*ex::atSlot(slot);
        REQUIRE(w.id==d.serviceId && &w==ex::working(d.serviceId));
        const bool east=w.route==ex::Route::TozaiThrough || w.route==ex::Route::ToyoThrough;
        if(eastOnly && !east)continue;
        auto run=game::RunSession::start(pack,hash,d.serviceId,"expansion");
        REQUIRE(run);
        const auto& sim=run->state();
        const auto& s=sim.currentSnapshot();
        const auto& path=sim.resolvedPath();
        const auto& train=sim.service();
        const auto* c=ex::pathInfo(path.id);
        REQUIRE(c && c==ex::serviceInfo(d.serviceId));
        REQUIRE(path.totalLengthM==c->length()+c->offset());
        REQUIRE(d.stops==(w.route==ex::Route::Airport?36:w.route==ex::Route::Shinetsu?17:w.route==ex::Route::AsamaUp?7:ex::sotokyu(w.route) || *w.pattern?int(train.calls.size()):c->count));
        if(ex::sotokyu(w.route)){
            int expected=0;
            for(int j=0;j<c->count;++j)if(ex::stopsFor(w,*c)[j].arrive>=0)++expected;
            REQUIRE(d.stops==expected && d.stops<c->count);
            if(!*w.pattern)REQUIRE(d.stops>=30);
            if(*w.pattern){
                auto served=[&](const char* name){for(const auto& a:train.calls)if(a.nodeId==name)return true;return false;};
                REQUIRE(served("sk_nishiya") && served("sk_hazawa"));
                REQUIRE(served("sk_tsurugamine")!=ex::sotetsuLimited(w.pattern));
                if(ex::sotokyuJr(w.route))REQUIRE(served("sk_todakoen") && !served("sk_toda"));
            }
        }
        REQUIRE(s.carCount==(std::string(w.id).find("shonan_e2575")!=std::string::npos?14:ex::guest(w.model)?ex::stockCars(w.model):w.model<0?11:ex::Drivers[w.model].cars));
        REQUIRE(train.calls.front().depS==w.minute*60);
        REQUIRE(ot::audio::service(w.id));
        for(size_t k=1;k<train.calls.size();++k){
            REQUIRE(ot::audio::station(train.calls[k].nodeId));
        }
        rail::Alignment alignment;
        alignment.reset(path);
        REQUIRE(alignment.Branch.profile && alignment.Branch.info==c);
        REQUIRE(alignment.Branch.profile->size==c->length()/25+1);
        if(w.route==ex::Route::ToyokoDown || w.route==ex::Route::ToyokoUp ||
           w.route==ex::Route::ChuoRapid || w.route==ex::Route::ChuoExpress){
            alignment.Branch.info=ex::tozaiTrack(alignment.Branch.info,train.id);
            REQUIRE(alignment.Branch.info->stops==ex::stopsFor(w,*c));
        }
        if(w.route==ex::Route::KeihinNorth){
            REQUIRE(!alignment.regionalCovered(58420.));
            REQUIRE(alignment.regionalCovered(58460.));
            REQUIRE(!alignment.regionalCovered(58505.));
        }
        if(w.route==ex::Route::KeihinTohoku || w.route==ex::Route::KeihinRefresh)
            REQUIRE(!alignment.regionalCovered(22740.));
        if(w.route==ex::Route::ChuoRapid || w.route==ex::Route::ChuoExpress ||
           w.route==ex::Route::TokyoOtsuki || w.route==ex::Route::OtsukiTokyo){
            game::RouteGuide guide;
            std::map<std::string,std::string> names;
            for(int j=0;j<c->count;++j)names.emplace(c->stops[j].id,c->stops[j].name);
            guide.build(path,train,names);
            const bool local=w.route==ex::Route::ChuoRapid && !*w.pattern;
            const auto& line=alignment.Branch;
            int checked=0;
            for(int j=0;j<c->count;++j){
                const auto& st=c->stops[j];
                const auto plan=line.station(j);
                if(std::string_view(st.id)=="cc_yotsuya")REQUIRE(plan.ownFaces==2);
                if(!game::chuo::localOnly(st.id))continue;
                ++checked;
                const auto* point=guide.next(st.m-1.);
                REQUIRE(point && point->atM==st.m && point->name==st.name);
                REQUIRE(point->kind==(local?game::GuideKind::Stop:game::GuideKind::Parallel));
                REQUIRE(line.chuoAdjacent(j)==!local);
                if(local){REQUIRE(plan.ownFaces==2);continue;}
                REQUIRE(point->line=="中央・総武線各駅停車");
                REQUIRE(plan.ownFaces==0 && plan.roads==4 && plan.faces==2);
                REQUIRE(plan.platforms==((point->name=="水道橋" || point->name=="代々木")?2:1));
                for(int k=0;k<plan.platforms;++k){
                    for(int r=0;r<2;++r)REQUIRE(std::abs(plan.tracks[r]-plan.slabs[k])>8.);
                    for(double m=st.m-210.;m<=st.m+10.;m+=5.){
                        REQUIRE(std::abs(line.opposite(m)-4.)<.001);
                        for(int r=2;r<4;++r)
                            REQUIRE(std::abs(line.neighbour(m,plan.tracks[r]>0.,r-2)-plan.tracks[r])<.001);
                    }
                }
            }
            REQUIRE(checked==8);
        }
        using Track=rail::BranchTrack;
        for(int station=0;station<c->count;++station){
            const auto& track=alignment.Branch;
            const double at=track.mark(station);
            const auto p=track.station(station);
            if((w.route==ex::Route::TozaiThrough || w.route==ex::Route::ToyoThrough) && at==16200.){
                REQUIRE(!p.right && p.roads==1 && p.platforms==1 && p.slabs[0]<0.);
                for(double m=15350.;m<=16850.;m+=5.){
                    REQUIRE(track.upperRail(m)>=8.59 || track.returnRoad(m)>=3.99);
                    REQUIRE(std::abs(track.upperRail(m+5.)-track.upperRail(m))<.16);
                    if(m>=15980. && m<=16220.)REQUIRE(track.returnRoad(m)==0.);
                }
            }
            if(station==0 && track.jobanRapid()){
                const bool reverse=w.route==ex::Route::JobanUp;
                game::RouteGuide localGuide;
                std::map<std::string,std::string> localNames;
                for(int n=0;n<c->count;++n)localNames.emplace(c->stops[n].id,c->stops[n].name);
                localGuide.build(path,train,localNames);
                REQUIRE(localGuide.points.size()==18);
                REQUIRE(track.lane(reverse?32200.:7400.,reverse,0)==0.);
                for(double x=9375.;x<10425.;x+=12.5){
                    const double m=reverse?39600.-x:x;
                    const double rim=track.deckEdge(m,reverse);
                    REQUIRE(std::abs(rim-track.deckEdge(m+(reverse?-12.5:12.5),reverse))<3.5);
                    if(std::abs(x-9900.)<=330.)REQUIRE(reverse?rim>=31.:rim<=-27.);
                }
                for(const auto& localStop:game::joban::stations){
                    const double centre=localStop.centre;
                    const auto* next=localGuide.next((reverse?39600.-centre:centre)-200.);
                    REQUIRE(next && next->name==localStop.name && next->kind==game::GuideKind::Pass);
                    const bool side=(centre>17000.)!=reverse;
                    for(double x=centre-100.;x<=centre+100.;x+=5.){
                        const double m=reverse?39600.-x:x;
                        REQUIRE(track.lane(m,side,0)==1. && track.lane(m,side,1)==1.);
                        REQUIRE(std::abs(std::abs(track.neighbour(m,side,1)-track.neighbour(m,side,0))-9.68)<.001);
                    }
                }
            }
            const bool ofuna=track.negishiEnd() && track.ofunaM(at)==0.;
            if(ofuna)REQUIRE(p.platforms==5 && p.roads==10 && p.faces==10);
            const std::string_view stopId=c->stops[station].id;
            if(stopId=="kt_tabata" || stopId=="mo_tabata" || stopId=="kt_tamachi" ||
               stopId=="mo_tamachi" || stopId=="kt_ueno" || stopId=="mo_ueno"){
                const bool outer=w.route==ex::Route::KeihinTohoku || w.route==ex::Route::KeihinNorth ||
                                 w.route==ex::Route::YamanoteRefresh;
                const bool ueno=stopId=="kt_ueno" || stopId=="mo_ueno";
                const bool tamachi=stopId=="kt_tamachi" || stopId=="mo_tamachi";
                REQUIRE(p.right==outer && p.platforms==(ueno?4:2));
                REQUIRE(p.roads==(ueno?8:tamachi?6:4) && p.faces==2*p.platforms);
                // Both sides of the shared islands must have a running
                // road for the full train, including the end stations.
                for(int dx=-220;dx<=10;dx+=5){
                    if(outer){
                        REQUIRE(std::abs(track.siding(at+dx,1)-9.68)<.001);
                        REQUIRE(std::abs(track.siding(at+dx,2)-13.68)<.001);
                    }else{
                        REQUIRE(std::abs(track.neighbour(at+dx,false,0)+9.68)<.001);
                        REQUIRE(std::abs(track.neighbour(at+dx,true,0)-13.68)<.001);
                    }
                }
            }
            if(stopId=="sm_harataima" || stopId=="hc_harataima")
                REQUIRE(p.right && p.platforms==1 && p.roads==2);
            if(stopId=="tr_musashishiraishi")
                REQUIRE(!p.right && p.platforms==2 && p.roads==2);
            if(stopId=="tr_showa" || stopId=="tr_ogimachi")
                REQUIRE(p.right && p.platforms==1 && p.roads==1);
            if(stopId=="sk_izumichuo" || stopId=="sk_kitasando")
                REQUIRE(p.right && p.platforms==1 && p.roads==2);
            if(stopId=="tq_yutenji" || stopId=="sk_yutenji"){
                REQUIRE(!p.right && p.roads==3 && p.platforms==2 && p.other==2 && p.faces==2);
                for(bool rear:{false,true}){
                    const double inner=at+(rear?-237.5:37.5),end=at+(rear?-325.:125.);
                    REQUIRE(std::abs(track.yutenjiCrossover(inner,station)-track.siding(inner))<.001);
                    const double down=w.route==ex::Route::ToyokoDown?0.:track.opposite(end);
                    REQUIRE(std::abs(track.yutenjiCrossover(end,station)-down)<.001);
                }
            }
            if(stopId=="qs_motosumiyoshi")REQUIRE(!track.motosumiyoshi(station) && p.roads==4);
            if(stopId=="tq_motosumiyoshi" || stopId=="sk_motosumiyoshi" || stopId=="mg_motosumiyoshi"){
                const bool meguro=ex::meguro(w.route);
                const bool fast=!meguro && ex::stopsFor(w,*c)[station].arrive<0;
                REQUIRE(track.motosumiyoshi(station) && track.toyokoBypass(station)==fast);
                REQUIRE(p.roads==6 && p.platforms==2 && p.faces==4 && p.right!=meguro);
                double roads[6];std::copy_n(p.tracks,6,roads);std::sort(roads,roads+6);
                REQUIRE(std::abs(roads[fast?0:meguro?2:1])<.001);
                for(int j=1;j<6;++j){
                    const double gap=j==2 || j==4?9.68:4.;
                    REQUIRE(std::abs(roads[j]-roads[j-1]-gap)<.001);
                }
                for(bool far:{false,true}){
                    for(double dx=-20.*track.cars();dx<=0.;dx+=6.25)
                        REQUIRE(std::abs(track.motosumiyoshiSpur(at+dx,station,far)-p.tracks[4+int(far)])<.001);
                    for(double dx:{-20.*track.cars()-200.,200.}){
                        const double m=at+dx;
                        const double main=meguro?track.neighbour(m,far,0):far?track.opposite(m):0.;
                        REQUIRE(std::abs(track.motosumiyoshiSpur(m,station,far)-main)<.001);
                    }
                }
            }
            if(stopId=="qs_yutenji")REQUIRE(p.roads==2);
            if(stopId=="ssl_musashikosugi"){
                REQUIRE(track.jrKosugi(station) && p.platforms==2 && p.roads==2);
                REQUIRE(p.right==rail::shonan_scene::reverse(w.route));
            }
            if(stopId=="qs_nakameguro"){
                for(int side:{-1,1})for(int x=-220;x<=210;x+=5){
                    float lateral=0.f;
                    REQUIRE(!rail::besideDeck(c->key,track.local(at+x),side,lateral));
                }
            }
            if(track.sagamiOrigin() && station==0){
                REQUIRE(p.roads==2 && p.platforms==1 && p.right);
                for(int j=0;j<2;++j)for(int side=0;side<2;++side)
                    REQUIRE(std::abs(std::abs(rail::industrial::ChigasakiTracks[j*2+side]-rail::industrial::ChigasakiPlatforms[j])-4.84)<.001);
            }
            if(w.route==ex::Route::NambuBranch){
                namespace nb=rail::industrial;
                if(station==0){
                    REQUIRE(!p.right && p.platforms==1 && nb::ShitteBuffer< -20.*track.cars());
                    REQUIRE(std::abs(p.slabs[0]-nb::ShitteIsland)<.001);
                    for(int x=-75;x<=0;++x){
                        REQUIRE(std::abs(nb::shitteMain(x,0)-nb::ShitteIsland+4.84)<.001);
                        REQUIRE(std::abs(nb::shitteMain(x,1)-nb::ShitteSide-4.84)<.001);
                        REQUIRE(nb::shitteMain(x,0)-nb::shitteMain(x,1)>4.);
                        REQUIRE(nb::shitteGoods(x,0)>4. && nb::shitteGoods(x,1)-nb::shitteGoods(x,0)>4.);
                    }
                    REQUIRE(nb::shitteMain(475.,0)< -60.);
                    REQUIRE(nb::shitteGoods(187.5,1)==nb::shitteGoods(187.5,0));
                    REQUIRE(nb::shitteGoods(312.5,0)==0.);
                    REQUIRE(nb::underpass(nb::TokaidoUnder) && nb::underpass(nb::KeikyuUnder));
                    REQUIRE(!nb::underpass(nb::TokaidoUnder+25.) && !nb::underpass(nb::KeikyuUnder-25.));
                    REQUIRE(nb::AnzenWalk<3600.-70. && nb::AnzenWalk>3485.);
                    REQUIRE(nb::asanoSplit(2712.5)==0.);
                    for(int x=2930;x<=3010;++x){
                        REQUIRE(std::abs(nb::asanoMainUp(x)-9.68)<.001);
                        REQUIRE(nb::asanoSplit(x)-4.84-nb::anzenFreight(x,nb::asanoMainUp(x),0)>4.84);
                    }
                    for(int r=1;r<=2;++r)
                        REQUIRE(nb::anzenFreight(3600.,9.68,r)-nb::anzenFreight(3600.,9.68,r-1)>4.);
                    REQUIRE(nb::okawaBranch(4200.,4.)>nb::anzenFreight(4200.,4.,0)+10.);
                }
                if(station==2)REQUIRE(p.right && p.roads==4 && p.platforms==2 && p.faces==2);
                if(station==3)REQUIRE(nb::OdaCrossing>at+14. && nb::OdaCrossing<at+nb::OdaStagger-74.);
                if(station==4)REQUIRE(!p.right && p.roads==1 && p.platforms==1 && c->single(4000.));
                if(station==4){
                    REQUIRE(nb::yard(nb::YardStart,0)==0.);
                    REQUIRE(std::abs(nb::yard(nb::YardEnd,0)-nb::HamaSpacing-nb::hamakawasakiSiding(nb::YardEnd+nb::HamaDelta))<.001);
                    REQUIRE(nb::tsurumiFreight(nb::TsurumiHama)< -4.);
                    REQUIRE(nb::hamakawasakiSiding(nb::TsurumiHama)<nb::tsurumiFreight(nb::TsurumiHama)-4.);
                    for(int r=1;r<=4;++r){
                        REQUIRE(nb::yard(nb::fanStart(r),r)==nb::yard(nb::fanStart(r),r-1));
                        REQUIRE(nb::yard(nb::fanEnd(r),r)==nb::yard(nb::fanEnd(r),r-1));
                        REQUIRE(nb::yard(4350.,r-1)-nb::yard(4350.,r)>4.);
                    }
                    for(double x=nb::YardStart;x<=nb::YardEnd;x+=6.25){
                        for(int r=1;r<=4;++r)REQUIRE(nb::yard(x,r)<=nb::yard(x,r-1));
                        if(x<=4350.)REQUIRE(nb::yard(x,4)>nb::way(x,1)+3.4);
                        if(x<=nb::HamaStop+nb::BufferGap && x>=4030.)REQUIRE(nb::yard(x,0)< -12.);
                        if(x<nb::YardEnd)REQUIRE(std::abs(nb::yard(x+6.25,0)-nb::yard(x,0))<1.75);
                    }
                    REQUIRE(nb::tsurumiFreight(6400.)< -4. && nb::tsurumiFreight(6575.)==0.);
                    REQUIRE(nb::tsurumiFreight(nb::OgimachiStop)>10.);
                }
                if(station==0)for(int x=675;x<=4100;++x){
                    REQUIRE(std::abs(rail::industrial::way(x,1)-rail::industrial::way(x,0)-4.32)<.001);
                    REQUIRE(std::abs(track.opposite(x+1.)-track.opposite(x))<.16);
                    if(x>2420 && x<3375)REQUIRE(rail::industrial::way(x,0)==0.);
                }
            }
            if(stopId=="sk_nakameguro" || stopId=="tq_nakameguro"){
                REQUIRE(track.hibiyaPlatforms(station) && p.roads==4 && p.platforms==2 && p.other==3);
                for(int side:{-1,1})for(int x=-220;x<=210;x+=5){
                    float lateral=0.f;
                    REQUIRE(!rail::besideDeck(c->key,track.local(at+x),side,lateral));
                }
            }
            if(stopId=="sk_meijijingumae" || stopId=="cy_meijijingumae")
                REQUIRE(std::string_view(c->stops[station].name)=="明治神宮前＜原宿＞");
            if(w.route==ex::Route::ShonanOgawa || w.route==ex::Route::EbinaOgawa){
                if(stopId=="sk_shinyokohama")REQUIRE(p.roads==3 && p.platforms==2);
                if(stopId=="sk_hiyoshi")REQUIRE(p.roads==4 && p.platforms==2);
                auto boundary=[&](const char* id,const char* before,const char* after){
                    if(stopId!=id)return true;
                    return std::string_view(ex::lineAt(w.route,at-.01))==before &&
                        std::string_view(ex::lineAt(w.route,at))==after;
                };
                REQUIRE(boundary("sk_shinyokohama","相鉄・東急直通線","東急新横浜線"));
                REQUIRE(boundary("sk_hiyoshi","東急新横浜線","東急東横線"));
                REQUIRE(boundary("sk_shibuya","東急東横線","東京メトロ副都心線"));
                REQUIRE(boundary("sk_wakoshi","東京メトロ副都心線","東武東上線"));
            }
            if(track.jrKosugi(station)){
                for(int dx=-296;dx<=15;dx++)REQUIRE(std::abs(track.opposite(at+dx)-10.34)<.002);
            }
            if(station==0 && ex::sotokyu(w.route)){
                REQUIRE(alignment.ebinaThrough()==(stopId=="sk_ebina"));
                if(alignment.ebinaThrough())for(int dx=-200;dx<350;++dx){
                    REQUIRE(alignment.ebinaSceneM(dx)==dx);
                    REQUIRE(alignment.yardTrack(dx,0)<-9.);
                    REQUIRE(alignment.yardTrack(dx,4)<alignment.yardTrack(dx,3)-4.);
                    REQUIRE(alignment.yardTrack(dx,6)<alignment.yardTrack(dx,4)-8.);
                }
            }
            if(track.mmStation(station) || stopId=="tq_shibuya"){
                for(int m=-160;m<=0;m+=10)REQUIRE(alignment.regionalCovered(at+m));
            }
            if(stopId=="tq_shintakashima")REQUIRE(p.platforms==2 && p.roads==2 && !p.right);
            if(stopId=="tq_nakameguro" || stopId=="tq_shibuya")REQUIRE(p.platforms==2 && p.roads==4);
            // The Shonan trial places the Yamanote pair independently of CityLanes.
            const bool yamanotePair=ex::shonanTrialRoute(w.route) &&
                (track.lane(at,false,1)>.99 || track.lane(at,true,1)>.99);
            if(yamanotePair){
                const auto own=Track::platform(track.pattern(station),station);
                REQUIRE(p.platforms==own.platforms+1 && p.roads==own.roads+2);
                REQUIRE(p.faces==own.faces+2 && p.ownFaces==own.faces);
            }
            const bool beside=ex::laned(w.route) || ofuna || yamanotePair || track.motosumiyoshi(station);
            if(p.platforms<1 || p.platforms>(beside?6:2) || p.faces<p.platforms || p.faces>(beside?12:4) || p.ownFaces>4)std::cerr<<c->key<<" "<<c->stops[station].id<<" layout "<<p.platforms<<" platforms "<<p.faces<<" faces "<<p.ownFaces<<" own"<<std::endl;
            REQUIRE(p.platforms>=1 && p.platforms<=(beside?6:2) && p.faces>=p.platforms && p.faces<=(beside?12:4) && p.ownFaces<=4);
            REQUIRE(p.roads>=1 && p.roads<=(beside?12:4) && p.other<p.roads);
            REQUIRE(std::abs(track.opposite(at)-p.tracks[p.other])<.001);
            REQUIRE(p.right==alignment.rightAtStop(at));
            int near=0;
            for(int f=0;f<p.faces;++f)if(p.serves(f))++near;
            if(track.outsideLoops(station)){
                REQUIRE(p.roads==4 && p.platforms==2 && p.faces==2);
                REQUIRE(near==(c->stops[station].arrive<0?0:1));
            }else REQUIRE(near==((track.toyokoBypass(station) || track.chuoAdjacent(station))?0:1));
            for(int a=0;a<p.platforms;++a)for(int j=0;j<p.roads;++j)
                REQUIRE(std::abs(p.tracks[j]-p.slabs[a])>4.839);
            for(int j=1;j<p.other;++j)REQUIRE(track.hasSiding(at,j) && std::abs(track.siding(at,j)-p.tracks[j])<.001);
            REQUIRE(!track.hasSiding(at,p.other));
            if(track.pattern(station)==Track::FencedTwin)REQUIRE(p.faces==2 && p.right);
            // One JR station at Musashi-Kosugi, whichever line the train is on.
            if(std::string_view(c->stops[station].id)=="sk_musashikosugi" && (ex::sotokyuJr(w.route) || ex::freight(w.route))){
                const auto up=Track::platform(Track::FencedTwin,0);
                REQUIRE(p.platforms==2 && p.faces==2 && p.tracks[1]==up.tracks[1] && p.right!=ex::freight(w.route));
                if(!p.right)for(int a=0;a<2;++a)REQUIRE(std::abs(up.tracks[1]-p.slabs[a]-up.slabs[1-a])<.001);
            }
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
        if(w.route==ex::Route::UnoUp){
            // One line seen from the other end: a half turn, nothing else.
            const auto other=std::find_if(pack->services.begin(),pack->services.end(),[](const auto& s){return s.id=="svc_b3_un_uno_113";});
            data::ResolvedPath sheet;sheet.id=other->pathId;
            rail::BranchTerrain far;far.load(sheet);
            const auto& near=alignment.Branch;
            for(double x=0.;x<=32800.;x+=12.5){
                const double y=32800.-x;
                REQUIRE(std::abs((near.level(x)-near.level(0.))-(far.level(y)-far.level(32800.)))<1e-6);
                REQUIRE(std::abs((near.heading(x)-near.heading(0.))-(far.heading(y)-far.heading(32800.)))<1e-6);
                REQUIRE(std::abs(near.relief(x,-1.)-far.relief(y,1.))<1e-6 && near.info->single(x+.01)==far.info->single(y-.01));
                REQUIRE(rail::cover("uo").centre(x+6.)==rail::cover("un").centre(y-6.));
                REQUIRE(rail::cover("uo").side(x+6.,1)==rail::cover("un").side(y-6.,-1));
            }
            for(int i=0;i<15;++i)REQUIRE(std::string(near.info->stops[i].id)==far.info->stops[14-i].id && near.info->stops[i].m==32800-far.info->stops[14-i].m &&
                near.station(i).roads==far.station(14-i).roads && near.board(i)==far.board(14-i));
        }
        if(w.route==ex::Route::AsamaUp){
            const auto other=std::find_if(pack->services.begin(),pack->services.end(),[](const auto& s){return s.id=="svc_b3_st_naoetsu_189";});
            data::ResolvedPath sheet;sheet.id=other->pathId;
            rail::BranchTerrain far;far.load(sheet);
            const auto& near=alignment.Branch;
            const double L=ex::AsamaLength;
            for(double x=0.;x<=L;x+=12.5){
                const double y=L-x;
                REQUIRE(std::abs((near.level(x)-near.level(0.))-(far.level(y)-far.level(L)))<1e-6);
                REQUIRE(std::abs((near.heading(x)-near.heading(0.))-(far.heading(y)-far.heading(L)))<1e-6);
                REQUIRE(std::abs(near.relief(x,-1.)-far.relief(y,1.))<1e-6);
                REQUIRE(rail::cover("sd").centre(x+6.)==rail::cover("st").centre(y-6.));
                REQUIRE(rail::cover("sd").side(x+6.,1)==rail::cover("st").side(y-6.,-1));
                REQUIRE(rail::ground::gorge(near,x)==rail::ground::gorge(far,y) && rail::ground::newUsui(near,x)==rail::ground::newUsui(far,y));
                float a=0.f,b=0.f;
                REQUIRE(rail::besideDeck("sd",x,1,a)==rail::besideDeck("st",y,-1,b) && a==-b);
            }
            for(int i=0;i<32;++i)REQUIRE(std::string(near.info->stops[i].id)==far.info->stops[31-i].id && near.info->stops[i].m==142800-far.info->stops[31-i].m &&
                near.board(i)==far.board(31-i) && near.station(i).roads==far.station(31-i).roads);
            // 552 m down to Yokokawa, never faster than the slow order.
            REQUIRE(near.level(0.)-near.level(11700.)>540.);
            using ex::leadEngines;const auto R=ex::Route::AsamaUp;
            REQUIRE(leadEngines(R,0.,0,900.).coupled && leadEngines(R,6000.,0,-1.).coupled && leadEngines(R,6000.,0,900.).coupled);
            REQUIRE(leadEngines(R,11700.,1,44.).coupled && leadEngines(R,11695.,0,-1.).coupled);
            const auto gone=leadEngines(R,11700.,1,75.);
            REQUIRE(gone.here && !gone.coupled && gone.ahead>100. && gone.ahead<200.);
            REQUIRE(!leadEngines(R,11700.,1,290.).here && !leadEngines(R,11710.,1,-1.).here && !leadEngines(R,20000.,1,5.).here);
            REQUIRE(!leadEngines(ex::Route::Usui,29700.,7,5.).here && !ex::banked(R,5000.));
            REQUIRE(near.info->limits[0].m==0 && near.info->limits[0].kmh==40 && near.info->limits[1].m==11700);
        }
        if(w.route==ex::Route::Uno)REQUIRE(alignment.Branch.pattern(3)==Track::Opposed && alignment.Branch.pattern(12)==Track::Opposed);
        if(w.route==ex::Route::TokaidoKansai) {
            // Four roads all the way from Kusatsu to Nishi-Akashi, past every
            // station, and none of them closer than 3.99 m.
            const auto& four=alignment.Branch;
            for(double x=46010.;x<=166090.;x+=5.){
                REQUIRE(four.hasSiding(x,1) && four.hasSiding(x,2));
                REQUIRE(four.siding(x,1)>=3.99 && four.siding(x,2)-four.siding(x,1)>=3.99 && four.opposite(x)-four.siding(x,2)>=3.99);
            }
        }
        if(w.route==ex::Route::EbinaOgawa || w.route==ex::Route::ShonanOgawa) {
            // The junction has a short daylight opening after Hazawa. Neither
            // Shin-Yokohama nor Shibuya, where two bores meet, sees the sky.
            double from=-1,to=-1,shibuya=-1;
            for(int i=0;i<c->count;++i){
                const std::string id=c->stops[i].id;
                if(id=="sk_hazawa")from=alignment.Branch.mark(i);
                if(id=="sk_shinyokohama")to=alignment.Branch.mark(i);
                if(id=="sk_shibuya")shibuya=alignment.Branch.mark(i);
            }
            REQUIRE(from>0 && to>from && shibuya>to);
            // Four roads, never closer than 3.4 m, once clear of Hiyoshi.
            const auto& four=alignment.Branch;
            const double hiyoshi=to+5800.;
            for(double x=hiyoshi+310.;x<hiyoshi+5240.;x+=5.){
                REQUIRE(four.hasSiding(x,1) && four.hasSiding(x,2));
                REQUIRE(four.siding(x,1)>=3.99 && four.siding(x,2)-four.siding(x,1)>=3.99 && four.opposite(x)-four.siding(x,2)>=3.99);
            }
            REQUIRE(four.quad(hiyoshi)==0. && four.quad(hiyoshi+5500.)==0.);
            // Hazawa's own platforms are roofed over as well.
            for(double x=from-1860.;x<=to+400.;x+=1.)
                REQUIRE(alignment.regionalCovered(x)==(x<from+63. || x>=from+147.));
            REQUIRE(alignment.coverDepth(from)==1. && alignment.coverDepth(to)==1.);
            for(double x=shibuya-200.;x<=shibuya+200.;x+=1.)REQUIRE(alignment.coverDepth(x)==1.);
        }
        for(int j=0;j<c->length();j+=25) {
            const double x=c->offset()+j;
            const auto a=alignment.at(x),b=alignment.at(x+25);
            const double span=(b.p-a.p).length();
            REQUIRE(span>24.8 && span<25.01);
            REQUIRE(std::abs(alignment.Branch.level(x+25)-alignment.Branch.level(x))<=(ex::shinetsuLine(w.route)?1.71:ex::sotokyu(w.route)?.91:.702));
            REQUIRE(std::abs(alignment.Branch.heading(x+25)-alignment.Branch.heading(x))<6.01);
            REQUIRE(std::isfinite(alignment.carPitch(x)) && std::abs(alignment.carPitch(x))<4.1);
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
            REQUIRE((meet.cars()>=2 || meet.route==ex::Route::JohokuLine) && meet.cars()<=(ex::goods(meet.model)?21:11));
            if(meet.route==ex::Route::Abiko)REQUIRE(meet.cars()==3 && meet.length()==60. && meet.part(1)==ex::Passing::Middle);
            REQUIRE(meet.part(0)==ex::Passing::Front && (meet.cars()==1 || meet.part(meet.cars()-1)==ex::Passing::Tail));
            if(meet.m600()){
                REQUIRE(meet.cars()==10 && meet.length()==200.);
                const int inner=meet.route==ex::Route::OdakyuUp?5:3;
                int raised=0;
                for(int k=0;k<10;++k){
                    const auto body=meet.opposingM600(k);
                    const bool cabPair=k==inner || k==inner+1;
                    REQUIRE(body.joint==cabPair && (meet.part(k)==ex::Passing::Idle)==cabPair);
                    REQUIRE(meet.part(k,true)!=ex::Passing::Idle);
                    if(cabPair)REQUIRE(body.reverse==(k==inner) && !body.collector);
                    if(meet.part(k)==ex::Passing::Power)++raised;
                }
                REQUIRE(raised==3);
            }
            if(const auto* v=ex::visitor(meet.model)){
                REQUIRE(ex::visiting(w.route) && !meet.loop() && meet.cars()==v->cars && meet.length()==20.*v->cars);
                int pans=0;for(int i=0;i<meet.cars();++i)pans+=meet.part(i)==ex::Passing::Power;
                REQUIRE(pans==3 && std::string(meet.maker())=="RSO_");
            }else if(const auto* g=ex::goods(meet.model)){
                ++goods;
                REQUIRE(!meet.loop() && meet.cars()==1+g->wagons && std::abs(meet.length()-g->engineM-g->wagons*g->wagonM)<1.e-6);
                REQUIRE(std::string(meet.mesh())==g->engine && std::string(meet.mesh(ex::Passing::Tail))==g->wagon && !*meet.board() && !ex::visitor(meet.model));
                // Clear of every other train of the line, which is drawn from the same pool.
                for(const auto& other:ex::Traffic)if(&other!=&meet && other.route==meet.route)
                    REQUIRE(std::abs(other.at(line)-center)>1000.);
            }else if(meet.model>=ex::StockCount){
                REQUIRE(w.route==ex::Route::Gotemba && meet.loop());
                REQUIRE(meet.cars()==(meet.model==ex::MSE?6:7));
                REQUIRE(std::abs(meet.length()-(meet.model==ex::MSE?120.22:142.30))<.001);
                if(meet.model==ex::RSE)REQUIRE(meet.part(3)==ex::Passing::DoubleDeck && meet.part(4)==ex::Passing::DoubleDeck);
                ++expressCount;
            }
            if(center<path.cumulativeM[train.calls.front().vertex])continue;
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
            const int rake=ex::stockCars(w.model); // nine and five coupled
            REQUIRE(int(cars.size())==rake && cars.front().nose==0.f);
            REQUIRE(!cars.front().layout.reverse && (cars.size()==1 || cars.back().layout.reverse));
            // The double-deck pair of the E231 and E233 is 20.5 m over couplers.
            const bool deckers=game::tokaidoGreen(w.model);
            if(type.series==data::TrainSeries::Series285){
                REQUIRE(rake==7 && type.doors==1 && std::abs(cars.back().tail+149.84)<.001);
                for(int n=0;n<7;++n){
                    const double pitch=(n==0 || n==6)?21.67:21.30;
                    const auto& g=cars[n].layout.geometry();
                    REQUIRE(std::abs(g.pitch-pitch)<.0001 && std::abs(ex::carPitch(type,n)-pitch)<.0001);
                    REQUIRE(std::abs(physical[n].lengthM-pitch)<.0001);
                    REQUIRE(g.portals==1 && game::singleLeaf(g));
                    REQUIRE(std::abs(g.doors[0]-(n==0 || n==6?-6.2:-7.9)*pitch/20.)<.0001);
                }
            }else REQUIRE(std::abs(cars.back().tail+rake*type.pitch+(deckers?1.:0.))<.001);
            // Cars 4 and 5 from the front of the Tokaido 113 and 211 are Green cars with
            // one narrow door at each end; every other car keeps the class's.
            const bool greens=deckers || type.series==data::TrainSeries::Series113_Shonan || type.series==data::TrainSeries::Series211_3000;
            int collectors=0,openings=0;
            for(size_t i=0;i<cars.size();++i) {
                // Down trains: the leading car is car 1 at the Atami end.
                const int unit=int(i)+1;
                const bool green=greens && (unit==4 || unit==5);
                const auto& car=cars[i];
                const auto& info=car.layout.geometry();
                // The up "Shonan" couples five 2500s ahead of nine 2000s.
                const bool shonan=type.series==data::TrainSeries::SeriesE257_2500;
                const auto own=shonan && i>=size_t(type.cars)?data::TrainSeries::SeriesE257_2000:type.series;
                if(shonan){REQUIRE(car.layout.branch==ex::stock(own) && (info.portals==2 || info.portals==1));openings+=info.portals;continue;}
                REQUIRE(car.layout.branch==w.model && (info.portals==(green?2:type.doors) || (info.portals==1 && single(type.series,i>0 && i+1<cars.size()))));
                openings+=info.portals;
                REQUIRE(car.layout.kind==((i==0||i+1==cars.size())?game::CarKind::Front:!green?game::CarKind::Coach:unit==4?game::CarKind::Green4:game::CarKind::Green5));
                if(deckers && green)REQUIRE(car.layout.reverse && car.layout.twoDecks() && info.pitch==20.5f);
                if(car.layout.collector)collectors|=1<<(physical[i].unitNumber-1);
                for(int d=0;d<info.portals;++d) {
                    REQUIRE(car.door(d)>car.tail+1. && car.door(d)<car.nose-1.);
                    if(d)REQUIRE(std::abs(car.door(d)-car.door(d-1))>3.0);
                }
            }
            const bool coupled=type.series==data::TrainSeries::SeriesE257_2500;
            if(!coupled)REQUIRE(collectors==type.pantographs);
            auto gates=game::doors::plan(physical,false,true,size_t(type.cars));
            if(!coupled)REQUIRE(openings==type.doors*type.cars-(greens?2*(type.doors-2):0)-(single(type.series,true)?type.cars-2:0)-(single(type.series,false)?2:0));
            REQUIRE(gates.served==openings);
            REQUIRE(int(gates.bays.size())==(type.series==data::TrainSeries::Series113_Okayama?4*type.cars:openings));
        }
        if(w.route==ex::Route::Negishi)REQUIRE(d.end=="横浜" && d.end!=w.destination);
        double m=0;
        for(const auto& b:train.speedBands){
            REQUIRE(b.startM==m && b.endM>b.startM && b.limitMps>0. && b.limitMps<=(ex::tokaido(w.route) || ex::city(w.route)?130.:120.)/3.6);
            m=b.endM;
        }
        REQUIRE(m==path.totalLengthM);
        for(const auto& call:train.calls)REQUIRE(path.vertexNodeIds[call.vertex]==call.nodeId);
        std::cout<<slot<<" "<<d.serviceId<<" "<<d.origin<<" to "<<d.end<<" "<<w.destination<<" "<<s.carCount<<" cars "<<d.stops<<" calls "<<m<<" m"<<std::endl;
        if(shortRun)continue;
        if((slot-ex::First)%share!=turn){++left;continue;}
        REQUIRE(run->setAutomatic(true));
        size_t previous=0;
        double furthest=0.,backed=0.;bool storedBacking=false; // Nihongi
        while(s.phase!=sim::RunPhase::Completed){
            if(s.phase==sim::RunPhase::Failed || s.tick>1200000 || !run->advance(4./60.,{})){
                std::cerr<<"Stopped "<<d.serviceId<<" phase "<<int(s.phase)<<" tick "<<s.tick<<" at "<<s.pathM<<" calls "<<s.callIndex<<std::endl;
                return 1;
            }
            furthest=std::max(furthest,s.pathM);backed=std::max(backed,furthest-s.pathM);
            if(sim.backingOut() && !storedBacking && backed>100.){
                storedBacking=true;
                const auto half=game::RunSession::open(pack,hash,d.serviceId,run->save(),false);
                REQUIRE(half && half->state().backingOut() && half->state().currentSnapshot().pathM==s.pathM);
                REQUIRE(s.speedMps<=6.9 && s.speedMps>3.);
            }
            if(previous!=s.callIndex){
                REQUIRE(s.callIndex==++previous);
                REQUIRE(s.displayPathM==path.cumulativeM[train.calls[previous].vertex]);
            }
        }
        const bool switchback=w.route==ex::Route::Myoko;
        REQUIRE(storedBacking==switchback && (switchback?std::abs(backed-430.)<4.:backed<.001));
        REQUIRE(s.callIndex+1==train.calls.size());
        REQUIRE(s.carCount==ex::stockCars(w.model));
        REQUIRE(sim.stopRecords().size()==train.calls.size()-1);
        if(east){
            const bool rapid=std::string_view(w.pattern)=="rapid";
            ++(w.route==ex::Route::TozaiThrough?tsudanuma:katsutadai);
            rapids+=rapid;
            auto& track=alignment.Branch;
            track.info=ex::tozaiTrack(track.info,train.id);
            REQUIRE(track.info->stops==ex::stopsFor(w,*c));
            int stations=0,served=0;
            for(int i=0;i<c->count;++i){
                const auto& stop=track.info->stops[i];
                const auto at=track.mark(i);
                if(at<25200 || at>40200)continue;
                ++stations;
                const bool call=!rapid || at==25200 || at==32200 || at==40200;
                const auto& records=sim.stopRecords();
                const auto it=std::find_if(records.begin(),records.end(),[&](const auto& rec){return rec.nodeId==stop.id;});
                REQUIRE((stop.arrive>=0)==call && (it!=records.end())==call);
                if(call){
                    ++served;
                    REQUIRE(std::abs(it->errorM)<=sim::kStopToleranceM);
                    REQUIRE(alignment.rightAtStop(at+it->errorM)==(at==26400 || at==36200 || at==40200));
                }
                if(track.outsideLoops(i)){
                    for(double x=at-190.;x<=at-10.;x+=6.25)
                        for(double axle:{x-6.9,x+6.9})REQUIRE(track.returnRoad(axle)==(rapid?4.:12.));
                }
                std::cout<<"EAST\t"<<slot<<"\t"<<d.serviceId<<"\t"<<(rapid?"快速":"各停")<<"\t"
                         <<stop.name<<"\t"<<at<<"\t"<<(call?(alignment.rightAtStop(at)?"右":"左"):"通過")
                         <<"\t"<<(call?std::to_string(it->errorM):"-")<<"\t"<<track.returnRoad(at)<<"\n";
            }
            REQUIRE(stations==10 && served==(rapid?3:10));
        }
        const auto saved=run->save();
        auto resumed=game::RunSession::open(pack,hash,d.serviceId,saved,false);
        REQUIRE(resumed && resumed->state().currentSnapshot().tick==s.tick);
        REQUIRE(resumed->state().currentSnapshot().pathM==s.pathM);
        std::cout<<"completed "<<s.tick<<" ticks, "<<sim.stopRecords().size()<<" stops and restored save"<<std::endl;
        ++passed;
    }
    if(eastOnly){
        REQUIRE(tsudanuma==4 && katsutadai==5 && rapids==4 && passed==9);
        std::cout<<"PASS Tozai 9 full journeys, 90 station checks"<<std::endl;
        return 0;
    }
    REQUIRE(shortRun || passed+left==ex::Count);
    // Two trains at most run on these branches, so four classes never pass another run.
    // The E257-2500 only runs coupled ahead of a nine-car set, which no passing train is drawn as.
    for(auto s:{data::TrainSeries::Series103_Tsurumi,data::TrainSeries::Series205_1100,data::TrainSeries::Series101_Nambu,data::TrainSeries::Series205_1000,data::TrainSeries::SeriesE257_2500}){
        REQUIRE(!seenModels.count(ex::stock(s)));seenModels.insert(ex::stock(s));
    }
    // A trial-only class is covered by the new full-drive test.
    const int keiyo=ex::stock(data::TrainSeries::SeriesE233_5000);
    REQUIRE(keiyo>=0 && std::any_of(std::begin(ex::Trials),std::end(ex::Trials),[&](const auto& w){return w.model==keiyo;}));
    seenModels.insert(keiyo);
    for(int i=keiyo+1;i<ex::StockCount;++i){
        REQUIRE(std::any_of(std::begin(ex::Trials),std::end(ex::Trials),[i](const auto& w){return w.model==i;}));
        seenModels.insert(i);
    }
    for(int i=0;i<ex::StockCount;++i)if(!seenModels.count(i))std::cerr<<"unused "<<ex::Drivers[i].name<<std::endl;
    REQUIRE(seenModels.size()==ex::StockCount+2+std::size(ex::Visitors)+std::size(ex::Freights));
    std::cout<<"PASS "<<opponents<<" scheduled encounters ("<<goods<<" goods trains) and 12 appearances"<<std::endl;
    std::cout<<"PASS "<<picks.size()<<" options "<<passed<<" full journeys"<<std::endl;
}
