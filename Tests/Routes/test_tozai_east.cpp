#include "GroundLevel.h"
#include <cmath>
#include <iostream>

#define VERIFY(x) do{if(!(x)){std::cerr<<__LINE__<<" failed: "<<#x<<"\n";return 1;}}while(false)
int main(int argc,char** argv){
    using namespace ot::rail;
    namespace ex=ot::game::expansion;
    for(bool toy:{false,true})for(bool rapid:{false,true}){
        auto route=*ex::pathInfo(toy?"p_b3_ty":"p_b3_tz");
        if(rapid)route.stops=toy?ex::ToyoThroughRapidStops:ex::TozaiThroughRapidStops;
        BranchTrack t;
        t.info=&route;
        int stations=0;
        for(int i=0;i<route.count;++i){
            const double m=t.mark(i);
            if(m<25200 || m>40200)continue;
            ++stations;
            const auto p=t.station(i);
            const bool loop=m==30300 || m==38300;
            VERIFY(p.platforms==(m==40200?4:2));
            VERIFY(p.roads==(m==40200?9:loop || m==36200?4:2));
            VERIFY(p.ownFaces==((m==40200 || m==36200)?4:2));
            VERIFY(p.faces==(m==40200?8:p.ownFaces));
            VERIFY(p.right==(m==26400 || m==36200 || m==40200));
            VERIFY(t.outsideLoops(i)==loop);
            if(loop)VERIFY(p.other==(rapid?1:3));
            for(int h=0;h<p.platforms;++h)for(int j=0;j<p.roads;++j)
                VERIFY(std::abs(p.slabs[h]-p.tracks[j])>=4.839);
            for(int a=0;a<p.roads;++a)for(int b=0;b<a;++b)
                VERIFY(std::abs(p.tracks[a]-p.tracks[b])>3.99);
            for(double u=m-200;u<=m;u+=6.25){
                VERIFY(t.opposite(u)==p.tracks[p.other]);
                for(int a=1;a<p.other;++a)VERIFY(t.siding(u,a)==p.tracks[a]);
            }
            if(p.other==3){
                VERIFY(t.siding(m+198.,1)<.01);
                VERIFY(t.siding(m+198.,2)>3.99);
            }
        }
        VERIFY(stations==10);
        const auto& land=cover(route.key);
        for(double m=25200.;m<40200.;m+=6.25){
            VERIFY(t.opposite(m)>=3.99);
            VERIFY(std::isfinite(t.edge(m,true)) && t.edge(m,false)<0);
            if(m>=26950.){
                VERIFY(land.wet(m)==tozai::water(m));
                VERIFY(std::abs(ground::drop(t,m)-ground::drop(t,m+6.25))<.3);
            }
        }
    }
    VERIFY(tozai::water(27800) && !tozai::water(28050) && tozai::water(28200));
    VERIFY(tozai::arch(31637.5) && !tozai::warren(31637.5));
    VERIFY(tozai::warren(37200) && !tozai::water(39960));
    std::cout.precision(12);
    if(argc>1 && std::string_view(argv[1])=="--profile")
        for(double m=26950;m<=39700;m+=6.25)
            std::cout<<m<<' '<<tozai::warren(m)<<' '<<tozai::arch(m)<<' '<<tozai::water(m)<<' '
                     <<(tozai::arch(m)?tozai::archZ(m):.65)<<'\n';
    else std::cout<<"Tozai east: 2 routes x local/rapid x 10 stations passed\n";
}
