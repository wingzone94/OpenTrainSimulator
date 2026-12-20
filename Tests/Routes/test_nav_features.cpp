#include "NavFeatures.h"
#include "PassTiming.h"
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
#define REQUIRE(x) do { if(!(x)){std::cerr<<"failure line "<<__LINE__<<" "<<#x<<std::endl;return 1;} }while(false)
int main(){
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    REQUIRE(game::appendTokyo(*pack) && game::appendChiba(*pack) && game::appendDown(*pack));
    REQUIRE(game::sotetsu::append(*pack) && game::hapi::append(*pack) && game::tokyu::append(*pack));
    REQUIRE(data::validateScenarioBundle(*pack).ok);
    for(int style=0;style<=2;++style){
        settings::Record r{},copy{};
        r.mapStyle=style;
        REQUIRE(copy.load(r.encode()) && copy.mapStyle==style);
        REQUIRE(copy.load("preset=0\n") && copy.mapStyle==0);
        REQUIRE(copy.load("preset=0\ncab_map=4\n") && copy.mapStyle==0);
    }
    size_t targets=0;
    std::set<const nav::Crossing*> found;
    int up=0,down=0,fukui=0,reverse=0;
    for(const auto& svc:pack->services){
        auto session=game::RunSession::start(pack,data::sha256Hex("navigation"),svc.id,"test");
        REQUIRE(session);
        const auto& p=session->state().resolvedPath();
        rail::Alignment line;line.reset(p);
        game::RouteGuide g;
        g.build(p,svc,session->state().nodeNames());
        game::PassTiming timer;
        timer.build(g,p,svc);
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
            REQUIRE(!at(2049.999).bore.name && at(2050.).bore.remaining==13870.);
            REQUIRE(at(8100.).bore.remaining==7820. && at(15919.).bore.remaining==1.);
            REQUIRE(!at(15920.).bore.name && !at(16600.).bore.name);
            REQUIRE(isRoad(1900.,"北陸自動車道"));
            REQUIRE(!at(852.99).recent[0].road && isRoad(999.99,"県道210号 余座若葉線"));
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
                else if(key==row.edge)mark=back?p.cumulativeM[i+1]-row.m+(leg?leg->offset:0):
                                                p.cumulativeM[i]+row.m-(leg?leg->offset:0);
                if(mark<p.cumulativeM[i] || mark>=p.cumulativeM[i+1])continue;
                const auto h=at(mark);
                REQUIRE(h.recent[0].road==&row || h.recent[1].road==&row);
                found.insert(&row);
            }
        }
        for(double m=0.;m<p.totalLengthM;m+=129.25){
            const auto h=at(m);
            REQUIRE(bool(h.bore.name)==line.enclosed(line.location(m)));
            if(h.bore.name)REQUIRE(h.bore.fraction>=0. && h.bore.fraction<=1. && h.bore.remaining>=0.);
            if(h.recent[1].road)REQUIRE(h.recent[0].road && h.recent[1].at<=h.recent[0].at);
            const nav::View view(line,m,p.totalLengthM,p.totalLengthM,nav::supported(p));
            REQUIRE((view.marker(m)-nav::Point{81.,84.}).length()<.01);
        }
    }
    std::cout<<"pass timing: "<<targets<<" targets checked, five offsets each"<<std::endl;
    REQUIRE(targets>0);
    REQUIRE(up==17 && down==17 && fukui==2 && reverse>0);
    for(const auto& row:nav::RoadTable)if(!found.count(&row))std::cerr<<"missing "<<row.edge<<" "<<row.m<<" "<<row.label<<"\n";
    std::cout<<"navigation: "<<found.size()<<"/"<<std::size(nav::RoadTable)<<" roads, "<<up<<" to Yokohama, "<<down<<" to Ebina, "<<fukui<<" Fukui, "<<reverse<<" reverse"<<std::endl;
    REQUIRE(found.size()==std::size(nav::RoadTable));
}
