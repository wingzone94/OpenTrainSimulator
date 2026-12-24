#include "../../Source/OTGame/Private/Drive/RoadTraffic.h"
#include <cstdlib>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)
using namespace ot;
int main(){
    int seen[road::VehicleCount]={},queues=0,total=0;
    for(int way=0;way<3;++way)for(unsigned seed=1;seed<160;++seed){
        road::Site s;s.way=road::Way(way);s.half=way==2?30.f:54.f;s.stop=7.6f;s.seed=road::mix(41,seed);s.buses=15u;if(way==1)s.ramp=95.f;
        for(int t=0;t<3600;t+=way==2?1800:97){
            const auto now=road::cars(s,t),again=road::cars(s,t);
            REQUIRE(now.size()==again.size());
            for(std::size_t i=0;i<now.size();++i){
                const auto& a=now[i];
                REQUIRE(a.along==again[i].along);
                ++seen[a.vehicle];++total;
                REQUIRE(std::abs(a.along)+.5*road::Length[a.vehicle]<=s.reach()+1e-6);
                if(way==2){
                    // Nobody stands on the rails, everyone faces the crossing.
                    REQUIRE(!a.moving && std::abs(a.along)-.5*road::Length[a.vehicle]>=s.stop-1e-9 && a.along*a.dir<0);
                    ++queues;
                }
                for(std::size_t j=0;j<i;++j)if(now[j].dir==a.dir)
                    REQUIRE(std::abs(now[j].along-a.along)>.5*(road::Length[a.vehicle]+road::Length[now[j].vehicle])+.9);
            }
            // A moving vehicle advances smoothly; nothing jumps.
            if(way<2)for(const auto& a:now)if(std::abs(a.along)<45.){
                bool found=false;
                for(const auto& b:road::cars(s,t+1))if(b.dir==a.dir && b.vehicle==a.vehicle){
                    const double d=(b.along-a.along)*a.dir;
                    found|=d>.14 && d<.21;
                }
                REQUIRE(found);
            }
        }
    }
    for(int n:seen)REQUIRE(n>0);
    REQUIRE(queues>100);
    int under=0,over=0,level=0,buses=0;
    for(const auto& path:game::expansion::Corridors){
        rail::BranchTrack line;line.info=&path;
        double last=-1.;
        for(const auto& s:road::branchSites(line,0.,double(path.offset()+path.length()))){
            REQUIRE(s.m>=last-25. && s.half>10.f && std::abs(s.skew)<75.f);last=s.m;
            (s.way==road::Way::Under?under:s.way==road::Way::Over?over:level)++;
            buses+=s.buses?1:0;
        }
    }
    REQUIRE(under>50 && over>20 && level>50 && buses>10);
    std::cout<<total<<" vehicles; roads under "<<under<<", over "<<over<<", level "<<level<<", with buses "<<buses<<"\n";
}
