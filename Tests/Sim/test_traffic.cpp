#include "TrafficPlan.h"
#include "PassingStock.h"
#include "KanagawaTraffic.h"
#include "Data/OTDataValidator.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
using namespace ot::data;
using namespace ot::traffic;

int main() {
    int pass=0,fail=0;
    auto check=[&](bool b,const char* name) {
        std::cout<<(b?"PASS ":"FAIL ")<<name<<'\n';
        if (b) ++pass;else ++fail;
    };
    std::ifstream f(OT_REPO_ROOT "/Data/Routes/yokosuka_sobu_network.json");
    std::ostringstream raw;raw<<f.rdbuf();ScenarioBundle data;std::vector<Diagnostic> diags;
    if (!loadScenarioBundleFromJson(raw.str(),data,diags))return 2;
    auto paths=validateScenarioBundle(data).resolvedPaths;
    std::set<std::string> ids;
    for (int i=0;i<Count;++i) {
        const auto& t=Types[i];
        ids.insert(t.id);
        int cnt[Roles]={};
        for (int j=0;j<t.count;++j) ++cnt[role(i,j)];
        check(cnt[Front]==((!i || i==Sunrise || i==Tokai)?2:1) && cnt[Rear]==cnt[Front] &&
              cnt[Double]==(i?0:2) && cnt[Six]==((i==3||i==6||i==Keihin209||i==Yokohama205)?1:0),t.id);
    }
    check(ids.size()==29,"unique passing families");
    check(Types[Keihin209].count==10 && Types[KeihinWide].count==10 &&
          Types[Keihin233].count==10 && Types[Yokohama205].count==8 &&
          Types[Yokohama233].count==8,"Kanagawa consist sizes");
    check(shell(Keihin209,5)==Six && shell(Keihin209,4,true)==Six &&
          shell(Yokohama205,1)==Six && shell(Yokohama205,6,true)==Six &&
          shell(KeihinWide,5)==Coach && shell(Keihin233,5)==Coach &&
          shell(Yokohama233,1)==Coach,"specific six-door cars reverse with the train");
    for(bool down:{false,true}) {
        int gear=0,fold=0;
        for(int id=Keihin209;id<=Yokohama233;++id) {
            for(int n=0;n<Types[id].count;++n) {
                int index=down?Types[id].count-1-n:n;
                const auto equipment=ot::stock::equipment(ot::stock::drivable+id,index);
                size_t parts=0;
                visitRoof(id,n,down,[&](RoofPart item){
                    if(parts>=equipment.size() || item.kind!=gearFor(equipment[parts]))gear=-1000;
                    ++parts;++gear;fold+=int(item.kind==FoldSingle);
                });
                if(parts!=equipment.size())gear=-1000;
            }
        }
        check(gear==13 && fold==2,"Kanagawa pantographs by physical car");
    }
    const KanagawaTraffic empty(ResolvedPath{},false);
    check(empty.train(19778).family<0 && !empty.usesTrack(19500),"no trains on missing route");
    if(!paths.empty()) {
        const KanagawaTraffic legacy(paths.front(),false);
        check(legacy.ofuna==19500. && legacy.yokohama==25500. &&
              legacy.train(19778.).family==Keihin209 &&
              legacy.train(25848.).family==Yokohama205,"old through route anchors");
    }
    Sightings book;
    check(book.total()==Count-2 && book.step(Keikyu,true)==Boso233 && book.step(Boso233,false)==Keikyu,"hidden at launch");
    book.pass(Sunrise,150);book.pass(Tokai,-161);
    check(book.total()==Count-2 && !book.allow(Sunrise) && !book.allow(Tokai),"no early reveal");
    book.pass(Tokai,10);
    check(book.total()==Count-1 && book.step(Keikyu,true)==Tokai && book.ordinal(Tokai)==20,"express seen");
    book.pass(Sunrise,5);book.pass(Sunrise,0);
    check(book.total()==Count && book.ordinal(NaritaExpress)==23 && book.step(Keikyu,true)==Sunrise,"both seen once");
    check(role(0,3)==Double && role(0,4)==Double && role(0,9)==Rear && role(0,10)==Front,"E231 suburban 10+5");
    check(role(3,4)==Six && role(6,4)==Six && role(4,4)==Coach,"six door allocations");
    check(std::string(Types[5].id)=="209900" && std::string(Types[6].id)=="E231900","prototypes are independent");
    check(make(0,2,0,22).length==300 && make(13,1,0,22).length==40,"formation lengths");
    check(!make(0,2,-500,22).visible() && make(0,2,-349,22).visible(),"clear only after rear");
    check(!make(0,2,501,22).visible() && make(0,2,402,22).visible(),"preload before render");
    check(make(0,2,10,22).track()==10.5f && make(12,1,10,25).track()==4.f,"separate rail centres");
    check(!at({},1,1).visible(),"empty import has no traffic");
    check(!make(Count,1,0,0).visible(),"invalid prototype");
    bool prototype=false;
    for(int id=0;id<Count;++id)if(std::string(Types[id].id)=="E231900"){
        const auto* item=newer(id);
        prototype=item && std::string(item->mesh)=="S2319" && std::string(item->board)=="Return";
    }
    check(prototype,"E231-900 uses prototype body and Chiba board");
    for(bool down:{false,true}){
        for(int i=0;i<14;++i){
            const auto actual=piece(Sunrise,i,down);
            const auto offset=i%7;
            const Piece expected=i==0?PEnd:i==13?PRear:i==6 || i==7?PIdle:
                offset==3?PDeluxe:offset==2?(down?PNobi:PPan):offset==4?(down?PPan:PNobi):PMid;
            check(actual==expected,"285: 7+7 directional sleeper order and dark inner cabs");
            const bool end=offset==0 || offset==6;
            const auto& datum=end?Newer[Sunrise].end:Newer[Sunrise].mid;
            const int model=ot::game::expansion::stock(TrainSeries::Series285);
            const auto& driven=ot::game::BranchGeometry[model][end?0:1];
            const double scale=carPitchM(Sunrise,i)/20.;
            check(std::abs(datum.halfWidth-driven.halfWidth)<.00001 &&
                  std::abs(datum.leaf*scale-driven.leaf)<.00001 &&
                  std::abs(datum.doors[0]*scale-driven.doors[0])<.00001 &&
                  datum.portals==1 && ot::game::singleLeaf(datum),
                  "285: passing door planes and spans agree with the driven set");
            const auto prior=piece(Sunrise,i,down,true);
            check(prior!=PNobi && prior!=PDeluxe,"old package probe must not request new 285 assets");
        }
    }
    bool complete=true,lit=true;
    int sculpted=0;
    for(int id=0;id<Count;++id)if(const auto* item=newer(id)){
        ++sculpted;
        for(bool down:{false,true}){
            int first=0,last=0;
            for(int k=0;k<Types[id].count;++k){
                const auto part=piece(id,k,down);
                if(role(id,k)==Double){complete=complete && id==0 && part==(k==3?PGreen4:PGreen5);continue;}
                first+=part==PEnd;last+=part==PRear;
                complete=complete && (part!=PMid || item->middle) && (part!=PPan || item->collector) && (part!=PIdle || item->idle);
            }
            lit=lit && first==1 && last==1;
        }
        // The expresses with one wide leaf have their own doors on every kind of car.
        const bool one=item->end.leaf>.66f;
        complete=complete && item->end.portals>=(one?1:2) && (one || item->mid.portals==item->end.portals) && item->end.halfWidth>1.35f;
    }
    check(sculpted==26 && complete,"passing families have every sculpted piece");
    check(lit,"one lit head and one lit tail per train, none at a joint");
    const auto& p=paths.at(0);
    check(area(p,0)==Corridor::None && area(p,39800)==Corridor::None,"no parallel in Kurihama and Tokyo bore");
    check(area(p,21000)==Corridor::Tokaido && area(p,27000)==Corridor::Keihin,"separate eastern corridors");
    check(area(p,46000)==Corridor::Sobu && area(p,50300)==Corridor::Tozai,"Sobu and Metro windows");
    std::set<int> seen;
    bool valid=true;
    for (const auto& path:paths) {
        for (double x=0;x<path.cumulativeM.back();x+=500) {
            for (int t=0;t<30000;t+=300) {
                auto a=at(path,x,t);
                if (a.visible()) {
                    seen.insert(a.family);
                    valid=valid && a.tone>=0 && a.tone<4 && a.length>0 && a.speed>0;
                }
            }
        }
    }
    check(seen.size()==15 && seen.count(Sobu235) && seen.count(Keihin233) && seen.count(5) && !seen.count(1) && valid,"15 through-service families reachable; separate Shinagawa family");
    auto a=at(p,22100,0);
    check(a.visible() && a.direction==2,"east corridor opposite track");
    auto b=at(p,22100,60);
    check(b.family==a.family && a.distance-b.distance==22.5f,"head moves with 60 Hz simulation");
    auto c=at(p,22120,60);
    check(c.family==a.family && a.distance-c.distance==42.5f,"closing rate includes both trains");
    auto d=at(p,22100,0);
    check(d.family==a.family && d.distance==a.distance,"identical tape seek");
    auto e=at(p,21999.75,0),k=at(p,22000.25,0);
    check(e.family>=0 && e.family==k.family && e.distance-k.distance==.5f,"continuous at 500 metre boundary");
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
