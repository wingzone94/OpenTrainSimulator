#include "GroundLevel.h"
#include "BranchTerrain.h"
#include "Transfers.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace ex=ot::game::expansion;
namespace rail=ot::rail;
using R=ex::Route;
using Name=std::string_view;
#define CHECK_KS(test) do { if(!(test)){std::cerr<<key<<" "<<station<<" line "<<__LINE__<<" "<<#test<<'\n';return 1;} }while(false)

static bool changes(Name at,Name line,Name service={}){
    const auto links=ot::game::connections(at,"",service);
    for(int i=0;i<links.count;++i)if(line==links.lines[i].name)return true;
    return false;
}
int main(){
    const std::vector<Name> coast={"名古屋","八田","春田","蟹江","永和","弥富","長島","桑名","朝日","富田",
        "富田浜","四日市","南四日市","河原田","河曲","加佐登","井田川","亀山"};
    const std::vector<Name> mountain={"亀山","関","加太","柘植","新堂","佐那具","伊賀上野","島ヶ原","月ヶ瀬口","大河原","笠置","加茂"};
    const std::vector<Name> west={"加茂","木津","平城山","奈良","郡山","大和小泉","法隆寺","王寺","三郷",
        "河内堅上","高井田","柏原","志紀","八尾","久宝寺","加美","平野","東部市場前","天王寺","新今宮","今宮","JR難波"};
    const std::vector<Name> rapid={"名古屋","桑名","四日市","南四日市","河原田","河曲","加佐登","井田川","亀山"};
    const std::vector<Name> kasuga={"名古屋","桑名","四日市","亀山","柘植","伊賀上野","奈良"};
    const std::vector<Name> yamato={"加茂","木津","平城山","奈良","郡山","大和小泉","法隆寺","王寺","久宝寺","天王寺"};
    Name key,station;
    int routes=0;
    for(const auto& c:ex::Pilots){
        if(c.route<R::PilotZE || c.route>R::PilotZR)continue;
        key=c.key;
        const int n=int(c.route)-int(R::PilotZE);
        const int pair=n/2;
        const bool back=n%2;
        const auto where=[&](double x){return back?c.length()-x:x;};
        rail::BranchTerrain track;
        ot::data::ResolvedPath path;path.id=std::string("p_b3_")+c.key;
        track.load(path);
        CHECK_KS(track.info==&c && track.profile);
        const auto& land=rail::cover(key);
        std::vector<Name> actual;
        for(int i=0;i<c.count;++i){
            const auto& stop=c.stops[i];
            station=stop.name;
            if(stop.arrive>=0)actual.push_back(station);
            const auto label=rail::regionalBoardName(station,stop.id);
            CHECK_KS(label && *label);
            if(station=="三郷")CHECK_KS(Name(stop.id)=="rc4_zi_sango" && Name(label)=="Sango");
            const auto p=track.station(i);
            CHECK_KS(p.roads>=2 && p.platforms>=1);
            int faces=0;
            for(int h=0;h<p.faces;++h)if(p.serves(h))++faces;
            CHECK_KS(faces==1 && std::abs(track.opposite(stop.m)-p.tracks[p.other])<.001);
            if(station=="亀山")CHECK_KS(p.roads==5 && p.platforms==3);
            if(station=="加茂"){
                CHECK_KS(p.roads==3 && p.platforms==2);
                if(pair==1)CHECK_KS(p.tracks[2]<0. && p.right==!back);
            }
            if(station=="笠置" || station=="新堂")CHECK_KS(p.right && p.platforms==1);
            if(station=="木津" || station=="久宝寺" || station=="JR難波")CHECK_KS(p.roads==4 && p.platforms==2);
            if(station=="奈良" || station=="王寺")CHECK_KS(p.roads==5 && p.platforms==3);
        }
        auto expected=pair==0?coast:pair==1?mountain:pair==2?west:pair==3?rapid:pair==4?kasuga:yamato;
        if(pair==5)expected.insert(expected.end(),{"新今宮","今宮","JR難波"});
        if(back)std::reverse(expected.begin(),expected.end());
        CHECK_KS(actual==expected);
        int blocks=0;
        for(int m=0;m<c.length();){
            const auto& leg=ex::pilotLeg(c.route,m);
            CHECK_KS(leg.route==c.route && leg.start==m && leg.end>m && leg.end<=c.length());
            CHECK_KS(leg.wired==(Name(leg.section)!="kb"));
            CHECK_KS((Name(leg.section)=="kc")==(Name(ex::lineAt(c.route,m))=="大和路線（関西本線）"));
            m=leg.end;
            ++blocks;
        }
        CHECK_KS(blocks>=c.count-1);
        if(pair==0 || pair==3 || pair==4){
            CHECK_KS(!c.single(where(500.)) && c.single(where(2700.)));
            CHECK_KS(c.single(where(13300.)) && !c.single(where(14300.)) && c.single(where(15400.)));
            CHECK_KS(!c.single(where(18200.)) && c.single(where(25000.)) && !c.single(where(28000.)));
            CHECK_KS(c.single(where(32500.)) && !c.single(where(34600.)) && c.single(where(38900.)));
            CHECK_KS(!c.single(where(42200.)) && c.single(where(47000.)));
            CHECK_KS(land.wet(where(18200.)) && land.wet(where(21700.)));
            CHECK_KS(c.bands==(pair==4?3:2));
        }
        if(pair==1 || pair==4){
            const double start=pair==1?0.:60350.;
            const double kizu=where(start+51550.);
            CHECK_KS(land.wet(kizu) && c.single(kizu) && track.opposite(kizu)==0.);
            const double heights[]={2.85,7.7,7.7,7.7,2.85,0.,0.};
            for(int strip=0;strip<7;++strip){
                const double m=where(start+51487.5+25.*strip);
                const double x=rail::kansai::chain(c.route,c.length(),m);
                CHECK_KS(land.wet(m) && rail::kansai::kizu(x));
                CHECK_KS(rail::kansai::kizuHeight(x)==heights[strip]);
            }
            bool bore=false;
            track.tunnels([&](rail::RegionBore b){bore|=b.contains(where(start+17300.));});
            CHECK_KS(bore);
        }
        if(pair==4){
            CHECK_KS(c.stops[c.count-1].arrive==(back?7800:7680));
            const auto at=ex::stopAt(c.stops,c.count,"rc4_ze_908");
            const auto& kame=c.stops[track.nearest(at)];
            CHECK_KS(kame.depart-kame.arrive==(back?60:120));
        }
        if(pair==2 || pair>=5){
            CHECK_KS(c.single(where(3000.)) && !c.single(where(7200.)));
            bool bore=false;
            track.tunnels([&](rail::RegionBore b){bore|=b.contains(where(c.length()-100.));});
            CHECK_KS(bore==(pair!=6));
            if(pair!=6){
                const auto at=[&](double d){return where(c.length()-d);};
                CHECK_KS(std::abs(track.level(0.))<.001);
                CHECK_KS(track.level(at(1525.))-track.level(at(0.))>14.);
                CHECK_KS(rail::ground::drop(track,at(800.))<1.);
                CHECK_KS(rail::ground::drop(track,at(1400.))==7.6);
                for(int d=0;d<1500;d+=25)CHECK_KS(std::abs(track.level(at(d))-track.level(at(d+25)))<=.626);
            }
        }
        ++routes;
    }
    CHECK_KS(routes==14 && Name(rail::regionalBoardName("三郷","rc4_z6_585"))=="Misato");
    CHECK_KS(changes("rc4_ze_908","関西本線・加茂方面") && changes("rc4_zg_1285","関西本線・亀山方面"));
    CHECK_KS(changes("rc4_ze_908","関西本線・加茂方面","svc_b3_zk_0") && !changes("rc4_ze_908","関西本線・名古屋方面","svc_b3_zk_0"));
    CHECK_KS(changes("rc4_ze_908","関西本線・名古屋方面","svc_b3_zh_0") && !changes("rc4_ze_908","関西本線・加茂方面","svc_b3_zh_0"));
    CHECK_KS(changes("rc4_zg_1285","大和路線（関西本線）","svc_b3_zg_0") && !changes("rc4_zg_1285","関西本線・亀山方面","svc_b3_zg_0"));
    CHECK_KS(changes("rc4_zg_1285","関西本線・亀山方面","svc_b3_zr_0") && !changes("rc4_zg_1285","大和路線（関西本線）","svc_b3_zr_0"));
    CHECK_KS(changes("rc4_zi_740","地下鉄四つ橋線") && changes("rc4_zi_532","近鉄道明寺線"));
    CHECK_KS(changes("rc4_ze_288","名鉄尾西線") && changes("rc4_ze_0","あおなみ線"));
    std::cout<<routes<<" Kansai paths checked\n";
    return 0;
}
