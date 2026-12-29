#undef NDEBUG
#include "Transfers.h"
#include "Announcement.h"
#include "PassingServices.h"
#include <cassert>
#include <iostream>
#include <set>
#include <string_view>
using namespace ot::game;
using namespace ot::traffic;

bool includes(Interchange r,std::string_view line) {
    for(int i=0;i<r.count;++i)if(r.lines[i].name==line)return true;
    return false;
}
int main() {
    std::set<std::string_view> called;
    int count=0;
    for(const auto& station:ot::audio::stations) {
        assert(called.insert(station.id).second);
        const auto r=connections(station.id,"");
        assert(r.count>=0 && r.count<=10);
        if(station.change)assert(r.count>0);
        if(r.count)++count;
        std::set<std::string_view> lines;
        for(int i=0;i<r.count;++i)assert(r.lines[i].name && lines.insert(r.lines[i].name).second && r.lines[i].rgb<=0xffffff);
    }
    for(size_t i=1;i<std::size(RegionalTransfers);++i)
        assert(RegionalTransfers[i-1].call<RegionalTransfers[i].call);
    assert(count>=400 && connections("not_a_real_stop","").count==0);
    assert(includes(connections("tm_nagoya",""),"関西本線"));
    assert(includes(connections("hp_fukui",""),"北陸新幹線"));
    assert(includes(connections("tq_musashikosugi",""),"横須賀線"));
    assert(includes(connections("cc_nagano",""),"北陸新幹線"));
    assert(includes(connections("un_chayamachi",""),"瀬戸大橋線"));
    const auto east=connections("sk_hazawa","","svc_b3_ek_kawagoe_e233");
    assert(includes(east,"相鉄新横浜線") && !includes(east,"JR線直通"));
    const auto tok=connections("sk_hazawa","","svc_b3_eo_ogawa_5050");
    assert(includes(tok,"JR線直通") && !includes(tok,"相鉄新横浜線"));
    assert(!includes(connections("chiba","narita_airport"),"総武本線・成田線"));
    assert(includes(connections("chiba","kimitsu"),"外房線"));
    for(int n=1;n<=10;++n){
        const auto first=transferPage(n,0),second=transferPage(n,240);
        assert(first.first==0 && first.limit<=first.capacity && second.limit<=n);
        if(n>4)assert(first.total==2 && first.limit==second.first && second.limit==n && first.capacity==second.capacity);
    }
    assert(connectsSoon(true,true,400) && !connectsSoon(true,true,401) && !connectsSoon(false,true,400));
    TransferClock clock;
    assert(clock.elapsed(1,1,4,100)==0 && clock.elapsed(1,1,4,340)==240 && clock.elapsed(1,1,5,340)==0);

    // A generic 209-900 must not appear either in the separate Shinagawa
    // corridor, or with its tail extending from another corridor into it.
    ot::data::ResolvedPath path;
    path.edgeIds={"e_09a","e_09b","e_09c","e_09d"};
    path.cumulativeM={0,3750,4960,6500,8000};
    path.vertexNodeIds={"yokohama","shin_kawasaki","musashi_kosugi","nishi_oi","shinagawa"};
    path.totalLengthM=8000.;
    assert(area(path,7100)==Corridor::KeihinShinagawa && parallel(area(path,7100)));
    assert(select(Corridor::KeihinShinagawa,0)<0 && select(Corridor::Keihin,0)==5);
    for(double m=6500.;m<8000.;m+=50.)for(uint64_t t=0;t<20000;t+=120)
        assert(at(path,m,t).family!=5);
    // A scheduled station call uses its departure; an express interpolates
    // between the surrounding calls, not the player's current position.
    ot::data::Service svc;
    auto call=[](int v,int a,int d){ot::data::Call c;c.vertex=v;c.arrS=a;c.depS=d;return c;};
    svc.calls={call(0,100,100),call(2,300,330),call(4,450,450)};
    assert(City::kosugiTime(path,svc)==230.);
    svc.calls={call(0,100,100),call(4,500,500)};
    assert(City::kosugiTime(path,svc)==248.);
    City city(path);
    for(bool down:{false,true}){
        const auto m=city.kosugi+(down?-300.:300.);
        const auto a=kosugiMeet(city,m,29.,down),b=kosugiMeet(city,m,30.,down);
        assert(a.family==Sotetsu && b.family==Sotetsu && a.distance-b.distance==18.);
        const auto c=kosugiMeet(city,m+(down?-20.:20.),30.,down);
        assert(c.family==Sotetsu && b.distance-c.distance==20.);
    }
    assert(City::deckY(265.)==-14. && City::deckZ(265.)==1.5);
    assert(City::deckY(1600.)==2. && City::deckZ(1600.)>9.);
    assert(City::deckRail(1600.,4.)==City::deckZ(1600.)+4.);
    for(double x=550.;x<2675.;x+=1.)assert(std::abs(City::deckZ(x+1.)-City::deckZ(x))<.04);
    std::cout<<"PASS "<<called.size()<<" station IDs; "<<count<<" call IDs with transfer guidance; traffic and deck regression checks\n";
}
