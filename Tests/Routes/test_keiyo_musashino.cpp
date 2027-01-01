#include "GroundLevel.h"
#include "BranchTerrain.h"
#include "Transfers.h"
#include <cmath>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace ex=ot::game::expansion;
namespace rail=ot::rail;
using R=ex::Route;
using Name=std::string_view;
#define CHECK_JM(test) do { if(!(test)){std::cerr<<key<<" "<<station<<" line "<<__LINE__<<" "<<#test<<'\n';return 1;} }while(false)

static bool guide(Name at,Name service,Name target){
    const auto guide=ot::game::connections(at,"",service);
    for(int i=0;i<guide.count;++i)if(target==guide.lines[i].name)return true;
    return false;
}
int main(){
    const std::vector<Name> jm={"府中本町","北府中","西国分寺","新小平","新秋津","東所沢","新座","北朝霞",
        "西浦和","武蔵浦和","南浦和","東浦和","東川口","南越谷","越谷レイクタウン","吉川","吉川美南",
        "新三郷","三郷","南流山","新松戸","新八柱","東松戸","市川大野","船橋法典","西船橋"};
    const std::vector<Name> dream={"市川塩浜","新浦安","舞浜","葛西臨海公園","新木場","東京"};
    const std::vector<Name> kaihin={"南船橋","新習志野","幕張豊砂","海浜幕張"};
    const std::vector<Name> omiya={"八王子","豊田","日野","立川","国立","新小平","新秋津","東所沢","新座","北朝霞","大宮"};
    constexpr int counts[]={25,25,19,19,18,18,26,26,30,30,11,11,30,30};
    Name key,station;
    int tested=0,boards=0;
    for(const auto& c:ex::Pilots){
        key=c.key;
        if(c.route>R::PilotZD && c.route<R::PilotQ0)continue;
        for(int i=0;i<c.count;++i){
            station=c.stops[i].name;
            const auto label=rail::regionalBoardName(station);
            CHECK_JM(label && *label && Name(label).find("rc4_")==Name::npos);
            for(auto p=label;*p;++p)CHECK_JM(*p>=32 && *p<127);
            ++boards;
        }
        if(c.route>R::PilotZD)continue;
        const int n=int(c.route)-int(R::PilotZ0);
        rail::BranchTerrain track;
        ot::data::ResolvedPath path;path.id=std::string("p_b3_")+c.key;
        track.load(path);
        CHECK_JM(track.info==&c && track.profile);
        std::vector<Name> calls;
        for(int i=0;i<c.count;++i){
            const auto& stop=c.stops[i];
            const bool called=stop.arrive>=0;
            station=stop.name;
            if(called)calls.push_back(station);
            const auto p=track.station(i);
            const auto m=track.mark(i);
            CHECK_JM(track.nearest(m)==i);
            CHECK_JM(std::abs(track.opposite(m)-p.tracks[p.other])<.001);
            for(int j=1;j<p.roads;++j){
                const double y=j>p.other?track.outsidePilotRoad(m,i,p,j):j==p.other?track.opposite(m):track.siding(m,j);
                CHECK_JM(std::abs(y-p.tracks[j])<.001);
                for(int h=0;h<j;++h)CHECK_JM(std::abs(y-p.tracks[h])>=3.999);
            }
            int served=0;
            for(int h=0;h<p.faces;++h)if(p.serves(h))++served;
            const bool bypass=!called && (station=="葛西臨海公園" || station=="西浦和" || station=="与野" || station=="さいたま新都心");
            CHECK_JM(served==(bypass?0:1));
            if(called)CHECK_JM(track.right(m)==p.right);
            if(station=="新浦安")CHECK_JM(p.platforms==2 && p.roads==4 && p.right==(n==5));
            if(station=="千葉みなと")CHECK_JM(p.faces==3 && p.right==(n%2==0));
            if(station=="海浜幕張")CHECK_JM(p.roads==4 && p.platforms==2 && p.right==(n!=12));
            if(station=="誉田")CHECK_JM(p.other==1 && p.faces==3 && p.right==(n%2!=0));
            if(station=="北府中" || station=="北朝霞" || station=="東川口" || station=="船橋法典" || station=="日野")
                CHECK_JM(p.right && p.platforms==1 && p.roads==2);
            if(station=="西国分寺" || station=="新秋津" || station=="東浦和" || station=="南流山" || station=="市川大野")
                CHECK_JM(!p.right && p.roads==3 && p.faces==2 && p.other==2);
            if(station=="東所沢" || station=="西船橋")CHECK_JM(p.right && p.platforms==2 && p.roads==4);
            if(station=="吉川美南")CHECK_JM(p.faces==3 && p.right==(n==7 || n==8 || n==13));
            if(station=="西浦和")CHECK_JM(p.roads==4 && p.platforms==1 && p.other==(called?1:3));
            if(station=="府中本町")CHECK_JM(p.right && p.roads==4 && p.faces==2);
            if(station=="与野" || station=="さいたま新都心")CHECK_JM(!called && p.roads==8 && p.platforms==(station=="与野"?1:2));
            if(station=="八王子" || station=="豊田")CHECK_JM(p.right==(n==10));
            if(station=="立川")CHECK_JM(p.right && p.roads==4);
            if(station=="国立")CHECK_JM(!p.right && p.roads==3);
            if(station=="大宮")CHECK_JM(p.right==(n==11));
        }
        CHECK_JM(int(calls.size())==counts[n]);
        if(n>=6){
            auto expected=jm;
            if(n==8 || n==9){
                expected.erase(std::remove(expected.begin(),expected.end(),"越谷レイクタウン"),expected.end());
                expected.erase(std::remove(expected.begin(),expected.end(),"吉川美南"),expected.end());
                expected.insert(expected.end(),dream.begin(),dream.end());
            }else if(n==10 || n==11)expected=omiya;
            else if(n>=12)expected.insert(expected.end(),kaihin.begin(),kaihin.end());
            const bool reverse=n==7 || n==8 || n==11 || n==13;
            if(reverse)std::reverse(expected.begin(),expected.end());
            CHECK_JM(calls==expected);
            const auto where=[&](double x){return reverse?c.length()-x:x;};
            const auto& land=rail::cover(key);
            const bool go=n==10 || n==11;
            const double arakawa=where(go?36250.:26000.);
            CHECK_JM(land.wet(arakawa) && rail::ground::drop(track,arakawa)==7.6);
            CHECK_JM(land.raised(where(go?37000.:26750.)));
            for(double x=26937.5;x<28850.;x+=25.){
                const double at=where(x+(go?10250.:0.));
                const auto deck=rail::musashino::span(c.route,c.length(),at);
                CHECK_JM(deck.bridge && deck.urban && !deck.water && !deck.truss);
                CHECK_JM(land.raised(at) && rail::ground::drop(track,at)==7.6);
            }
            if(go){
                CHECK_JM(land.wet(where(7675.)));
                CHECK_JM(!track.omiyaParallel(where(42212.5)));
                double previous[8]={};
                for(double x=42225.;x<=c.length()+225.;x+=6.25){
                    const double m=where(x);
                    CHECK_JM(track.omiyaParallel(m));
                    const auto plan=track.station(track.nearest(m));
                    const double far=track.opposite(m);
                    double roads[8]={0.,far};
                    for(int j=2;j<8;++j){
                        const double y=roads[j]=track.omiyaRoad(m,j);
                        CHECK_JM(y>track.edge(m,false) && y<track.edge(m,true));
                        for(int h=0;h<j;++h)CHECK_JM(std::abs(y-roads[h])>=3.999);
                        if(x>42225.)CHECK_JM(std::abs(previous[j]-y)<.5);
                        if(x>=c.length()-225.){
                            CHECK_JM(plan.roads==3 && plan.platforms==2);
                            CHECK_JM(std::abs(y-track.siding(m,1))>=3.999);
                            for(int h=0;h<plan.platforms;++h)CHECK_JM(std::abs(y-plan.slabs[h])>=4.841);
                        }
                        previous[j]=y;
                    }
                }
                for(int x=43175;x<=44350;x+=25){
                    const double m=where(x);
                    const int k=track.nearest(m);
                    const auto plan=track.station(k);
                    CHECK_JM(plan.roads==8 && track.extension(m,k)==1.);
                    for(int j=2;j<8;++j){
                        const double y=track.outsidePilotRoad(m,k,plan,j);
                        CHECK_JM(y>track.edge(m,false) && y<track.edge(m,true));
                        for(int h=2;h<j;++h)CHECK_JM(std::abs(y-track.outsidePilotRoad(m,k,plan,h))>=3.999);
                    }
                }
            }else CHECK_JM(land.wet(where(47825.)) && land.wet(where(54000.)));
        }
        ++tested;
    }
    CHECK_JM(tested==14);
    CHECK_JM(guide("rc4_z0_270","svc_b3_z4_0","武蔵野線") && !guide("rc4_z0_270","svc_b3_z4_0","京葉線"));
    CHECK_JM(guide("rc4_z0_270","svc_b3_zc_0","京葉線") && !guide("rc4_z0_270","svc_b3_zc_0","武蔵野線"));
    CHECK_JM(guide("rc4_za_156","svc_b3_za_0","中央線") && guide("rc4_za_430","svc_b3_za_0","ニューシャトル"));
    CHECK_JM(guide("rc4_z0_0","svc_b3_z5_0","丸ノ内線"));
    std::cout<<tested<<" routes; "<<boards<<" station label checks\n";
    return 0;
}
