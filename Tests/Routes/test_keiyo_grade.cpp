#include "GroundLevel.h"
#include "BranchTerrain.h"
#include <cmath>
#include <iostream>
#include <string>

#define CHECK_GRADE(test) do { if(!(test)){std::cerr<<path.id<<" line "<<__LINE__<<" "<<#test<<'\n';return 1;} } while(false)

int main(){
    for(int i:{0,1,2,3,4,5,8,9}){
        ot::data::ResolvedPath path;
        path.id="p_b3_z"+std::to_string(i);
        ot::rail::BranchTerrain line;
        line.load(path);
        CHECK_GRADE(line.info && line.profile);
        const auto& land=ot::rail::cover(line.info->key);
        const auto at=[&](double x){return i%2?line.info->length()-x:x;};
        const auto level=[&](double x){return line.level(at(x));};
        const auto drop=[&](double x){return ot::rail::ground::drop(line,at(x));};
        const auto tunnel=[&](double x){
            bool covered=false;
            line.tunnels([&](ot::rail::RegionBore b){covered|=b.contains(at(x));});
            return covered;
        };
        CHECK_GRADE(std::abs(line.level(0.))<1.e-6);
        CHECK_GRADE(tunnel(2675.) && tunnel(3937.5) && !tunnel(3962.5));
        CHECK_GRADE(!land.raised(at(3937.5)) && land.raised(at(3962.5)));
        CHECK_GRADE(level(2675.)-level(1275.)>5.);
        CHECK_GRADE(level(5325.)-level(2675.)>22.);
        CHECK_GRADE(drop(3962.5)<1. && drop(4200.)>1. && drop(4200.)<7.6);
        CHECK_GRADE(drop(5325.)==7.6);
        using Road=ot::rail::KeiyoRoad;
        CHECK_GRADE(Road::lift(Road::Begin)==0. && Road::lift(Road::End)==0.);
        for(double x=Road::Begin;x<Road::End;x+=25.){
            const double physical=ot::rail::keiyo::chain(line.kind(),line.info->length(),at(x+12.5));
            CHECK_GRADE(Road::covers(physical));
            CHECK_GRADE(std::abs(Road::lift(x+25.)-Road::lift(x))<.59);
            if(land.wet(at(x+12.5)))CHECK_GRADE(Road::lift(physical)==6.25);
        }
        CHECK_GRADE(land.wet(at(9000.)) && land.wet(at(11600.)));
        double peak=0.;
        for(int x=25;x<=5325;x+=25)peak=std::max(peak,std::abs(level(x)-level(x-25)));
        if(i<6){
            CHECK_GRADE(land.raised(at(40500.)) && !land.raised(at(42600.)));
            CHECK_GRADE(drop(40400.)==7.6 && drop(41300.)>3. && drop(41300.)<5.);
            CHECK_GRADE(drop(42600.)==0. && level(40400.)-level(42850.)>3.);
            for(int x=38975;x<=42850;x+=25)peak=std::max(peak,std::abs(level(x)-level(x-25)));
        }
        std::cout<<path.id<<" maximum rise/fall (m per 25 m) "<<peak<<'\n';
        CHECK_GRADE(peak<=.626);
    }
    return 0;
}
