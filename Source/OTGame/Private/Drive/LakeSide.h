#pragma once
#include "BranchTerrain.h"
#include <algorithm>
#include <iterator>

namespace ot::rail::lakeside {
#include "LakeShore.inl"
// Metres from the line to Lake Biwa, on the driver's right; 0 for none in view.
inline double shore(const BranchTrack& line,double m){
    if(!line.at(m) || line.kind()!=game::expansion::Route::KoseiLine)return 0.;
    const double s=std::max(0.,line.local(m)/100.);
    const int i=int(s),n=int(std::size(LakeShore));
    if(i+1>=n || !LakeShore[i] || !LakeShore[i+1])return 0.;
    const double d=10.*(LakeShore[i]+(LakeShore[i+1]-LakeShore[i])*(s-i));
    return d<=800.?d:0.;
}
// The Hiei and Hira ranges stand 3 to 6 km to the left. Only their skyline
// matters: degrees above the rails, estimated from the map heights.
inline double range(const BranchTrack& line,double m){
    if(!line.at(m) || line.kind()!=game::expansion::Route::KoseiLine)return 0.;
    static constexpr struct{double m,up;} At[]={{10000,0},{11000,6.5},{15000,9},{18500,8},{21000,4},{24000,5},{27000,9.5},{31000,12.5},
        {35000,13},{39000,11},{42500,9},{46000,5.5},{51000,4.5},{56000,5},{62000,5.5},{67000,6},{70000,0}};
    const double x=line.local(m);
    for(int i=1;i<int(std::size(At));++i)if(x>=At[i-1].m && x<At[i].m)
        return At[i-1].up+(At[i].up-At[i-1].up)*(x-At[i-1].m)/(At[i].m-At[i-1].m);
    return 0.;
}
// The last platform of Umi-Shibaura stands directly in the canal.
inline bool quay(const BranchTrack& line,double m){
    return line.at(m) && line.kind()==game::expansion::Route::TsurumiSea && line.local(m)>4380.;
}
} // namespace ot::rail::lakeside
