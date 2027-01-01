#include "GroundLevel.h"
#include "Alignment.h"
#include <cmath>
#include <iostream>
#include <string_view>
#define CHECK_JE(condition) do { if(!(condition)){std::cerr<<id<<" line "<<__LINE__<<" "<<#condition<<'\n';return 1;} }while(false)

int main(){
    int paths=0;
    for(const char* id:{"p_b3_z0","p_b3_z1","p_b3_z2","p_b3_z3","p_b3_z4","p_b3_z5","p_b3_zc","p_b3_zd","p_b3_z8","p_b3_z9"}){
        ot::data::ResolvedPath path;path.id=id;
        ot::rail::BranchTerrain track;track.load(path);
        CHECK_JE(track.info && track.profile);
        const auto site=track.toyosuna();
        if(id[6]=='8' || id[6]=='9'){
            CHECK_JE(!site.active && track.upperRail(10500.)==0.);
            continue;
        }
        const bool up=id[6]=='1' || id[6]=='3' || id[6]=='5' || id[6]=='d';
        CHECK_JE(site.active && site.up==up);
        const int i=track.nearest(site.centre);
        CHECK_JE(std::string_view(track.info->stops[i].id)=="rc4_z0_270");
        const auto p=track.station(i);
        for(bool last:{false,true}){
            const double end=site.yardEnd(last);
            CHECK_JE(std::abs(end-site.centre)==575. && std::fmod(end,25.)==0.);
            const double opposite=track.opposite(end);
            for(int road=0;road<4;++road){
                const double axis=site.yardSide(road,opposite);
                CHECK_JE(std::abs(axis-opposite*.5-(up?1.:-1.)*(23.+5.*road))<.001);
                CHECK_JE(up?axis>track.edge(end,true):axis<track.edge(end,false));
            }
        }
        CHECK_JE(p.platforms==2 && p.roads==2 && p.right && p.ownFaces==2 && p.other==1);
        CHECK_JE(std::abs(p.slabs[0]-4.84)<.001 && std::abs(p.tracks[1]-p.slabs[1]-4.84)<.001);
        const auto other=[&](double m){return track.level(m)+track.upperRail(m);};
        for(int d=-800;d<=800;d+=25){
            const double m=site.centre+d;
            CHECK_JE(std::abs(track.level(m+25.)-track.level(m))<=.626);
            CHECK_JE(std::abs(other(m+25.)-other(m))<=.626);
            CHECK_JE(std::abs(track.returnRoad(m)-track.opposite(m))<.001);
            CHECK_JE(track.returnRoad(m)>3.99);
            const double own=ot::rail::ground::drop(track,m),far=own+track.upperRail(m);
            CHECK_JE(std::abs((up?own:far)-7.6)<.001);
            if(std::abs(d)<=100){
                CHECK_JE(std::abs((up?far:own)-.24)<.001);
                CHECK_JE(std::abs(track.returnRoad(m)-p.tracks[1])<.001);
            }
            if(std::abs(d)>=725)CHECK_JE(track.upperRail(m)==0.);
        }
        ++paths;
    }
    return paths==8?0:1;
}
