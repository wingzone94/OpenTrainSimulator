#include "DepartureBoard.h"
#include "ConsistDatums.h"
#include "Crowd.h"
#include "Data/OTDataValidator.h"
#include "RouteRestrictions.h"
#include "KosugiDistance.h"
#include "Transfers.h"
#include "Data/OTDigest.h"
#include "RunSession.h"
#include "GroundLevel.h"
#include "BranchTerrain.h"
#include "Alignment.h"
#include "KanagawaTraffic.h"
#include "RiverSpan.h"
#include "SceneryAudit.h"
#include <iomanip>
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
using namespace ot;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<std::endl;return 1;} } while(false)
int main(int argc,char** argv){
    const bool drive=argc>1 && std::string(argv[1])=="drive";
    const bool scenery=argc>1 && std::string(argv[1])=="scenery";
    const bool layout=scenery || (argc>1 && std::string(argv[1])=="layout");
    const bool hondaOnly=argc>1 && std::string(argv[1])=="honda";
    const bool trials=hondaOnly || drive || layout || (argc>1 && std::string(argv[1])=="trials");
    namespace ex=game::expansion;
    if(trials){
        for(int x=-350;x<=125;++x){
            CHECK(std::abs(rail::road2(x)-rail::kurihamaYard(x,1)-4.4)<1.e-6);
            if(x<=50)CHECK(std::abs(rail::kurihamaYard(x,1)-rail::kurihamaYard(x,2)-4.4)<1.e-6);
        }
        // Original unit numbers survive reversing and joining. A fixed
        // ten-car set does not have a spare on its ninth car.
        for(int size:{10,6,4})for(bool back:{false,true})for(int i=0;i<size;++i){
            data::PhysicalCar car{};
            car.series=data::TrainSeries::SeriesE233_5000;
            car.unitCars=size;car.reversed=back;car.unitNumber=back?i+1:size-i;
            const auto body=game::carLayout(car);
            const int no=car.unitNumber+(size==4?6:0);
            CHECK(body.collector==(no==3 || no==5 || no==9));
            CHECK(body.reserve==(no==5 || (size==4 && no==9)));
            CHECK((body.kind==game::CarKind::Front)==(i==0 || i==size-1));
        }
        // Pilot legs describe the open line. Verify the station layout
        // independently in both directions, including through services.
        static_assert(std::size(ex::Pilots)%2==0,"Unpaired pilot path");
        for(size_t n=0;n<std::size(ex::Pilots);n+=2){
            rail::BranchTrack a,b;
            a.info=&ex::Pilots[n];
            b.info=&ex::Pilots[n+1];
            CHECK(a.info->count==b.info->count);
            for(int i=0;i<a.info->count;++i){
                const int j=b.info->count-1-i;
                const std::string_view name=a.info->stops[i].name;
                CHECK(name==b.info->stops[j].name);
                const auto p=a.station(i),q=b.station(j);
                CHECK(p.roads==q.roads && p.platforms==q.platforms);
                if(p.roads==1)CHECK(p.right!=q.right);
                if(name=="岐阜")CHECK(p.roads==6 && p.platforms==3);
                if(name=="亀山" || name=="六日町")CHECK(p.roads==5 && p.platforms==3);
                if(name=="大網")CHECK(p.roads==4 && p.platforms==3);
                if(name=="東所沢" || name=="新浦安")CHECK(p.roads==4 && p.platforms==2);
                if(name=="加茂" || name=="犀潟" || name=="南小谷" || name=="高山")
                    CHECK(p.roads==3 && p.platforms==2);
                if(name=="まつだい" || name=="根知" || name=="虫川大杉")
                    CHECK(p.roads==2 && p.platforms==2);
                if(name=="十日町" || name=="求名")CHECK(p.roads==2 && p.platforms==1);
            }
        }
    }
    game::DepartureBoard board;
    if(scenery)std::cout<<"path\tservice\tsamples\tbranch\twater\trise_m\tpeak_m\trim_before\trim_after\trim_max_m\tdeck_joins\told_steps\tnew_max_rise_m\n";
    else if(layout)std::cout<<"slot\tpath\tservice\tindex\tstation_id\tstation\tstop\tmetres\tref_m\tgeometry\troads\tplatforms\topening\tvalid_face\topposite_m\tmin_axis_gap\tmax_step\tmax_lateral_step\tsamples\n";
    std::set<std::string> paths,services;
    std::set<int> slots;
    size_t withTransfers=0,calls=0;
    for(bool slice:{false,true}){
        std::ifstream f(std::string(OT_REPO_ROOT)+(slice?"/Data/Slice/kurihama_zushi_slice.json":"/Data/Routes/yokosuka_local.json"));
        std::ostringstream raw;raw<<f.rdbuf();
        auto dataPack=std::make_shared<data::ScenarioBundle>();
        auto& pack=*dataPack;
        std::vector<data::Diagnostic> errors;
        CHECK(f && data::loadScenarioBundleFromJson(raw.str(),pack,errors));
        if(!slice){
            CHECK(game::appendTokyo(pack)&&game::appendChiba(pack)&&game::appendDown(pack));
            CHECK(game::sotetsu::append(pack)&&game::hapi::append(pack)&&game::tokyu::append(pack));
            CHECK(game::expansion::append(pack)&&game::extendKosugi(pack));
            if(trials)CHECK(ex::appendTrials(pack));
        }
        for(auto& trip:pack.services)CHECK(game::applyRestrictions(pack,trip));
        CHECK(data::validateScenarioBundle(pack).ok);
        CHECK(board.read(pack,slice));
        auto hash=data::sha256Hex(raw.str()+"/trial");
        for(const auto& t:pack.services){
            CHECK(services.insert(t.id).second);
            paths.insert(t.pathId);
            const auto row=std::find_if(board.services.begin(),board.services.end(),[&](const auto& x){return x.serviceId==t.id;});
            CHECK(row!=board.services.end() && slots.insert(row->slot).second);
            const auto& d=*row;
            CHECK(game::crowdOf(d)>=5 && game::crowdOf(d)<=180);
            const auto group=game::DepartureBoard::routeOf(d);
            int changes=0;
            CHECK(t.calls.size()==d.calls.size() && t.calls.size()>=2);
            for(size_t i=1;i<t.calls.size();++i){
                const auto& c=t.calls[i];
                CHECK(c.vertex>t.calls[i-1].vertex && c.arrS>=t.calls[i-1].depS);
                if(game::connections(c.nodeId,t.calls.back().nodeId,t.id).count)++changes;
            }
            if(d.slot>ex::Last){
                const auto* w=ex::atSlot(d.slot);
                const auto* c=ex::pathInfo(t.pathId);
                CHECK(w && c && ex::pilot(w->route) && c==ex::serviceInfo(t.id) && c==ex::get(w->route));
                using Board=game::DepartureBoard;
                CHECK(d.end==w->destination);
                if(w->route>=ex::Route::PilotZE && w->route<=ex::Route::PilotZR){
                    const auto r=w->route;
                    const bool yamatoji=r==ex::Route::PilotZI || r==ex::Route::PilotZJ ||
                        r==ex::Route::PilotZN || r>=ex::Route::PilotZO;
                    CHECK(group==(yamatoji?Board::YamatojiJr:Board::TrialGroup2));
                    const std::string_view title=yamatoji?"大和路線（関西本線）":"関西本線";
                    CHECK(title==Board::info[group].name && title==d.corridor());
                    CHECK(std::string_view(d.kind()).find("試走・")==std::string_view::npos);
                    CHECK(ex::lineAt(r,0.) && title==ex::lineAt(r,0.));
                    if(r==ex::Route::PilotZM || r==ex::Route::PilotZN){
                        const bool toNara=r==ex::Route::PilotZM;
                        const char* const stops[]={"名古屋","桑名","四日市","亀山","柘植","伊賀上野","奈良"};
                        CHECK(d.calls.size()==std::size(stops));
                        for(size_t i=0;i<d.calls.size();++i)
                            CHECK(d.calls[i]==stops[toNara?i:std::size(stops)-1-i]);
                        CHECK(std::string_view(d.kind())=="急行かすが（復刻）" && t.formationId=="f_kiha75");
                        const double kamo=ex::stopAt(c->stops,c->count,"rc4_zg_1285");
                        CHECK(kamo>0. && kamo<c->length());
                        CHECK(title==ex::lineAt(r,kamo-.01));
                        CHECK(std::string_view(ex::lineAt(r,kamo))==(toNara?"大和路線（関西本線）":"関西本線"));
                    }
                    for(int j=0;j+1<c->count;++j){
                        const double at=c->stops[j].m;
                        const std::string_view section=ex::pilotLeg(r,at).section;
                        CHECK(section=="ka" || section=="kb" || section=="kc");
                        CHECK(std::string_view(ex::lineAt(r,at))==(section=="kc"?"大和路線（関西本線）":"関西本線"));
                        const auto id=std::string(c->key)+"_leg_"+std::to_string(j);
                        const auto edge=std::find_if(pack.edges.begin(),pack.edges.end(),[&](const auto& e){return e.id==id;});
                        CHECK(edge!=pack.edges.end() && edge->operatorIds.size()==1);
                        CHECK(edge->operatorIds.front()==(section=="ka"?"jr_central":"jr_west"));
                    }
                }else CHECK(group>=Board::TrialGroup0);
                const bool portion=w->route>=ex::Route::PilotZ0 && w->route<=ex::Route::PilotZ3;
                CHECK(w->model>=0 && d.cars==(w->route==ex::Route::PilotZ1?6:w->route==ex::Route::PilotZ3?4:ex::stockCars(w->model)));
                CHECK(game::honda::active(t)==portion);
                auto run=game::RunSession::start(dataPack,hash,d.serviceId,"regional");
                CHECK(run && run->setAutomatic(true));
                const auto& sim=run->state();
                const auto& path=sim.resolvedPath();
                const auto& state=sim.currentSnapshot();
                rail::BranchTerrain terrain;
                terrain.load(path);
                CHECK(terrain.profile && terrain.profile->size==c->length()/25+1);
                CHECK(path.totalLengthM==c->length() && d.cars<=terrain.cars());
                for(int i=0;i<c->count;++i){
                    CHECK(c->stops[i].m==path.cumulativeM[i] && c->stops[i].id==path.vertexNodeIds[i]);
                    CHECK(std::isfinite(terrain.heading(path.cumulativeM[i])));
                    const auto plan=terrain.station(i);
                    const double at=terrain.mark(i);
                    const std::string_view place=c->stops[i].name;
                    const bool kasai=place=="葛西臨海公園";
                    const bool jm=place=="西浦和";
                    const bool parallelJM=(w->route==ex::Route::PilotZA || w->route==ex::Route::PilotZB) &&
                        (place=="与野" || place=="さいたま新都心");
                    const bool bypass=parallelJM || ((kasai || jm) && c->stops[i].arrive<0);
                    const bool outer=((kasai || jm) && !bypass) || place=="蘇我" || place=="誉田" ||
                        parallelJM || place=="八王子" || place=="木津" ||
                        (place=="加茂" && (w->route==ex::Route::PilotZG || w->route==ex::Route::PilotZH)) ||
                        place=="新浦安" || place=="府中本町" || place=="豊田" ||
                        (place=="国立" && w->route==ex::Route::PilotZA) ||
                        (place=="海浜幕張" && (w->route==ex::Route::PilotZC || w->route==ex::Route::PilotZD));
                    CHECK(plan.other>=0 && plan.other<=5 && (plan.other==0)==(plan.roads==1));
                    CHECK((plan.other<plan.roads-1)==outer);
                    if(outer){
                        for(int j=plan.other+1;j<plan.roads;++j){
                            CHECK(std::abs(terrain.outsidePilotRoad(at,i,plan,j)-plan.tracks[j])<.001);
                            CHECK(plan.tracks[j]<0. || plan.tracks[j]>plan.tracks[plan.other]);
                        }
                    }
                    if(terrain.keiyoTokyo() && place=="東京"){
                        CHECK(plan.roads==4 && plan.platforms==2 && plan.faces==4);
                        CHECK(terrain.keiyoBuffer()==at+(i==0?-215.:15.));
                    }
                    if(place=="蘇我")CHECK(plan.roads==6 && plan.platforms==3 && plan.faces==6);
                    if(place=="南船橋" || place=="海浜幕張" || place=="西船橋")
                        CHECK(plan.roads==4 && plan.platforms==2 && plan.faces==4);
                    if(place=="三門")CHECK(plan.roads==1 && plan.platforms==1);
                    if(place=="大原" || place=="勝浦" || place=="上総一ノ宮")CHECK(plan.roads==3 && plan.platforms==2);
                    if(place=="新習志野")CHECK(plan.roads==4 && plan.platforms==3);
                    if(place=="誉田"){
                        CHECK(plan.right==terrain.keiyoInbound() && plan.other==1 && plan.tracks[2]<0. && plan.faces==3);
                    }
                    if(place=="千葉みなと" || place=="誉田")CHECK(plan.roads==3 && plan.platforms==2);
                    if(kasai || jm || place=="府中本町")CHECK(plan.roads==4 && plan.platforms==1 && plan.faces==2);
                    if(terrain.keiyoTokyo() && (place=="八丁堀" || place=="越中島" || place=="潮見" ||
                       place=="新木場" || place=="舞浜" || place=="二俣新町"))
                        CHECK(plan.roads==2 && plan.platforms==1 && plan.right);
                    for(int r=0;r<plan.roads;++r)
                        for(int a=0;a<plan.platforms;++a)CHECK(std::abs(plan.tracks[r]-plan.slabs[a])>4.839);
                    CHECK(std::abs(terrain.opposite(at)-plan.tracks[plan.other])<.01);
                    for(int k=1;k<plan.other;++k){
                        CHECK(terrain.hasSiding(at,k));
                        CHECK(std::abs(terrain.siding(at,k)-plan.tracks[k])<.01);
                    }
                    int faces=0;
                    for(int k=0;k<plan.faces;++k)if(plan.serves(k))++faces;
                    CHECK(faces==(bypass?0:1));
                    (void)terrain.board(i);
                }
                for(int m=0;m<c->length();m+=25){
                    CHECK(std::abs(terrain.heading(m+25)-terrain.heading(m))<=5.501);
                    CHECK(std::abs(terrain.level(m+25)-terrain.level(m))<=.626);
                    const auto& leg=ex::pilotLeg(w->route,m);
                    CHECK(leg.route==w->route && leg.start<=m && m<leg.end);
                    if(!leg.wired){
                        const auto type=ex::Drivers[w->model].series;
                        if(w->route==ex::Route::PilotQ8 || w->route==ex::Route::PilotQ9)
                            CHECK(type==data::TrainSeries::SeriesKiHa120 || type==data::TrainSeries::SeriesKiHa52);
                        else if(w->route==ex::Route::PilotZG || w->route==ex::Route::PilotZH)
                            CHECK(type==data::TrainSeries::SeriesKiHa120);
                        else if(w->route==ex::Route::PilotZM || w->route==ex::Route::PilotZN)
                            CHECK(type==data::TrainSeries::SeriesKiHa75);
                        else CHECK(type==data::TrainSeries::SeriesHC85);
                    }
                }
                if(w->route==ex::Route::PilotZA){
                    CHECK(d.origin=="八王子" && d.end=="大宮" && d.calls.size()==11);
                    CHECK(!terrain.station(5).right && terrain.station(10).other==3);
                    CHECK(terrain.base(23000.)==4.);
                    int covered=0;
                    terrain.tunnels([&](const rail::RegionBore& span){if(span.start<span.end && span.end<path.totalLengthM)++covered;});
                    CHECK(covered==3);
                }
                if(w->route>=ex::Route::PilotZ0 && w->route<=ex::Route::PilotZ3){
                    const int index=int(w->route)-int(ex::Route::PilotZ0);
                    const bool katsuura=index<2;
                    const bool up=(index%2)!=0;
                    const int count=katsuura?6:4;
                    CHECK(d.slot==323+index && state.carCount==size_t(up?count:10));
                    CHECK(t.events.size()==1 && t.events.front().kind==(up?data::EventKind::RhythmJoin:data::EventKind::Detach));
                    const size_t at=size_t(t.events.front().callIndex);
                    CHECK(at<t.calls.size() && t.calls[at].nodeId==game::honda::station);
                    const auto& paired=pack.services[size_t(d.slot-1+(katsuura?2:-2))];
                    const size_t other=size_t(paired.events.at(0).callIndex);
                    CHECK(paired.calls.at(other).nodeId==game::honda::station);
                    const auto gap=katsuura?game::honda::headway:-game::honda::headway;
                    if(up){
                        CHECK(paired.calls[other].arrS-t.calls[at].arrS==gap);
                        CHECK(paired.calls.size()-other==t.calls.size()-at);
                        for(size_t k=at;k<t.calls.size();++k)
                            CHECK(t.calls[k].depS==paired.calls[other+k-at].depS);
                    }else{
                        CHECK(at==other && t.calls[at].depS-paired.calls[other].depS==gap);
                        for(size_t k=0;k<=at;++k)CHECK(t.calls[k].arrS==paired.calls[k].arrS);
                    }
                    auto consistOK=[&](bool joined){
                        const auto& cars=sim.resolvedFormation().cars;
                        if(cars.size()!=size_t(joined?10:count) || sim.resolvedFormation().totalLengthM!=20.*cars.size())return false;
                        const auto bodies=game::renderConsist(cars);
                        for(size_t j=0;j<cars.size();++j){
                            const bool addon=joined?(up?j>=6:j<4):!katsuura;
                            if((cars[j].unitRole==data::UnitRole::Addon)!=addon || cars[j].reversed!=up)return false;
                            const int position=int(up?j+1:cars.size()-j)+(!joined && !katsuura?6:0);
                            if(bodies[j].layout.collector!=(position==3 || position==5 || position==9))return false;
                            if(bodies[j].layout.reserve!=(position==5 || position==9))return false;
                            const bool front=j==0 || (joined && j==(up?6u:4u));
                            const bool rear=j+1==cars.size() || (joined && j==(up?5u:3u));
                            if((bodies[j].layout.kind==game::CarKind::Front)!=(front||rear))return false;
                            if((front||rear) && bodies[j].layout.reverse!=rear)return false;
                        }
                        return true;
                    };
                    CHECK(consistOK(!up));
                    CHECK(std::string_view(d.kind())==(katsuura?"外房快速（旧土休日参考・架空）":"東金快速（旧土休日参考・架空）"));
                    std::vector<std::string> expected{"東京","八丁堀","新木場","舞浜","新浦安","南船橋","海浜幕張",
                        "検見川浜","稲毛海岸","千葉みなと","蘇我","鎌取","誉田","土気","大網"};
                    if(katsuura)expected.insert(expected.end(),{"茂原","上総一ノ宮","東浪見","太東","長者町","三門","大原","浪花","御宿","勝浦"});
                    else expected.insert(expected.end(),{"福俵","東金","求名","成東"});
                    if(index%2)std::reverse(expected.begin(),expected.end());
                    CHECK(d.calls==expected && d.origin==expected.front() && d.end==expected.back());
                    constexpr int duration[]={8665,8665,5904,5904};
                    // The source timetable includes spare time. RunningTime::fit
                    // can trim overlong legs after speed restrictions are applied.
                    CHECK(c->stops[c->count-1].arrive==duration[index]);
                    if(!up)CHECK(t.calls.front().depS==18*3600+6*60);
                    else if(katsuura)CHECK(t.calls.front().depS==w->minute*60);
                    for(size_t k=1;k<t.calls.size();++k){
                        const auto& prev=t.calls[k-1];
                        const auto& call=t.calls[k];
                        const auto& left=c->stops[prev.vertex];
                        const auto& right=c->stops[call.vertex];
                        const int scheduled=right.arrive-left.depart;
                        const int needed=game::running::planned(game::running::shortest(t.speedBands,left.m,right.m));
                        const int fitted=scheduled>needed*game::running::Loose?needed:scheduled;
                        const auto actual=call.arrS-prev.depS;
                        if(up && k>at){
                            const auto& pairRoute=*ex::pathInfo(paired.pathId);
                            const auto j=other+k-at;
                            const auto& from=pairRoute.stops[paired.calls[j-1].vertex];
                            const auto& to=pairRoute.stops[paired.calls[j].vertex];
                            const int given=to.arrive-from.depart;
                            const int plan=game::running::planned(game::running::shortest(paired.speedBands,from.m,to.m));
                            CHECK(actual==std::min(fitted,given>plan*game::running::Loose?plan:given));
                        }else CHECK(actual==fitted);
                        CHECK(call.depS-call.arrS==right.depart-right.arrive+(k==at && katsuura?game::honda::headway:0));
                    }
                    std::cerr<<"KEIYO "<<t.id<<" fitted seconds "<<t.calls.back().arrS-t.calls.front().depS<<'\n';
                    if(drive || hondaOnly){
                        bool pending=false,changed=false,held=false;
                        while(state.phase!=sim::RunPhase::Completed){
                            CHECK(state.phase!=sim::RunPhase::Failed && state.tick<3000000 && run->advance(4./60.,{}));
                            if(!held && katsuura && state.callIndex==at && state.phase==sim::RunPhase::Stopped &&
                               state.tick-sim.stopRecords().back().tick>300){
                                const auto saved=sim.exportSaveState();
                                sim::Simulation check;
                                CHECK(check.initialize(pack,t.id,saved.runId,errors) && check.restoreSaveState(saved,errors));
                                sim::Command power;power.throttle=1.;
                                check.stepFixedTick(power);
                                CHECK(check.currentSnapshot().phase==sim::RunPhase::Stopped && check.currentSnapshot().carCount==6);
                                held=true;
                            }
                            if((!pending && (state.detachBlackout || state.joinPrompt)) || (!changed && state.generation)){
                                CHECK(state.callIndex==at && state.speedMps==0 && state.generation<=1);
                                CHECK(consistOK(state.generation?up:!up));
                                auto copy=game::RunSession::open(dataPack,hash,d.serviceId,run->save(),false);
                                CHECK(copy && copy->state().currentSnapshot().carCount==state.carCount);
                                CHECK(copy->state().currentSnapshot().generation==state.generation);
                                auto saved=sim.exportSaveState();
                                sim::Simulation check;
                                CHECK(check.initialize(pack,t.id,saved.runId,errors) && check.restoreSaveState(saved,errors));
                                if(state.generation){
                                    CHECK(pending && saved.consumedEventKeys.size()==1);
                                    changed=true;
                                    saved.currentFormation.units.clear();
                                    CHECK(!check.restoreSaveState(saved,errors));
                                }else{
                                    pending=true;
                                    if(up){
                                        // A hard impact must not partially commit either order.
                                        sim::Command input;
                                        input.throttle=1.;
                                        for(int j=0;j<300;++j)CHECK(copy->advance(sim::kFixedDt,input,true));
                                        CHECK(copy->coupling().result==sim::CouplingApproach::Result::TooFast);
                                        CHECK(copy->state().currentSnapshot().carCount==size_t(count));
                                        input.retryJoin=true;
                                        input.throttle=.18;
                                        for(int j=0;j<300;++j){
                                            CHECK(copy->advance(sim::kFixedDt,input,true));
                                            input.retryJoin=false;
                                        }
                                        auto mid=game::RunSession::open(dataPack,hash,d.serviceId,copy->save(),false);
                                        CHECK(mid && mid->coupling().gap==copy->coupling().gap);
                                        input.throttle=0.;
                                        for(int j=0;j<600 && mid->state().currentSnapshot().joinPrompt;++j)
                                            CHECK(mid->advance(sim::kFixedDt,input,true));
                                        CHECK(mid->coupling().result==sim::CouplingApproach::Result::Joined);
                                        const auto& joined=mid->state().resolvedFormation();
                                        CHECK(joined.generation==1 && joined.cars.size()==10);
                                        CHECK(joined.cars.front().unitRole==data::UnitRole::Main &&
                                              joined.cars.back().unitRole==data::UnitRole::Addon);
                                    }
                                }
                            }
                        }
                        CHECK(pending && changed && held==katsuura && state.generation==1 && consistOK(up));
                        CHECK(sim.stopRecords().size()+1==t.calls.size() && state.displayPathM==path.totalLengthM);
                        std::cerr<<"HONDA "<<d.slot<<" "<<d.cars<<" -> "<<state.carCount<<" cars, arrival "
                            <<t.calls[at].arrS<<" departure "<<t.calls[at].depS<<" end "<<state.displayPathM<<" m\n";
                    }
                    if(katsuura)for(const auto* name:{"永田","本納","新茂原","八積"}){
                        const auto* pass=std::find_if(c->stops,c->stops+c->count,
                            [&](const auto& stop){return std::string_view(stop.name)==name;});
                        CHECK(pass!=c->stops+c->count && pass->arrive==-1 && pass->depart==-1);
                    }
                }
                if(drive && !portion){
                    bool saved=false;
                    while(state.phase!=sim::RunPhase::Completed){
                        CHECK(state.phase!=sim::RunPhase::Failed && state.tick<3000000 && run->advance(4./60.,{}));
                        if(!saved && state.pathM>500.){
                            auto copy=game::RunSession::open(dataPack,hash,d.serviceId,run->save(),false);
                            CHECK(copy && copy->state().currentSnapshot().pathM==state.pathM);
                            saved=true;
                        }
                    }
                    CHECK(saved && sim.stopRecords().size()+1==t.calls.size());
                    CHECK(state.callIndex+1==t.calls.size() && state.displayPathM==path.totalLengthM);
                }
            }
            calls+=t.calls.size();
            if(changes)++withTransfers;
            if(layout){
                // Use the same setup as OTWorld. Repeated services on a
                // path can take different station tracks, e.g. Hoshikawa.
                auto run=game::RunSession::start(dataPack,hash,d.serviceId,"geometry");
                CHECK(run);
                const auto& sim=run->state();
                const auto& path=sim.resolvedPath();
                rail::Alignment line;
                line.reset(path,false,t.serviceClass=="so_trial_3");
                line.Branch.info=ex::tozaiTrack(line.Branch.info,t.id);
                if(scenery){
                    CHECK(test::scenery(t.pathId,t.id,line,path.totalLengthM));
                    continue;
                }
                if(line.Surface.count){
                    const auto& geo=line.geography(path);
                    for(size_t k=0;k<geo.edgeIds.size();++k){
                        const auto& edge=geo.edgeIds[k];
                        if(edge!="e_12" && edge!="e_14")continue;
                        const auto* pass=line.Surface.at(geo.cumulativeM[k]+(edge=="e_12"?3780.:4330.));
                        CHECK(pass && pass->inheritedName && pass->islands()==2);
                        CHECK(pass->kind==(edge=="e_12"?rail::SurfaceStation::Ichikawa:rail::SurfaceStation::Inage));
                    }
                }
                const auto& labels=sim.nodeNames();
                size_t call=0;
                for(size_t i=0;i<path.vertexNodeIds.size();++i){
                    const auto& id=path.vertexNodeIds[i];
                    const bool stops=call<t.calls.size() && size_t(t.calls[call].vertex)==i;
                    if(stops){CHECK(t.calls[call].nodeId==id);++call;}
                    const double m=path.cumulativeM[i],at=line.location(m);
                    const bool side=line.rightAtStop(m);
                    const char* type="other";
                    int roads=-1,platforms=-1,face=-1;
                    double gap=-1.;
                    auto inspect=[&](const rail::sagami::Plan& plan){
                        roads=plan.roads;platforms=plan.platforms;face=0;
                        for(int j=0;j<plan.faces;++j)
                            if(std::abs(plan.edges[j]-(side?1.97:-1.97))<.01)++face;
                        for(int a=0;a<roads;++a)for(int b=a+1;b<roads;++b){
                            double width=std::abs(plan.tracks[a]-plan.tracks[b]);
                            if(gap<0 || gap>width)gap=width;
                        }
                    };
                    if(line.Branch.at(at)){
                        int k=line.Branch.nearest(at);
                        if(k>=0 && std::abs(line.Branch.mark(k)-at)<1.){
                            type="branch";inspect(line.Branch.station(k));
                            if(line.Branch.chuoAdjacent(k)){
                                CHECK(!stops && face==0 && roads==4);
                                type="chuo-parallel";
                            }
                        }else type="inherited";
                    }else if(line.sotetsuRoute()){
                        type="sotetsu";inspect(line.stationThroat(at).plan);
                    }else if(line.fukuiRoute()){
                        type="fukui";inspect(rail::hokuriku::at(at).plan);
                    }else if(const auto site=line.Gates.here(at);site.kind){
                        type="JR-gate";
                        const bool twin=site.kind==rail::GateSite::FencedTwin;
                        roads=2;platforms=twin?2:1;gap=site.spacing();
                        face=int(side==(twin?!line.down:site.right()));
                    }else if(const auto* hall=line.Metro.hall(at)){
                        type="metro";platforms=hall->wide()?2:1;roads=2*platforms;
                        face=int(hall->platform(at-line.Metro.tokyo) && side);
                    }else if(line.coastal(at)){
                        type="peninsula";
                        // BuildPeninsula.inl uses the fixed Kurihama origin even for
                        // Zushi starts. Inspect distinct rendered axes at the cab
                        // mark, including yard roads, not Alignment::opposite().
                        const double x=line.chainage(at);
                        std::set<double> axes{0.,rail::road2(x)};
                        // Yard() restricted to the station cross sections. Fail on
                        // a new site or a mark moved into an unmodelled turnout.
                        if(id=="kurihama"){
                            CHECK(x>=-305. && x<=50.);
                            for(int lane=1;lane<=2;++lane)axes.insert(rail::kurihamaYard(x,lane));
                        }else if(id=="yokosuka"){
                            CHECK(x>=5225. && x<5525.);
                            axes.insert(-4.3);
                        }else if(id=="zushi"){
                            CHECK(x>=11700. && x<=12175.);
                            axes.insert(13.72);
                        }else if(id=="ofuna"){
                            CHECK(x>=19175. && x<=19558.);
                            for(int lane=1;lane<=3;++lane)axes.insert(-4.35*lane);
                            // The Ofuna terminator does not draw the parallel pair.
                            if(traffic::KanagawaTraffic(line.geography(path),line.down).ofuna>=0.)
                                for(double road:{10.5,14.5})axes.insert(road+rail::ofunaParallelShift(x));
                        }else{
                            CHECK((id=="kinugasa" && x>=2662.5 && x<=3037.5) ||
                                  (id=="taura" && x>=6680. && x<=7110.) ||
                                  (id=="higashi_zushi" && x>=9700. && x<=10020.) ||
                                  (id=="kamakura" && x>=15200. && x<=15570.) ||
                                  (id=="kita_kamakura" && x>=16910. && x<=17230.));
                        }
                        roads=int(axes.size());
                        for(double a:axes)for(double b:axes)if(b>a && (gap<0. || b-a<gap))gap=b-a;
                        // PlatformPart() emits one slab per centre across the
                        // station, including Taura's short platform behind the cab.
                        std::set<double> slabs{rail::platformRightOfTravel(id)?4.86:-4.86};
                        if(id=="zushi" || id=="higashi_zushi" || id=="kita_kamakura")slabs.insert(8.86);
                        if(id=="ofuna"){slabs.insert(17.22);slabs.insert(-17.91);}
                        platforms=int(slabs.size());
                        // Compare the travel-relative cab with the fixed northbound slabs.
                        const double axis=line.down?line.southTrack(at):0.;
                        const double dir=(side!=line.down)?1.:-1.;
                        face=0;
                        for(double centre:slabs)if(std::abs(centre-axis-dir*4.86)<.25)++face;
                    }else{
                        type="surface";
                        // BuildLandscape.inl owns the platform by the increasing
                        // path marker, even when the down cab stops 245 m earlier.
                        const auto& geo=line.geography(path);
                        const size_t v=line.down?geo.vertexNodeIds.size()-1-i:i;
                        CHECK(geo.vertexNodeIds[v]==id);
                        const double mark=geo.cumulativeM[v],tile=500.*std::floor(mark/500.);
                        const traffic::City city(geo);
                        const bool main=city.active(),facing=main && id=="nishi_oi";
                        const bool shinagawa=main && id=="shinagawa";
                        platforms=shinagawa?4:(facing || line.down)?2:1;
                        face=int(!side);
                        const auto* surface=line.Surface.at(mark);
                        CHECK((surface!=nullptr)==(rail::SurfaceStation::match(id)!=rail::SurfaceStation::None));
                        if(surface){
                            CHECK(surface->mark==mark && surface->platform(at));
                            platforms=surface->islands();
                            const double axis=line.down?line.southTrack(at):0.;
                            const double dir=(side!=line.down)?1.:-1.;
                            face=0;
                            for(int j=0;j<platforms;++j)
                                if(std::abs(surface->slab(j)-axis-dir*4.84)<.01)++face;
                            CHECK(face==1 && side==!(line.down && id=="tsudanuma"));
                            const int expected=id=="chiba"?5:id=="yokohama"?4:id=="tsudanuma"?3:id=="shin_kawasaki"?1:2;
                            CHECK(platforms==expected);
                        }
                        // Reproduce OTWorld::ResolveTileAssetId / IsTileTube at
                        // the owning cell so a tunnel never gains a parallel pair.
                        const auto tileAsset=[&]()->std::string_view{
                            const double sample=tile+1.;
                            for(size_t k=0;k<geo.edgeIds.size();++k){
                                if(sample<geo.cumulativeM[k] || sample>=geo.cumulativeM[k+1])continue;
                                const auto* leg=game::rapidLeg(geo.edgeIds[k]);
                                const std::string_view key=leg?std::string_view(leg->source):std::string_view(geo.edgeIds[k]);
                                const double x=sample-geo.cumulativeM[k]+(leg?leg->offset:0);
                                for(const auto& e:pack.edges)if(e.id==key)
                                    for(const auto& tid:e.tileIds)for(const auto& cell:pack.tiles)if(cell.id==tid){
                                        if(x>=cell.startM && x<cell.endM && !cell.assetId.empty())return cell.assetId;
                                        break;
                                    }
                            }
                            return {};
                        };
                        const auto asset=tileAsset();
                        const auto has=[&](std::string_view key){return asset.find(key)!=std::string_view::npos;};
                        const bool station=asset.size()>=8 && asset.substr(asset.size()-8)=="_station";
                        const bool tunnel=!line.Metro.corridor(tile) && has("tunnel") && !station &&
                            (has("_tunnel_tunnel") || (!has("urban_tunnel") && !has("airport_")));
                        // Count TC_Track / TC_WayTrack across the station mark.
                        // Separate deck meshes and transverse crossings are excluded.
                        using Span=rail::RiverSpan;
                        const double y=tile-city.yokohama,k=tile-city.kosugi;
                        const double section=25.*std::floor(mark/25.);
                        const bool local=line.Locals.intersects(tile+250.);
                        const bool parallel=traffic::parallel(traffic::area(geo,tile+250.)) ||
                            (main && y>=0. && k<2200.) || traffic::KanagawaTraffic(geo,line.down).usesTrack(tile) ||
                            local || line.Surface.at(tile+250.,250.);
                        const bool beforeJoin=main && k>=-460. && k<Span::joined && section-city.kosugi<Span::join;
                        roads=2;
                        if(!tunnel && parallel && !beforeJoin)roads+=2;
                        if(main && !tunnel){ // BuildTokyo.inl
                            const double x=section-city.yokohama;
                            if(x>=-600. && x<2350.)roads+=2;
                            if(x>=3000. && x<4400.)roads+=4;
                        }
                        if(shinagawa)roads+=5; // BuildShinagawa.inl
                        if(surface){
                            CHECK(!tunnel && parallel && !beforeJoin);
                            roads+=surface->extra();
                            std::set<double> axes{0.,line.opposite(mark),surface->track(mark,10.5),surface->track(mark,14.5)};
                            for(int j=0;j<surface->extra();++j)axes.insert(surface->siding(mark,j));
                            CHECK(int(axes.size())==4+surface->extra());
                            if(main && id=="yokohama")for(double a:{18.,22.6})axes.insert(surface->track(mark,a));
                            if(main && id=="shin_kawasaki")for(double a:{19.,23.,27.,31.})axes.insert(surface->track(mark,a));
                            if(id=="totsuka")for(double a:{-7.2,-11.2})axes.insert(a*line.Gates.freight(mark));
                            CHECK(int(axes.size())==roads+(id=="totsuka"?2:0));
                            for(double a:axes)for(double b:axes)if(b>a && (gap<0. || b-a<gap))gap=b-a;
                            CHECK(gap>=3.49);
                            for(int j=0;j<platforms;++j){
                                const double centre=surface->slab(j);
                                int serving=0;
                                for(const auto a:axes){
                                    const double delta=std::abs(a-centre);
                                    CHECK(delta>4.83);
                                    if(delta<4.85)++serving;
                                }
                                CHECK(serving==2);
                            }
                        }
                        const double mid=12.5*std::floor(mark/12.5)+6.25;
                        for(double offset:{7.2,11.2})if(offset*line.Gates.freight(mid)>=.4)++roads;
                        if(local)for(int s=0;s<line.Locals.count;++s){
                            const auto& site=line.Locals.stations[s];
                            const double a=6.25*std::floor(mark/6.25);
                            if(site.middle() && a<=site.centre+356. && a+6.25>=site.centre-356.)++roads;
                            if(mark>=site.centre-110. && mark<site.centre+110.)platforms+=site.middle()?2:1;
                        }
                    }
                    double maxStep=0.,maxJump=0.;
                    int n=0;
                    if(i+1<path.cumulativeM.size()){
                        const double next=path.cumulativeM[i+1];
                        CHECK(std::isfinite(next) && next>m);
                        double prev=at;
                        for(double cursor=m;cursor<next;){
                            cursor=std::min(next,cursor+6.25);
                            const auto x=line.location(cursor);
                            const auto dist=(line.point(x)-line.point(prev)).length();
                            const auto jump=std::abs(line.opposite(x)-line.opposite(prev));
                            CHECK(std::isfinite(dist) && std::isfinite(jump) && std::isfinite(line.height(x)));
                            maxStep=std::max(maxStep,dist);maxJump=std::max(maxJump,jump);
                            prev=x;++n;
                        }
                    }
                    const auto label=labels.find(id);
                    std::cout<<std::setprecision(10)<<d.slot<<'\t'<<t.pathId<<'\t'<<t.id<<'\t'<<i<<'\t'<<id<<'\t'
                        <<(label==labels.end()?id:label->second)<<'\t'<<stops<<'\t'<<m<<'\t'<<at<<'\t'
                        <<type<<'\t'<<roads<<'\t'<<platforms<<'\t'<<(side?"R":"L")<<'\t'<<face<<'\t'
                        <<line.opposite(at)<<'\t'<<gap<<'\t'<<maxStep<<'\t'<<maxJump<<'\t'<<n<<'\n';
                }
                CHECK(call==t.calls.size());
                continue;
            }
            std::cout<<d.slot<<'\t'<<t.pathId<<'\t'<<t.id<<'\t'<<game::DepartureBoard::info[group].name
                <<'\t'<<d.calls.front()<<'\t'<<d.calls.back()<<'\t'<<t.formationId<<'\t'<<d.cars
                <<'\t'<<d.kind()<<'\t'<<t.calls.size()<<'\t'<<changes<<'\n';
        }
    }
    std::cerr<<paths.size()<<" paths "<<services.size()<<" services "<<calls<<" calls "<<withTransfers<<" services with interchanges\n";
    const int last=trials?ex::LastTrial:ex::Last;
    CHECK(paths.size()==107+(trials?std::size(ex::Pilots):0));
    CHECK(services.size()==size_t(last+1) && *slots.begin()==0 && *slots.rbegin()==last);
}
