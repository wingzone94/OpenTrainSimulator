#include "ChibaService.h"
#include "Alignment.h"
#include "SobuRivers.h"
#include "StationNames.h"
#include "DepartureBoard.h"
#include "RouteGuide.h"
#include "TrafficPose.h"
#include "Announcement.h"
#include "StationTravel.h"
#include "Data/OTDigest.h"
#include "Data/OTDataValidator.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdlib>
using namespace ot;
static void check(bool ok,const std::string& label) {
    if(!ok){std::cerr<<"FAIL "<<label<<std::endl;std::exit(1);}
}
int main(int argc,char** argv) {
    std::ifstream in(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<in.rdbuf();
    std::vector<data::Diagnostic> errors;
    auto pack=std::make_shared<data::ScenarioBundle>();
    check(data::loadScenarioBundleFromJson(raw.str(),*pack,errors),"data");
    const auto prior=data::validateScenarioBundle(*pack);
    check(prior.ok && game::appendTokyo(*pack) && game::appendChiba(*pack),"create");
    const auto valid=data::validateScenarioBundle(*pack);
    if(!valid.ok)for(const auto& e:valid.diagnostics)std::cerr<<e.code<<" "<<e.message<<'\n';
    check(valid.ok && pack->tiles.size()==338 && pack->services.size()==12 && !game::appendChiba(*pack),"validation");
    game::DepartureBoard menu;
    check(menu.read(*pack,false) && menu.services.size()==13 && menu.rowFor(game::TokyoSlot)==12,"route list");
    const auto digest=data::sha256Hex(raw.str()+game::TokyoRevision+game::ChibaRevision);
    for(int i=0;i<3;++i) {
        const int slot=game::ChibaSlot+i;
        const auto& entry=menu.services[menu.rowFor(slot)];
        if(argc>1 && std::string(argv[1])!="short" && entry.serviceId!=argv[1])continue;
        check(entry.series==2-i && entry.stops==28 && entry.node=="chiba" && entry.cars==11,"board");
        auto run=game::RunSession::start(pack,digest,entry.serviceId,"test_chiba");
        check(bool(run),"start");
        const auto& sim=run->state();
        const auto& path=sim.resolvedPath();
        const auto& s=sim.currentSnapshot();
        check(path.cumulativeM.size()==28 && path.cumulativeM[18]==38500 && path.totalLengthM==60000,"chainage");
        rail::Alignment line;line.reset(path);
        check(line.active() && line.Metro.active() && line.Metro.tokyo==38500 &&
              !line.Metro.below(33999.99) && line.Metro.below(34000) && line.Metro.below(41999.99) &&
              !line.Metro.below(42000),"portal chainage");
        rail::SobuRivers rivers;
        rivers.find(path,[&](double m){return line.location(m);});
        check(rivers.list[0].centre==44612.5 && !rivers.list[0].truss && rivers.list[1].centre==46000. && rivers.list[1].truss,"Ara and Edo");
        check(rivers.list[1].to()<path.cumulativeM[23]-600.,"clear Ichikawa throat");
        for(double m=46000.-160.;m<=46000.+160.;m+=5.)
            check(line.opposite(m)==4. && line.Gates.widening(m)==0. && line.Locals.shift(m,14.5)==0.,"plain tracks on the Edo trusses");
        check(rivers.near(44500.,45000.)==&rivers.list[0] && rivers.list[0].from()>43000.+1393. &&
              rivers.list[0].to()<45010.-210. && rail::SobuRiver::AraTo<rail::SobuRiver::Levee &&
              rail::SobuRiver::Levee<rail::SobuRiver::NakaFrom,"Ara, levee and Naka before the platform");
        check(!rivers.near(45000.,45500.) && rivers.near(46000.,46500.)==&rivers.list[1] && rivers.list[1].crossing(46000.) &&
              !rivers.list[1].crossing(46500.) && !line.Metro.corridor(44500.),"river tiles");
        double maxRate=0,turned=0;
        for(double m=20000.;m<60000.;m+=.5) {
            auto a=line.at(m),b=line.at(m+.5);
            double d=std::abs(b.axis.unrotate(a.axis).degrees());
            maxRate=std::max(maxRate,d*2.);turned+=d;
            check(std::abs((b.p-a.p).length()-.5)<.00001,"centreline seam");
            check(std::abs(line.height(m+.5)-line.height(m))<.010,"grade");
            for(double y:{-2.3,0.,11.6,27.8})
                check((b.lateral(y)-a.lateral(y)).length()>.435,"offset fold");
        }
        check(maxRate<=.23 && turned>490,"curvature");
        using Span=rail::RiverSpan;
        const traffic::City corridor(path);
        check(corridor.active() && corridor.kosugi==30460.,"Kosugi chainage");
        int through=0,plate=0,piers=1;
        double trackGap=0.,wallGap=0.;
        for(int panel=0;panel<Span::sections;++panel) {
            through+=Span::truss(panel);plate+=Span::girder(panel);piers+=Span::support(panel);
            const auto start=corridor.kosugi+Span::at(panel);
            const auto end=corridor.kosugi+Span::at(panel+1);
            check(std::fmod(start,Span::deck)==0. && Span::crossing(Span::at(panel))
                    && int(start/500.)==int(end/500.),"bridge grid");
            const auto a=line.point(start),b=line.point(end);
            const auto axis=(b-a).unit();
            const rail::XY right{-axis.y,axis.x};
            for(double t:{0.,.25,.5,.75,1.})for(double y:{0.,4.})
                trackGap=std::max(trackGap,(a+(b-a)*t+right*y-line.point(start+Span::deck*t,y)).length());
            if(Span::truss(panel)) {
                const auto c=line.point(start+25.);
                for(double t:{.25,.5,.75})wallGap=std::max(wallGap,(a+(c-a)*t-line.point(start+25.*t)).length());
            }
        }
        check(through==4 && plate==11 && piers==16 && !Span::crossing(Span::finish),"4 + 11 spans");
        std::cout<<"bridge chord errors m rail="<<trackGap<<" truss="<<wallGap<<'\n';
        check(trackGap<.064 && wallGap<.342,"bridge envelope");
        for(double k=0;k<1600;k+=1.) {
            const auto local=traffic::cityTraffic(corridor,corridor.kosugi+k,path,sim.service(),uint64_t(std::lround(60.*traffic::timeAt(path,sim.service(),corridor.kosugi+k)))).local;
            if(!local.visible())continue;
            check(local.track()==4.f,"only the pair of running lines south of Osaki");
            for(int c=0;c<10;++c) {
                auto pose=traffic::carPose(line,corridor.kosugi+k,local,c);
                double u=k+local.distance+traffic::carCentre(local.family,c);
                check((pose.p-line.point(u+corridor.kosugi,line.opposite(u+corridor.kosugi))).length()<.222,"train on the down line");
            }
        }
        for(int f=0;f<traffic::Count;++f) {
            const int n=traffic::Types[f].count;
            double end=0;
            for(int car=0;car<n;++car) {
                const auto length=traffic::carPitchM(f,car);
                const auto center=traffic::carCentre(f,car);
                check(std::abs(end-center+.5*length)<.0001,"coupler pitch");
                end=center+.5*length;
            }
            auto other=traffic::make(f,2,12.f,22.f);
            check(std::abs(other.length-end)<.001,"total lengths");
            if(f==traffic::N700S || f==traffic::N700A) {
                check(std::abs(end-404.70)<.001,"27.35 and 25 m units");
                other.lateral=-11.7;other.height=1.5;other.chain=1220;
            }
            for(int direction=0;direction<=180;direction+=180) {
                other.yaw=float(direction);
                for(int car=0;car<n;++car) {
                    const auto a=traffic::carPose(line,31680.,other,car);
                    double s=direction?other.length-traffic::carCentre(f,car):traffic::carCentre(f,car);
                    double e=31692.+s;
                    double lateral=other.lateral?traffic::City::deckY(e-30460.)+2.3:10.5;
                    check((a.p-line.point(e,lateral)).length()<.39,"car on track");
                }
            }
        }
        for(int j=0;j<28;++j) {
            const auto& id=path.vertexNodeIds.at(j);
            check(id==sim.service().calls[j].nodeId && game::stationIndex(sim.nodeNames().at(id))==j,"station "+id);
            const double stop=path.cumulativeM.at(j);
            if(j>=17 && j<=20) {
                const auto* hall=line.Metro.hall(stop);
                check(hall && hall->station==j && id==hall->id && hall->wide()==(j==18) && line.enclosed(stop)
                    && line.height(stop)==-23. && line.height(stop-300.)==-23. && line.Metro.light(stop)==1.,
                    "subsurface station "+id);
            }
            if(j>=9)check((line.at(stop-300.).axis-line.at(stop).axis).length()<.0001,"platform tangent "+id);
            if(j)check(audio::station(id),"voice "+id);
        }
        game::RouteGuide guide;guide.build(path,sim.service(),sim.nodeNames());
        int nstops=0;
        double at=-1;
        for(const auto& a:guide.points) {
            check(a.atM>at,"repeated markers "+a.name);
            at=a.atM;
            if(a.kind==game::GuideKind::Stop)++nstops;
        }
        check(nstops==27,"guide stops");
        for(double m=0;m<60000;m+=5)check(traffic::area(path,m)==traffic::area(prior.resolvedPaths[2],m),"traffic");
        if(argc>1 && std::string(argv[1])=="short") {
            std::cout<<"PASS "<<entry.serviceId<<" verified 28 stations, tile count, announcements, traffic\n";continue;
        }
        check(run->setAutomatic(true),"assist");
        size_t call=0;bool cut=false,join=false;
        while(s.phase!=sim::RunPhase::Completed) {
            check(s.phase!=sim::RunPhase::Failed && s.tick<700000 && run->advance(sim::kFixedDt,{})==1,"simulation");
            if(call!=s.callIndex) {
                check(s.callIndex==++call && s.displayPathM==path.cumulativeM[call],"stop");
                if(call==3)cut=bool(s.activeDoorCut);
                if(call==5)join=bool(s.joinPrompt);
                std::cout<<entry.serviceId<<","<<call<<","<<path.vertexNodeIds[call]<<","<<s.tick<<","<<s.pathM
                         <<","<<s.carCount<<std::endl;
            }
        }
        check(call==27 && s.carCount==(i==2?11:15) && cut && join==(i!=2),"events");
        const auto tape=run->save();
        auto restored=game::RunSession::open(pack,digest,entry.serviceId,tape,false);
        check(restored && restored->state().currentSnapshot().tick==s.tick,"resume");
        game::StationTravel t;
        check(t.start(*run,18),"Tokyo rewind");
        while(t.step(4000)==game::StationTravel::Step::Busy){}
        auto tokyo=t.take();
        check(tokyo && tokyo->state().currentSnapshot().displayPathM==38500 && t.start(*tokyo,27),"Tokyo to Chiba");
        while(t.step(4000)==game::StationTravel::Step::Busy){}
        auto chiba=t.take();
        check(chiba && chiba->state().currentSnapshot().tick==s.tick && chiba->save()==tape,"round trip");
        std::cout<<"PASS "<<entry.serviceId<<" 28 stops, simulation, seek and restore\n";
    }
}
