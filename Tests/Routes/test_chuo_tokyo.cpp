#include "GroundLevel.h"
#include "Alignment.h"
#include <cmath>
#include <iostream>
#include <string_view>

#define CHECK_JC(test) do { if(!(test)){std::cerr<<id<<" line "<<__LINE__<<" "<<#test<<'\n';return 1;} } while(false)

int main(){
    for(const char* id:{"p_b3_ch","p_b3_az","p_b3_x0","p_b3_x1","p_b3_ce"}){
        ot::data::ResolvedPath path;
        path.id=id;
        ot::rail::BranchTerrain line;
        line.load(path);
        CHECK_JC(line.info && line.profile);
        const auto site=line.chuoTokyo();
        if(std::string_view(id)=="p_b3_ce"){
            CHECK_JC(!site.active && !site.raised(0.) && site.lift(0.)==0.);
            continue;
        }
        const bool back=std::string_view(id)=="p_b3_x1";
        const int tokyo=back?line.info->count-1:0;
        const int kanda=back?tokyo-1:1;
        const auto marker=line.mark(tokyo);
        CHECK_JC(site.active && site.inbound==back && site.marker==marker);
        CHECK_JC(std::string_view(line.info->stops[tokyo].id)=="cc_tokyo");
        CHECK_JC(std::string_view(line.info->stops[kanda].id)=="cc_kanda");
        const auto layout=line.station(tokyo);
        CHECK_JC(layout.roads==6 && layout.platforms==3 && layout.ownFaces==2);
        CHECK_JC(std::abs(site.along(site.bufferM())+255.)<.01);
        CHECK_JC(site.lift(line.mark(kanda))==0.);
        CHECK_JC(ot::rail::ground::drop(line,line.mark(kanda))==ot::rail::ground::Viaduct);
        const auto at=[&](double d){return back?marker-240.-d:d;};
        for(int i=-60;i<=160;++i){
            const double d=i*6.25,m=at(d);
            CHECK_JC(std::abs(site.along(m)-d)<1.e-6);
            CHECK_JC(std::abs(line.level(m)-line.level(at(d+6.25)))<.176);
            CHECK_JC(std::abs(ot::rail::ground::drop(line,m)-site.lift(m)-7.6)<1.e-6);
            if(d>=-250. && d<=10.){
                CHECK_JC(std::abs(line.level(m)-line.level(marker))<1.e-6);
                CHECK_JC(std::abs(site.lift(m)-8.4)<1.e-6);
            }
            if(d>=100. && d<500.)CHECK_JC(line.level(m)>line.level(at(d+6.25)));
            if(d>=550.)CHECK_JC(site.lift(m)==0.);
            if(!site.separate(m))continue;
            double prev=back?0.:line.opposite(m);
            for(int k=0;k<4;++k){
                CHECK_JC(line.lane(m,!back,k)==1.);
                const auto y=line.neighbour(m,!back,k);
                CHECK_JC((back?prev-y:y-prev)>3.99);
                if(d>=-250. && d<=10.)CHECK_JC(std::abs(y-layout.tracks[2+k])<1.e-6);
                prev=y;
            }
        }
        CHECK_JC(line.level(marker)-line.level(line.mark(kanda))>4.);
    }
    return 0;
}
