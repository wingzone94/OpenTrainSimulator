#pragma once
#include "BranchTerrain.h"
#include <cmath>
#include <iterator>
#include <string_view>

namespace ot::rail {
// Mt Fuji and Mt Asama, far beyond the scenery cells. The mountain is drawn at
// arm's length and shrunk by the same factor, which keeps its angular size.
struct PeakMark {int turn,metres,ground;};
struct PeakSpan {const char* key;int peak,from,first,last;};
#include "PeakTable.inl"
struct PeakView {
    int peak=-1;
    double turn=0.,metres=1.,ground=0.; // frame of the first station of this run
    explicit operator bool()const{return peak>=0;}
};
inline PeakView peakView(const BranchTerrain& line,double m){
    if(!line.info || !line.profile || !line.at(m))return {};
    const auto route=line.kind();
    const std::string_view own=line.info->key;
    std::string_view key=own;
    double at=line.local(m);
    if(game::expansion::tokaido(route)){key="ts";at+=game::expansion::chain(route).metre;}
    else if(game::expansion::shinetsu(route)){key="st";at+=game::expansion::chain(route).metre;}
    for(const auto& span:PeakSpans){
        const double end=span.from+500.*(span.last-span.first-1);
        if(key!=span.key || at<span.from || at>=end)continue;
        const double sample=(at-span.from)/500.;
        const int i=span.first+int(sample);
        const double t=sample-int(sample);
        const auto &a=PeakMarks[i],&b=PeakMarks[i+1];
        const double turn=std::remainder(double(b.turn-a.turn),36000.);
        return {span.peak,.01*(a.turn+turn*t)-.001*line.profile->samples[0].angle,
            a.metres+(b.metres-a.metres)*t,a.ground+(b.ground-a.ground)*t};
    }
    return {};
}
} // namespace ot::rail
