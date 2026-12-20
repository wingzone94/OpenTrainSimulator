#pragma once
#include <algorithm>
#include <cmath>
#include <utility>

namespace ot::rail {
// Surveyed against GSI optimal vector RailCL, projected on the N02 tracks
// between the two operational stop datums. Approximate game chainages.
// Hokuriku length is the published 13,870 m. See docs/Navigation.md.
struct RegionBore {
    double start,end;
    const char* label;
    bool island=false;
    bool contains(double m)const{return m>=start && m<end;}
    bool overlaps(double a,double b)const{return start<b && end>a;}
};
inline constexpr RegionBore FukuiBores[]={
    {2050.,15920.,"北陸トンネル"},
    {17288.,18138.,"今庄トンネル"},
    {20616.,21312.,"湯尾付近のトンネル"},
    {79086.,79938.,"牛ノ谷付近のトンネル"}
};
inline constexpr RegionBore SagamiBores[]={
    {16751.,17802.,"大和トンネル",true},
    {18328.,18436.,"相模大塚の覆い"}
};
inline constexpr double yamatoYokohamaM=17400.;
inline constexpr double sagamiEnd=24600.;
static_assert(FukuiBores[0].end-FukuiBores[0].start==13870.,"Hokuriku bore length");
inline double yamatoHallWidth(double m){
    const double gap=std::max(SagamiBores[0].start-m,m-SagamiBores[0].end);
    const double t=std::clamp(1.-gap/300.,0.,1.);
    return 4.+7.6*t*t*(3.-2.*t);
}
} // namespace ot::rail
