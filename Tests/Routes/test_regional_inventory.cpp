#include "DepartureBoard.h"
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
#include <iomanip>
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
using namespace ot;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<std::endl;return 1;} } while(false)
int main(int argc,char** argv){
    const bool drive=argc>1 && std::string(argv[1])=="drive";
    const bool layout=argc>1 && std::string(argv[1])=="layout";
    const bool trials=drive || layout || (argc>1 && std::string(argv[1])=="trials");
    namespace ex=game::expansion;
    if(trials){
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
    if(layout)std::cout<<"slot\tpath\tservice\tindex\tstation_id\tstation\tstop\tmetres\tref_m\tgeometry\troads\tplatforms\topening\tvalid_face\topposite_m\tmin_axis_gap\tmax_step\tmax_lateral_step\tsamples\n";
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
                    CHECK(std::string_view(d.kind()).find("試走・")==0);
                    CHECK(ex::lineAt(r,0.) && title==ex::lineAt(r,0.));
                    if(r==ex::Route::PilotZM || r==ex::Route::PilotZN){
                        const bool toNara=r==ex::Route::PilotZM;
                        const char* const stops[]={"名古屋","桑名","四日市","亀山","柘植","伊賀上野","奈良"};
                        CHECK(d.calls.size()==std::size(stops));
                        for(size_t i=0;i<d.calls.size();++i)
                            CHECK(d.calls[i]==stops[toNara?i:std::size(stops)-1-i]);
                        CHECK(std::string_view(d.kind())=="試走・急行かすが代走" && t.formationId=="f_hc85");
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
                CHECK(w->model>=0 && d.cars==ex::stockCars(w->model));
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
                    CHECK(plan.other==plan.roads-1 && plan.other<=5);
                    CHECK(std::abs(terrain.opposite(at)-plan.tracks[plan.other])<.01);
                    for(int k=1;k<plan.other;++k){
                        CHECK(terrain.hasSiding(at,k));
                        CHECK(std::abs(terrain.siding(at,k)-plan.tracks[k])<.01);
                    }
                    int faces=0;
                    for(int k=0;k<plan.faces;++k)if(plan.serves(k))++faces;
                    CHECK(faces==1);
                    (void)terrain.board(i);
                }
                for(int m=0;m<c->length();m+=25){
                    CHECK(std::abs(terrain.heading(m+25)-terrain.heading(m))<=5.501);
                    CHECK(std::abs(terrain.level(m+25)-terrain.level(m))<=.626);
                    const auto& leg=ex::pilotLeg(w->route,m);
                    CHECK(leg.route==w->route && leg.start<=m && m<leg.end);
                    CHECK(leg.wired || w->model==ex::stock(data::TrainSeries::SeriesHC85));
                }
                if(w->route==ex::Route::PilotZA){
                    CHECK(d.origin=="八王子" && d.end=="大宮" && d.calls.size()==11);
                    CHECK(!terrain.station(5).right && terrain.station(10).right);
                    CHECK(terrain.base(23000.)==4.);
                    int covered=0;
                    terrain.tunnels([&](const rail::RegionBore& span){if(span.start<span.end && span.end<path.totalLengthM)++covered;});
                    CHECK(covered==3);
                }
                if(w->route==ex::Route::PilotZ0 || w->route==ex::Route::PilotZ2){
                    CHECK(d.origin=="東京" && d.end==(w->route==ex::Route::PilotZ0?"勝浦":"成東"));
                    for(const auto& name:{"蘇我","誉田","大網"})CHECK(std::find(d.calls.begin(),d.calls.end(),name)!=d.calls.end());
                }
                if(drive){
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
                        const bool outside=id=="zushi" || id=="higashi_zushi" || id=="kita_kamakura";
                        platforms=id=="ofuna"?3:outside?2:1;
                        // Compare the travel-relative cab with the fixed northbound slabs.
                        const double axis=line.down?line.southTrack(at):0.;
                        const double dir=(side!=line.down)?1.:-1.;
                        auto nearFace=[&](double centre){return std::abs(centre-axis-dir*4.86)<.25;};
                        face=int(nearFace(rail::platformRightOfTravel(id)?4.86:-4.86)
                            || (outside && nearFace(8.86)) || (id=="ofuna" && (nearFace(17.22)||nearFace(-17.91))));
                    }else{
                        type="surface";
                        platforms=id=="shinagawa"?4:(id=="nishi_oi" || line.down)?2:1;
                        face=int(!side);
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
