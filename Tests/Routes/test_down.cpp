#include "DepartureBoard.h"
#include "PassingServices.h"
#include "KanagawaTraffic.h"
#include "TrafficPose.h"
#include "CabNavigation.h"
#include "RouteGuide.h"
#include "AreaNetwork.h"
#include "StationTravel.h"
#include "Data/OTDigest.h"
#include "Data/OTDataValidator.h"
#include <cstdlib>
#include <cstdio>
#include <set>
#include <iostream>
#include <fstream>
#include <sstream>
using namespace ot;
static void require(bool ok,const std::string& name) {
    if(!ok){std::cerr<<"FAIL "<<name<<std::endl;std::exit(1);}
}
static bool closeEnough(double a,double b,double tol=.001){return std::abs(a-b)<tol;}
int main(int argc,char** argv) {
    const std::string option=argc>1?argv[1]:"all";
    std::ifstream in(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<in.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    require(data::loadScenarioBundleFromJson(raw.str(),*pack,errors),"load");
    require(game::appendTokyo(*pack) && game::appendChiba(*pack),"up");
    const auto before=data::validateScenarioBundle(*pack);
    require(before.ok && game::appendDown(*pack) && !game::appendDown(*pack),"extend once");
    const auto result=data::validateScenarioBundle(*pack);
    if(!result.ok)for(const auto& e:result.diagnostics)std::cerr<<e.code<<" "<<e.message<<'\n';
    require(result.ok && pack->tiles.size()==338 && pack->services.size()==15,"preserve tiles");
    game::DepartureBoard board;
    require(board.read(*pack,false) && board.services.size()==16,"16 menu slots");
    require(board.rowFor(9)==15 && board.rowFor(10)==9 && board.rowFor(13)==12,"stable order");
    const auto base=raw.str()+game::TokyoRevision+game::ChibaRevision;
    const auto digest=data::sha256Hex(base+game::DownRevision);
    const auto up=data::sha256Hex(base);
    for(int i=0;i<6;++i) {
        const bool down=i>=3;
        const auto& entry=board.services[board.rowFor(game::ChibaSlot+i)];
        if(option!="short" && option!="all" && option!=entry.serviceId)continue;
        require(entry.origin==(down?"千葉":"久里浜") && entry.end==(down?"久里浜":"千葉") &&
                entry.series==2-i%3 && entry.cars==11 && entry.stops==28,"menu");
        auto run=game::RunSession::start(pack,down?digest:up,entry.serviceId,"down");
        require(bool(run),"start "+entry.serviceId);
        const auto& sim=run->state();
        const auto& s=sim.currentSnapshot();
        const auto& path=sim.resolvedPath();
        const auto& train=sim.resolvedFormation();
        require(train.cars.size()==11 && train.cars.front().unitNumber==(down?1:11) &&
                train.cars.front().reversed==down && train.cars.back().reversed==down,"physical order");
        rail::Alignment line;line.reset(path);
        require(line.active() && line.down==down && line.Metro.tokyo==38500,"world");
        const auto& geo=line.geography(path);
        const auto& ref=before.resolvedPaths.back();
        require(geo.edgeIds==ref.edgeIds && geo.vertexNodeIds==ref.vertexNodeIds &&
                geo.cumulativeM==ref.cumulativeM && geo.totalLengthM==60000,"shared scenery");
        require(nav::supported(path),"geographic route");
        game::RouteGuide guide;
        guide.build(path,sim.service(),sim.nodeNames());
        require(std::is_sorted(guide.points.begin(),guide.points.end(),
            [](const auto& a,const auto& b){return a.atM<b.atM;}),"guide order");
        const auto nishi=std::find_if(guide.points.begin(),guide.points.end(),
            [](const auto& p){return p.name=="西船橋";});
        require(nishi!=guide.points.end() && nishi->kind==game::GuideKind::Parallel,
                "Nishi-Funabashi guide appears in both directions");
        nav::Point a{-15.,60.},b{214.,60.};
        require(nav::clip(a,b) && closeEnough(a.x,4.) && closeEnough(b.x,158.),"horizontal clipping");
        a={-5.,0.};b={-5.,119.};
        require(!nav::clip(a,b),"off-map line");
        game::area::Projection map(sim.service().calls);
        require(map.supports() && map.call(game::area::local[9])<0,"only permitted stops");
        for(int j=0;j<28;++j) {
            int k=down?27-j:j;
            const double p=path.cumulativeM[j],m=line.location(p);
            require(map.throughCall(k+1)==j && geo.vertexNodeIds[k]==path.vertexNodeIds[j],"direction");
            require(closeEnough(m,geo.cumulativeM[k]-(down?245.:0.)),"platform offset");
            const double goal=path.cumulativeM[std::min(27,j+1)];
            nav::View view(line,p,path.totalLengthM,goal,true,p);
            require(view.geographic && closeEnough(view.reference(p),geo.cumulativeM[k]),"same stop on both maps");
            require((view.marker(p)-nav::Point{81.,84.}).length()<.0001 && closeEnough(view.scale,2.2),
                    "train position and station scale");
            int beforeCount=0,afterCount=0;
            view.lines([&](nav::Point x,nav::Point y,nav::Stroke layer){
                require(nav::inside(x,3.99) && nav::inside(y,3.99),"navigation viewport");
                beforeCount+=layer==nav::Stroke::Passed;
                afterCount+=layer==nav::Stroke::Ahead;
            });
            require((beforeCount>0)==(j>0) && (afterCount>0)==(j<27),"terminal and clipping");
            if(j<27)require(view.marker(p+25).y<84.,"forward at top");
            nav::View fallback(line,p,path.totalLengthM,goal,false,p);
            require(!fallback.geographic && nav::inside(fallback.marker(p)),"non-route alignment fallback");
            const auto cab=line.cab(p);
            const auto axis=cab.axis.unrotate(line.at(m).axis);
            require(axis.x*(down?-1.:1.)>.958,"cab orientation");
            if(k>=17 && k<=20) {
                require(line.enclosed(m) && line.Metro.hall(m) && line.Metro.hall(m)->station==k,"tunnel hall");
                require(closeEnough(line.carHeight(p-10),-23.) && line.rightAtStop(p),"underground island");
            }
            if(const auto* site=line.Surface.at(m);site && site->platform(m)){
                const auto id=path.vertexNodeIds[j];
                const bool right=!(down && id=="tsudanuma");
                require(line.rightAtStop(p)==right,"surface opening "+id);
                const double expected=down && (!right || id=="totsuka")?18.52:4.84;
                require(closeEnough(site->activeSlab(down),expected),"shared platform "+id);
                for(int car=0;car<11;++car){
                    const double centre=m+(down?1.:-1.)*(10.+20.*car);
                    const double gap=(expected-(down?line.southTrack(centre):0.))*(down?-1.:1.);
                    require(closeEnough(gap,right?4.84:-4.84),"island clearance "+id);
                }
                if(id=="totsuka"){
                    require(closeEnough(line.opposite(m),23.36),"Totsuka outside roads");
                    for(double x=site->from();x<=site->to();x+=1.){
                        const double z=site->flyover(x);
                        const double near=std::min(std::abs(line.opposite(x)-site->track(x,10.5)),
                                                   std::abs(line.opposite(x)-site->track(x,14.5)));
                        require(near>=3.6 || z>7.6,"Totsuka wire clearance");
                        require(std::abs(z-site->flyover(x+1.))<.041,"Totsuka ramp");
                        require(closeEnough(line.wheelHeight(line.location(x)),line.height(x)+(down?z:0.)),"Totsuka running level");
                    }
                }
            }else if(down) {
                const double platform[]={-4.86,4.86,4.86,4.86,8.86,8.86,4.86,8.86,17.22};
                // Higashi-Totsuka and Hodogaya are islands between the two roads.
                const bool open=path.vertexNodeIds[j]=="higashi_totsuka" || path.vertexNodeIds[j]=="hodogaya";
                double y=k<9?platform[k]:k>=17 && k<=20?5.8:k==22 || open?4.84:path.vertexNodeIds[j]=="musashi_kosugi"?15.18:7.25;
                // The stop marker of the short Taura platform lies beyond its end.
                double centre=m+(k==3?45.:15.);
                double gap=y-line.southTrack(centre);
                require(std::abs(gap)>=3.2 && std::abs(gap)<=5.9 && (gap<0)==line.rightAtStop(p),"door side "+path.vertexNodeIds[j]);
            }
        }
        if(down) {
            for(double m=0;m<60000.;m+=1.) {
                auto a=line.car(m),b=line.car(m+1.);
                require((b.p-a.p).length()<1.12 && (b.axis-a.axis).length()<.033,"smooth bogie path");
            }
            require(line.southTrack(rail::YokosukaBuffer)==0 && line.southTrack(5530.)<.1 &&
                    line.southTrack(5675.)==rail::road2(5675.),"Yokosuka crossover");
            require(sim::ofuna::acceleration(path,train,sim::ofuna::DownOrigin-18800.)<0 &&
                    sim::ofuna::acceleration(path,train,sim::ofuna::DownOrigin-18300.)>0,"gravity reversal");
        }
        using namespace traffic;
        PassingPlan plan(geo,entry.serviceId,down);
        const KanagawaTraffic local(geo,down);
        require(local.ofuna==19500. && local.yokohama==25500.,"commuter route anchors");
        std::set<int> first,keihin,yokohama;
        int meetings=0,prefetch=-1;
        require(plan.city.active() && plan.tsudanuma==53500.,"east bound");
        const int expected=i%3==0?-1:i%3==1?Sunrise:Tokai;
        std::set<int> east,rare;
        int encounters=0,last=-1;
        for(int j=0;j<=60000;++j) {
            double m=down?60000.-j:j;
            const double head=line.location(j);
            const auto commuter=local.train(head);
            if(commuter.family>=0 && commuter.distance>480.f)prefetch=commuter.family;
            if(commuter.visible()) {
                require(commuter.direction==2 && commuter.track()==(down?10.5f:14.5f) &&
                        commuter.family==prefetch,"independent road and advance loading");
                const auto seek=KanagawaTraffic(geo,down).train(head);
                require(seek.family==commuter.family && seek.distance==commuter.distance,"map seek stable");
                if(m>=19500 && m<21070)first.insert(commuter.family);
                else if(m>=25500 && m<26990)yokohama.insert(commuter.family);
                else if(m>=26990 && m<33500)keihin.insert(commuter.family);
                else require(false,"commuter outside requested segment");
                require(!plan.rare(head).visible(),"special not displaced");
                for(int n:{0,Types[commuter.family].count-1}) {
                    const double x=head+(down?-1.:1.)*(commuter.distance+carCentre(commuter.family,n));
                    require(local.usesTrack(std::floor(x/500.)*500.),"rails under whole consist");
                }
                if(std::abs(commuter.distance)<.01f) {
                    ++meetings;
                    const auto pose=carPose(line,head,commuter,0);
                    require(std::cos((pose.yaw-line.at(head).axis.degrees())*rail::Rad)*
                        (down?1.:-1.)>.96,"commuter opposing heading");
                }
            }
            auto a=plan.rare(m),b=plan.east(m);
            if(a.visible()) {
                require(m>geo.cumulativeM[13] && m<geo.cumulativeM[15] && a.family==expected,"surprise area");
                rare.insert(a.family);
            }
            if(b.visible()) {
                require(m>53500 && m<60000 && b.direction==1,"out of area");
                east.insert(b.family);
            }
            auto e=a.visible()?a:b;
            if(!e.visible()){last=-1;continue;}
            if(last!=e.family){last=e.family;++encounters;}
            auto again=plan.oncoming(geo,m,193191);
            require(again.family==e.family && again.distance==e.distance && e.track()==4,"seek and track");
            if(std::abs(e.distance)<1) {
                for(int c=0;c<Types[e.family].count;++c) {
                    auto pose=carPose(line,m,e,c);
                    const double z=m+(down?-1.:1.)*(e.distance+carCentre(e.family,c));
                    require((pose.p-line.point(z,down?0.:line.opposite(z))).length()<.48,"opposite line");
                    if(!c)require(std::cos((pose.yaw-line.at(z).axis.degrees())*rail::Rad)*(down?1.:-1.)>.99,"heading");
                }
            }
        }
        require(meetings==8 && first==std::set<int>{Keihin209,KeihinWide,Keihin233} &&
                keihin==first && yokohama==std::set<int>{Yokohama205,Yokohama233},
                "three Ofuna, two Yokohama, three Keihin");
        require(rare.size()==size_t(expected>=0) && encounters==(expected>=0?5:4),"count");
        require(east==std::set<int>{Boso209,Boso233,Boso131,NaritaExpress},"4 east types");
        require(closeEnough(trainLength(Sunrise),299.68) && closeEnough(trainLength(Tokai),127.8) &&
                closeEnough(trainLength(NaritaExpress),124.86),"coupler pitch");
        require(role(Sunrise,6)==Rear && role(Sunrise,7)==Front && role(Tokai,2)==Rear &&
                role(Tokai,3)==Front && role(Sunrise,4)==Seats,"inner cabs");
        if(!down || option=="short") {
            std::cout<<"PASS "<<entry.serviceId<<" geography, orientation, "<<encounters<<" crossings\n";
            continue;
        }
        require(run->setAutomatic(true),"assist");
        size_t stop=0;bool cut=false;
        while(s.phase!=sim::RunPhase::Completed){
            require(s.phase!=sim::RunPhase::Failed && s.tick<720000 && run->advance(sim::kFixedDt,{})==1,"step "+entry.serviceId);
            if(s.callIndex==stop)continue;
            require(++stop==s.callIndex && s.displayPathM==path.cumulativeM[stop] &&
                    s.carCount==11 && !s.joinPrompt,"arrived");
            if(stop==24)cut=bool(s.activeDoorCut);
            std::cout<<entry.serviceId<<","<<stop<<","<<path.vertexNodeIds[stop]<<","<<s.tick<<","<<s.pathM<<","<<s.carCount<<std::endl;
        }
        require(stop==27 && cut,"Taura");
        auto tape=run->save();
        auto restored=game::RunSession::open(pack,digest,entry.serviceId,tape,false);
        require(restored && restored->state().currentSnapshot().tick==s.tick &&
                !game::RunSession::open(pack,up,entry.serviceId,tape,false),"resume integrity");
        game::StationTravel travel;
        require(travel.start(*run,9),"Tokyo rewind");
        while(travel.step(3800)==game::StationTravel::Step::Busy){}
        auto tokyo=travel.take();
        require(tokyo && tokyo->state().currentSnapshot().displayPathM==21500 &&
                travel.start(*tokyo,27),"resume Tokyo");
        while(travel.step(3800)==game::StationTravel::Step::Busy){}
        auto lastRun=travel.take();
        require(lastRun && lastRun->save()==tape,"seek final");
        std::cout<<"PASS "<<entry.serviceId<<" 28 stops, 11 cars, Taura cut, seek + save\n";
    }
}
