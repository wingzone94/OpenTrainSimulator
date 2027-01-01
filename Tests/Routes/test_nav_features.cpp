#include "TrackSide.h"
#include "KosugiDistance.h"
#include "NavFeatures.h"
#include "EnglishText.h"
#include "UnoCoupling.h"
#include "BranchServices.h"
#include "BranchLand.h"
#include "CrossingLevel.h"
#include "PassTiming.h"
#include "PlatformDoors.h"
#include "GraphicsFile.h"
#include "CabNavigation.h"
#include "DepartureBoard.h"
#include "RunSession.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <set>
#include <string_view>

using namespace ot;
static std::string context;
#define REQUIRE(x) do { if(!(x)){std::cerr<<context<<" failure line "<<__LINE__<<" "<<#x<<std::endl;return 1;} }while(false)
int main(int argc,char** argv){
    // Four tracks between Kusatsu and Nishi-Akashi: every train has its side.
    {
        namespace ex=ot::game::expansion;namespace nv=ot::nav;
        using Way=nv::TrackSide::Way;
        int outer=0,inner=0;
        for(const auto& w:ex::Workings){
            const auto side=[&](double m){return nv::trackSide(w.id,m);};
            if(w.route!=ex::Route::TokaidoKansai){for(double m=0.;m<180000.;m+=5000.)REQUIRE(!side(m).shown);continue;}
            REQUIRE(!side(nv::quad::From-1501.).shown && !side(nv::quad::To).shown);
            const auto before=side(nv::quad::From-400.),osaka=side(110500.),turn=side(nv::quad::Turn-200.),suma=side(150900.),end=side(nv::quad::To-300.);
            const bool fast=osaka.outer;(fast?outer:inner)++;
            const std::string kind=ex::tokaidoClass(w);
            REQUIRE(fast==(kind=="新快速" || kind=="特急"));
            REQUIRE(before.shown && !before.inside && before.arrow==(fast?Way::Left:Way::Right) && std::abs(before.aheadM-400.)<1.);
            REQUIRE(osaka.inside && osaka.arrow==Way::None && osaka.lit()==(fast?0:1) && std::string(osaka.name())==(fast?"外側線":"内側線"));
            REQUIRE(turn.arrow==(fast?Way::Right:Way::Left) && std::string(nv::joins(turn))==(fast?"列車線":"電車線"));
            REQUIRE(suma.lit()==(fast?2:0) && suma.arrow==Way::None && end.ends && end.aheadM<301.);
        }
        REQUIRE(outer>=3 && inner>=5);
    }
    // Each deck is emitted by one 25 m strip, including at a tile edge.
    // The five surveyed corridors keep their reviewed table; later ones follow it.
    int motorways=0,surveyed=0,later=0,jobs=0;
    std::set<const nav::Landmark*> sights;
    for(const auto& site:rail::GradeSites) {
        int owners=0;
        for(int j=-3;j<=3;++j){
            const double mid=(site.m/25+j)*25.+12.5;
            auto* nearest=rail::nearestGrade(site.key,mid);
            if(nearest==&site && nearest->inStrip(mid))++owners;
        }
        REQUIRE(owners==1);
        REQUIRE(std::isfinite(site.skew) && std::abs(site.skew)<90.);
        const std::string_view key=site.key;
        const bool old=key=="gt" || key=="ng" || key=="na" || key=="un" || key=="ab";
        ++(old?surveyed:later);
        // Bridges never stand on our own viaduct, truss or river span. The
        // Johoku line is a viaduct throughout: there the streets run below it.
        const bool below=key=="jh" && site.kind==rail::Grade::RoadUnder;
        if(!old && !below && key!="uo" && key!="sd")REQUIRE(!rail::cover(key).deck(site.m) && !rail::cover(key).raised(site.m));
        if(site.expressway){
            motorways+=old;
            REQUIRE(site.kind!=rail::Grade::RailOver);
            REQUIRE(rail::nearestGrade(site.key,site.m-12.5));
            REQUIRE(rail::nearestGrade(site.key,site.m+12.5));
        }
    }
    REQUIRE(motorways==17 && surveyed==125 && later>400);
    // The Shinkansen stands on the right at Ueda, before Nagano and at Joetsumyoko.
    float beside=0.f;
    REQUIRE(rail::besideDeck("sn",40000.,1,beside) && beside>10.f && beside<22.f);
    REQUIRE(rail::besideDeck("sn",72000.,1,beside) && beside>9.f && beside<30.f);
    REQUIRE(rail::besideDeck("my",64400.,1,beside) && beside>20.f && beside<40.f);
    for(double m=39300.;m<42000.;m+=25.)REQUIRE(rail::besideDeck("sn",m,1,beside));
    REQUIRE(!rail::besideDeck("sn",40000.,-1,beside) && !rail::besideDeck("sn",10000.,1,beside));
    REQUIRE(rail::throughTruss("sn",63000.) && rail::throughTruss("st",205800.) && rail::throughTruss("my",38430.));
    REQUIRE(!rail::throughTruss("tk",63000.) && !rail::throughTruss("gt",63000.));
    auto* railBridge=rail::nearestGrade("gt",1650.);
    auto* highway=rail::nearestGrade("gt",1830.);
    REQUIRE(railBridge && railBridge->kind==rail::Grade::RailOver);
    REQUIRE(highway && highway->kind==rail::Grade::RoadOver && highway->expressway);
    REQUIRE(!rail::nearestGrade("unknown",1845.));
    std::cout<<std::size(rail::GradeSites)<<" grade-separated sites, "<<motorways<<" expressways"<<std::endl;
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack) && game::appendChiba(*pack) && game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack) && game::hapi::append(*pack) && game::tokyu::append(*pack));
    REQUIRE(game::expansion::append(*pack) && game::extendKosugi(*pack));
    REQUIRE(game::expansion::appendTrials(*pack));
    const auto audit=data::validateScenarioBundle(*pack);
    for(const auto& d:audit.diagnostics)std::cerr<<d.code<<" "<<d.message<<std::endl;
    REQUIRE(audit.ok);
    // Verify all practice shortcuts directly against the built timetable.
    // This test stays available independently of map and landmark coverage.
    if(argc==2 && std::string_view(argv[1])=="--coupling"){
        using Link=game::UnoCoupling;
        std::array<int,Link::tasks.size()> hits{};
        for(const auto& svc:pack->services){
            const int which=Link::task(svc.id);
            if(which<0)continue;
            auto session=game::RunSession::start(pack,data::sha256Hex("coupling"),svc.id,"test");
            REQUIRE(session);
            const auto& path=session->state().resolvedPath();
            int matches=0;
            for(const auto& call:svc.calls){
                const size_t at=size_t(call.vertex);
                REQUIRE(at<path.cumulativeM.size());
                const double m=path.cumulativeM[at];
                if(Link::atStation(svc.id,at,m,0.)!=which)continue;
                REQUIRE(Link::atStation(svc.id,at,m,8.)<0);
                if(which==Link::okayama){
                    REQUIRE(call.nodeId=="tm_okayama" && at+1==path.cumulativeM.size());
                    REQUIRE(session->state().resolvedFormation().cars.size()==7);
                }
                ++matches;
            }
            std::cout<<svc.id<<" matches "<<matches<<std::endl;
            REQUIRE(matches==1);
            ++hits[which];
        }
        for(int count:hits)REQUIRE(count==1);
        return 0;
    }
    for(int style=0;style<=2;++style){
        settings::Record r{},copy{};
        REQUIRE(r.mapStyle==0 && copy.mapStyle==0);
        r.mapStyle=style;
        for(int voice=0;voice<4;++voice){
            r.distanceUnit=style;r.announcementMode=voice;
            REQUIRE(copy.load(r.encode()) && copy.distanceUnit==style && copy.announcementMode==voice);
        }
        REQUIRE(copy.load("preset=0\ntarget_version=2\ncab_map=1\n") && copy.mapStyle==1 &&
            copy.distanceUnit==0 && copy.announcementMode==0);
        REQUIRE(copy.load("preset=0\ndistance_unit=8\nannouncement_mode=12\n") && copy.distanceUnit==0 && copy.announcementMode==0);
        REQUIRE(settings::remaining(1000.,0)=="1.00 km" && settings::remaining(999.999,0)=="999 m");
        REQUIRE(settings::remaining(.2,0)=="1 m" && settings::remaining(0.,0)=="0 m");
        REQUIRE(settings::remaining(1.,1)=="0.001 km" && settings::remaining(12345.,2)=="12345 m");
        REQUIRE(settings::remaining(16599.,0)=="16.60 km");
        REQUIRE(copy.load(r.encode()) && copy.mapStyle==style);
        REQUIRE(copy.load("preset=0\n") && copy.mapStyle==0);
        REQUIRE(copy.load("preset=0\ncab_map=4\n") && copy.mapStyle==0);
    }
    size_t targets=0,stopChecks=0,localCount=0;
    rail::Alignment toEbina,fromEbina;
    std::set<const nav::Crossing*> found;
    int up=0,down=0,fukui=0,reverse=0,branch=0;
    // Finish the other services even if an unrelated corridor fails.
    const auto checkService=[&](const auto& svc)->int{
        context=svc.id;
        auto session=game::RunSession::start(pack,data::sha256Hex("navigation"),svc.id,"test");
        REQUIRE(session);
        const auto& p=session->state().resolvedPath();
        rail::Alignment line;line.reset(p,false,svc.serviceClass=="so_trial_3");
        if(const auto* b=game::expansion::serviceInfo(svc.id)){
            ++branch;
            if(line.Branch.info!=b)std::cerr<<svc.id<<" "<<p.id<<std::endl;
            REQUIRE(line.Branch.info==b);
            // The airport branch inherits the revised Kurihama to Chiba line.
            const int inherited=b->route==game::expansion::Route::Airport?64810:0;
            REQUIRE(line.Branch.inherited==inherited && line.Branch.at(inherited) && !nav::supported(p));
            // Expansion lines outside the original atlas use the route geometry.
            const bool vectorMap=game::expansion::pilot(b->route) || game::expansion::shonanTrialRoute(b->route);
            REQUIRE((nav::raster::locate(line,p,inherited).x>0.)==!vectorMap);
            const auto& terrain=rail::cover(b->key);
            REQUIRE(terrain.size>0 && 25*terrain.size>=b->length() && 25*(terrain.size-1)<b->length());
            REQUIRE(terrain.centre(-1.)=='.' && terrain.centre(25.*terrain.size)=='.');
            for(int i=0;i<b->count;++i){
                context=svc.id+" "+b->stops[i].id;
                const double station=line.Branch.mark(i);
                REQUIRE(line.Branch.nearest(station)==i);
                const int panel=line.Branch.board(i);
                // Three sheets of 32 plates follow for Shinetsu, three more for Sotetsu through lines.
                const bool se=game::expansion::shinetsuLine(b->route),so=game::expansion::sotokyu(b->route);
                const bool ts=game::expansion::tokaido(b->route),shortLine=game::expansion::local(b->route),lake=game::expansion::kosei(b->route);
                // Shinjuku to Fujisawa shows the plates of the two lines it is joined from.
                const bool joined=game::expansion::freight(b->route);
                const bool city=game::expansion::city(b->route);
                if(vectorMap){
                    REQUIRE(panel==rail::BranchTrack::NoStationPanel || (panel>=-32 && panel<1245));
                    if(panel==rail::BranchTrack::NoStationPanel)REQUIRE(*b->stops[i].name);
                }else REQUIRE(city?panel>=(b->route==game::expansion::Route::OgakiUp?353:640) && panel<1245:joined?(i+1<b->count?panel>=160 && panel<256:std::string_view(game::expansion::TokaidoEastStops[panel-256].id)=="tm_fujisawa"):se?panel>=64 && panel<160:so?panel>=160 && panel<256:ts?panel>=256 && panel<256+279:lake?panel>=576 && panel<617:b->route==game::expansion::Route::JohokuLine?panel>=617 && panel<623:shortLine?panel>=544 && panel<574:panel>=-32 && panel<64);
                const auto plan=line.Branch.station(i);
                const bool twoPairs=b->route==game::expansion::Route::Airport && (i==0 || i==5 || i==7);
                const bool ofuna=b->route==game::expansion::Route::Negishi && std::string_view(b->stops[i].name)=="大船";
                const int maxRoads=twoPairs?4:game::expansion::laned(b->route)?12:ofuna?10:
                    vectorMap?(rail::musashino::viaOmiya(b->route)?8:6):se || so || ts || lake || joined?6:3;
                REQUIRE(plan.roads>=1 && plan.roads<=maxRoads && plan.platforms>0 && plan.faces>0);
                REQUIRE(plan.other>=0 && plan.other<plan.roads);
                if(ofuna)REQUIRE(plan.roads==10 && plan.platforms==5);
                if(twoPairs)REQUIRE(plan.roads==4 && plan.platforms==2 && plan.faces==4 && line.Branch.hasSiding(station,2));
                REQUIRE(std::abs(line.Branch.opposite(station)-plan.tracks[plan.other])<.0001);
                for(int r=0;r<plan.roads;++r)for(int h=0;h<plan.platforms;++h)
                    REQUIRE(std::abs(plan.tracks[r]-plan.slabs[h])>=4.839);
            }
        }
        context=svc.id;
        if(line.sotetsuRoute() || line.fukuiRoute()){
            for(int m=0;m+25<=p.totalLengthM;m+=25){
                const auto before=line.at(m),after=line.at(m+25);
                const double arc=(after.p-before.p).length();
                REQUIRE(arc>24.98 && arc<25.0001);
                REQUIRE(std::abs(after.axis.unrotate(before.axis).degrees())<6.);
                REQUIRE(std::abs(before.axis.length()-1.)<1.e-7);
            }
        }
        if(line.sotetsuRoute()){
            if(line.fromEbina() && !fromEbina.active())fromEbina=line;
            if(!line.fromEbina() && !toEbina.active())toEbina=line;
            const auto& cars=session->state().resolvedFormation().cars;
            const auto layout=game::doors::plan(cars,false,true,10);
            REQUIRE(layout.bays.size()==40 && layout.served==int(cars.size()*4));
            for(int i=0;i<rail::sagami::Count;++i){
                const auto station=line.stationPlan(i);
                const bool two=i==4 || i==7 || i==9 || i==12 || i==16;
                const bool island=i==1 || i==2 || i==13 || i==14 || i==17;
                REQUIRE(station.roads==(i==0?3:two?4:2));
                REQUIRE(station.platforms==(i==0?4:island?1:2));
                REQUIRE(station.faces==(i==0?6:two?4:2));
                REQUIRE(station.tracks[station.own]==0. && station.tracks[station.other]>=4.);
                int near=0;
                for(int j=0;j<station.faces;++j)near+=station.serves(j);
                REQUIRE(near==1);
                const double mark=rail::sagami::stop(i,line.fromEbina());
                REQUIRE(line.rightAtStop(mark)==station.right);
                REQUIRE(p.cumulativeM.at(line.fromEbina()?17-i:i)==mark);
                if(i==4)REQUIRE(line.viaduct(mark)>5.);
                if(i==13)REQUIRE(line.enclosed(mark));
                for(double dm:{-200.,-101.,-8.,0.}){
                    const auto throat=line.stationThroat(mark+dm);
                    REQUIRE(throat.plan.index==i);
                    REQUIRE(std::abs(line.opposite(mark+dm)-station.tracks[station.other])<.001);
                    for(int j=0;j<station.roads;++j)for(int h=0;h<station.platforms;++h)
                        REQUIRE(std::abs(throat.y(j)-station.slabs[h])>=4.839);
                }
                ++stopChecks;
            }
            if(svc.serviceClass=="so_trial_3" || svc.serviceClass=="so_trial_0"){
                double last=line.opposite(-211.);
                for(double m=-210.;m<=24608.;m+=1.){
                    REQUIRE(std::abs(line.opposite(m)-last)<.20);
                    last=line.opposite(m);
                }
            }
        }
        game::RouteGuide g;
        g.build(p,svc,session->state().nodeNames());
        if(line.Locals.count>0){
            REQUIRE(line.Locals.count==4);
            const std::string_view names[]={"幕張本郷","幕張","新検見川","西千葉"};
            for(int k=0;k<4;++k){
                const auto& bay=line.Locals.stations[k];
                REQUIRE(bay.station==k);
                const double journey=line.location(bay.centre);
                const auto* near=g.next(journey-1.);
                REQUIRE(near && near->kind==game::GuideKind::Parallel && near->atM==journey);
                REQUIRE(near->name==names[k]);
                if(k<2 && !line.down)REQUIRE(g.next(near->atM)->name==names[k+1]);
                for(double m=bay.centre-110.;m<=bay.centre+110.;m+=1.){
                    REQUIRE(line.Locals.shift(m,10.5)==0.);
                    REQUIRE(line.Locals.shift(m,14.5)==(k==1?15.36:5.68));
                }
                ++localCount;
            }
        }
        game::PassTiming timer;
        timer.build(g,p,svc);
        // Every name on the navigator has a Latin spelling.
        for(const auto& c:svc.calls){
            const auto name=session->state().nodeNames().find(c.nodeId);
            REQUIRE(name!=session->state().nodeNames().end());
            if(nav::english(name->second).empty()){std::cerr<<name->second<<std::endl;return 1;}
        }
        for(const auto& pt:g.points)if(nav::english(pt.name).empty() && !pt.name.empty()){std::cerr<<pt.name<<std::endl;return 1;}
        // The coupling game opens at the real calls, also of an express.
        if(const int job=game::UnoCoupling::task(svc.id);job>=0){
            int stops=0;
            for(const auto& c:svc.calls)
                stops+=game::UnoCoupling::atStation(svc.id,size_t(c.vertex),p.cumulativeM[size_t(c.vertex)],0.)==job;
            REQUIRE(stops==1);
            ++jobs;
        }
        for(const auto& pt:g.points)if(pt.kind!=game::GuideKind::Pass)REQUIRE(!timer.target(pt.atM));
        for(const auto& pt:timer.points){
            ++targets;
            REQUIRE(timer.target(pt.m) && pt.seconds>timer.origin);
            for(int offset=-2;offset<=2;++offset){
                auto probe=timer;
                const uint64_t tick=uint64_t(pt.seconds-timer.origin+offset)*60;
                probe.observe(pt.m-.1,tick-1,pt.m+.1,tick+1);
                REQUIRE(probe.count==1 && probe.perfect==int(std::abs(offset)<=1) && probe.delta==offset);
                probe.observe(pt.m+.1,tick+1,pt.m+.1,tick+1);
                REQUIRE(probe.count==1);
                probe.observe(pt.m+.1,tick+1,0.,0);
                REQUIRE(probe.last==-1 && probe.count==0);
                probe.observe(0.,0,pt.m+2.,1);
                REQUIRE(probe.count==0);
            }
        }
        auto at=[&](double m){return nav::context(line,p,m);};
        auto isRoad=[&](double m,std::string_view label){
            const auto h=at(m).recent[0];
            return h.road && h.road->label==label && h.at<=m && m-h.at<=400.;
        };
        REQUIRE(!at(-1).recent[0].road && !at(p.totalLengthM+1.).bore.name);
        if(line.fukuiRoute()){
            ++fukui;
            REQUIRE(p.cumulativeM[1]==16600.);
            REQUIRE(!line.rightAtStop(0.) && line.rightAtStop(26300.));
            REQUIRE(!line.rightAtStop(35100.) && !line.rightAtStop(40300.) && line.rightAtStop(54000.));
            REQUIRE(line.height(51790.)==0. && line.height(53200.)>8. && line.height(54000.)>8.);
            REQUIRE(line.height(55810.)==0. && line.pitch(52650.)>0. && line.pitch(55500.)<0.);
            for(double k=53150.;k<53275.;k+=6.25)REQUIRE(std::abs(line.opposite(k)-4.)<.0001);
            REQUIRE(!at(2049.999).bore.name && at(2050.).bore.remaining==13870.);
            REQUIRE(at(8100.).bore.remaining==7820. && at(15919.).bore.remaining==1.);
            REQUIRE(!at(15920.).bore.name && !at(16600.).bore.name);
            REQUIRE(isRoad(1900.,"北陸自動車道"));
            REQUIRE(!at(852.99).recent[0].road && isRoad(999.99,"県道210号 余座若葉線"));
            REQUIRE(at(917.).display(0,917.).metresLeft(917.)==83);
            REQUIRE(at(958.5).display(0,958.5).metresLeft(958.5)==42);
            REQUIRE(at(999.999).display(0,999.999).metresLeft(999.999)==1);
            REQUIRE(at(1000.).recent[0].metresLeft(1000.)==0);
            // Only a moment from the crossing on, at the present speed.
            auto shows=[&](double m,double speed){
                const auto h=at(m);
                for(int r:{0,1})if(h.passing(r,m,speed).road && std::abs(h.passing(r,m,speed).at-1000.)<.001)return true;
                return false;
            };
            REQUIRE(!shows(999.,20.) && shows(1000.,20.) && shows(1029.,20.) && !shows(1031.,20.));
            REQUIRE(shows(1014.,10.) && !shows(1016.,10.) && !shows(1001.,0.));
            REQUIRE(at(2060.).boreShown(20.) && !at(2090.).boreShown(20.) && !at(8100.).boreShown(30.));
            REQUIRE(isRoad(1000.,"国道8号") && at(1000.).recent[1].road->number==210);
            REQUIRE(at(1000.).recent[0].road->number==8 && !at(1000.).recent[0].road->prefectural);
            REQUIRE(isRoad(1400.,"国道8号") && !at(1400.1).recent[0].road);
            REQUIRE(isRoad(10550.,"国道476号") && at(10550.).recent[0].underground);
            REQUIRE(!at(0.).recent[0].road);
            REQUIRE(at(17600.).bore.remaining==538.);
            REQUIRE(at(41000.).recent[0].road);
            REQUIRE(!at(5000.).recent[0].road);
        }
        if(line.sotetsuRoute()){
            const bool east=line.fromEbina();
            if(east)++up;else ++down;
            REQUIRE(line.height(east?21300.:3300.)>8. && line.height(east?22200.:2400.)>8.);
            REQUIRE(line.viaduct(east?20800.:3800.)==0. && line.viaduct(east?22700.:1900.)==0.);
            const auto intersection=at(east?11425.:13175.).recent[0];
            REQUIRE(intersection.road && intersection.road->prefectural && intersection.road->number==40);
            const double road=east?5594.:19006.;
            REQUIRE(isRoad(road,"東名高速道路"));
            REQUIRE(!isRoad(road-.1,"東名高速道路"));
            REQUIRE(!isRoad(road+401.,"東名高速道路"));
            REQUIRE(at(line.yamatoM()).bore.remaining==(east?649.:402.));
            REQUIRE(isRoad(east?7704.:16896.,"国道467号"));
            REQUIRE(!at(0.).bore.name && !at(24600.).bore.name);
            const auto y=line.yardTrack(line.ebinaM(60.),1);
            REQUIRE(east?y<-10.:y>10.);
        }
        if(line.down)++reverse;
        // Probe at exact crossing coordinates, including split legs, and
        // verify that a sub-tile signal cannot be missed on a seek.
        for(size_t i=0;i<p.edgeIds.size();++i){
            std::string_view key=p.edgeIds[i];
            const bool back=key.substr(0,5)=="down_";
            if(back)key.remove_prefix(5);
            auto* leg=game::rapidLeg(key);
            if(leg)key=leg->source;
            for(const auto& row:nav::RoadTable){
                double mark=-1;
                if(line.fukuiRoute() && std::string_view(row.edge)=="hp")mark=row.m;
                else if(line.sotetsuRoute() && std::string_view(row.edge)=="so")mark=line.fromEbina()?24600.-row.m:row.m;
                else if(line.Branch.active() && std::string_view(line.Branch.info->key)==row.edge)
                    mark=row.m+line.Branch.inherited;
                else if(key==row.edge){
                    const double begin=p.cumulativeM[i],end=p.cumulativeM[i+1];
                    double along=row.m-(leg?leg->offset:0);
                    if(key=="e_09c" && end-begin==6400. && row.m>358.){
                        // Independent reverse interpolation from the unchanged far end.
                        along=std::nextafter(6400.-(1590.-row.m)*(6400.-358.)/(1590.-358.),back?0.:6400.);
                    }
                    mark=back?end-along:begin+along;
                }
                if(mark<p.cumulativeM[i] || mark>=p.cumulativeM[i+1])continue;
                const auto h=at(mark+1.e-7);
                REQUIRE(h.recent[0].road==&row || h.recent[1].road==&row);
                if(mark>0.1){
                    const double before=mark-.05;
                    const auto close=at(before);
                    const auto next=close.display(0,before);
                    REQUIRE(next.road && std::abs(next.at-mark)<.001 && next.metresLeft(before)==1);
                }
                found.insert(&row);
            }
        }
        for(double m=0.;m<p.totalLengthM;m+=129.25){
            const auto h=at(m);
            REQUIRE(bool(h.bore.name)==line.enclosed(line.location(m)));
            if(h.bore.name)REQUIRE(h.bore.fraction>=0. && h.bore.fraction<=1. && h.bore.remaining>=0.);
            for(int r=0;r<2;++r){
                const auto notice=h.display(r,m);
                if(!notice.road)continue;
                REQUIRE(notice.at>=m-85. && notice.at<=m+600.);
                if(notice.at<=m)REQUIRE(notice.metresLeft(m)==0);
                else REQUIRE(notice.metresLeft(m)>0 && notice.metresLeft(m+1.)<notice.metresLeft(m));
            }
            if(h.recent[1].road)REQUIRE(h.recent[0].road && h.recent[1].at<=h.recent[0].at);
            if(h.mark){REQUIRE(h.markAt<=m && m-h.markAt<=400. && h.mark->english[0]);sights.insert(h.mark);}
            const nav::View view(line,m,p.totalLengthM,p.totalLengthM,nav::supported(p));
            REQUIRE((view.marker(m)-nav::Point{81.,84.}).length()<.01);
            if(line.Branch.active() || line.sotetsuRoute() || line.fukuiRoute()){
                const nav::View real(line,m,p.totalLengthM,p.totalLengthM,nav::supported(p),0.,&p);
                const bool vectorMap=line.Branch.active() && (game::expansion::pilot(line.Branch.kind()) ||
                    game::expansion::shonanTrialRoute(line.Branch.kind()));
                if(vectorMap)REQUIRE(!real.rasterPath && (real.focus-view.focus).length()<.001);
                else REQUIRE(real.rasterPath==&p && real.focus.x>0.);
                REQUIRE((real.marker(m)-nav::Point{81.,84.}).length()<.01);
                REQUIRE(std::abs(real.direction.length()-1.)<.001);
                if(!vectorMap)REQUIRE(real.point(std::max(m-10.,0.)).x>0.);
            }
        }
        return 0;
    };
    int broken=0;
    for(const auto& svc:pack->services)broken+=checkService(svc);
    context="all services";
    if(broken)std::cerr<<broken<<" navigation service failures"<<std::endl;
    REQUIRE(!broken);
    std::cout<<"pass timing: "<<targets<<" targets checked, five offsets each"<<std::endl;
    std::cout<<"Sotetsu: "<<stopChecks<<" platform layouts, door faces and approaches"<<std::endl;
    REQUIRE(stopChecks==34*18);
    REQUIRE(toEbina.active() && fromEbina.active());
    const auto end=toEbina.at(24600.);
    const auto backwards=end.axis*(-1.);
    for(int i=0;i<=9840;++i){
        const auto a=toEbina.at(24600.-2.5*i),b=fromEbina.at(2.5*i);
        REQUIRE((end.p+(b.p-fromEbina.at(0).p).rotate(backwards)-a.p).length()<.0001);
        REQUIRE((b.axis.rotate(backwards)+a.axis).length()<1.e-6);
    }
    std::cout<<"Sotetsu: both centre lines match at 9841 points"<<std::endl;
    std::cout<<"Sobu local platforms: "<<localCount<<" parallel positions"<<std::endl;
    REQUIRE(localCount>=4);
    REQUIRE(targets>0);
    REQUIRE(branch==game::expansion::Count+int(std::size(game::expansion::Trials)));
    REQUIRE(up==17 && down==17 && fukui==2 && reverse>0);
    for(const auto& row:nav::RoadTable)if(!found.count(&row))std::cerr<<"missing "<<row.edge<<" "<<row.m<<" "<<row.label<<"\n";
    std::cout<<"navigation: "<<found.size()<<"/"<<std::size(nav::RoadTable)<<" roads, "<<up<<" to Yokohama, "<<down<<" to Ebina, "<<fukui<<" Fukui, "<<reverse<<" reverse"<<std::endl;
    REQUIRE(found.size()==std::size(nav::RoadTable));
    for(const auto& row:nav::LandmarkTable)if(!sights.count(&row))std::cerr<<"unseen "<<row.edge<<" "<<row.m<<" "<<row.label<<"\n";
    std::cout<<"sights: "<<sights.size()<<"/"<<std::size(nav::LandmarkTable)<<", coupling jobs "<<jobs<<std::endl;
    REQUIRE(sights.size()==std::size(nav::LandmarkTable) && jobs==int(game::UnoCoupling::tasks.size()));
}
