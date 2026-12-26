// The volcanoes stand where the map puts them, whichever part of a line runs.
#include "BranchServices.h"
#include "Peaks.h"
#include <cstdio>
using namespace ot;
int main(){
    int bad=0,seen=0;
    auto check=[&](bool ok,const char* what){if(!ok){++bad;std::printf("FAIL %s\n",what);}};
    for(const auto& c:game::expansion::Corridors){
        data::ResolvedPath path;
        path.id=std::string("p_b3_")+c.key;
        path.cumulativeM={0.};
        for(int i=1;i<c.count;++i){path.edgeIds.push_back(std::string(c.key)+"_leg_"+std::to_string(i-1));path.cumulativeM.push_back(c.stops[i].m);}
        path.totalLengthM=path.cumulativeM.back();
        rail::BranchTerrain line;line.load(path);
        rail::PeakView last;double before=-1.;
        for(double m=0.;m<path.totalLengthM;m+=100.){
            const auto view=rail::peakView(line,m);
            if(!view){last={};continue;}
            ++seen;
            check(view.metres>7000. && view.metres<102000.,c.key);
            // 100 m of travel cannot turn a summit 8 km away by two degrees,
            // nor bring it closer than the distance run.
            if(last)check(std::abs(std::remainder(view.turn-last.turn,360.))<1.6 && std::abs(view.metres-last.metres)<125.,"jump");
            last=view;before=m;
        }
        (void)before;
        if(std::string_view(c.key)=="gt"){
            const auto v=rail::peakView(line,40000.);
            check(v && v.peak==0 && std::remainder(v.turn-line.heading(40000.),360.)>80. && v.metres<22000.,"Gotemba sees Fuji on the right");
        }
        if(std::string_view(c.key)=="tc" || std::string_view(c.key)=="ks")check(!rail::peakView(line,20000.),"no Fuji in the west");
    }
    check(seen>3000,"marks");
    std::printf("%s peaks %d views\n",bad?"FAIL":"PASS",seen);
    return bad!=0;
}
