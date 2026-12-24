#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>

namespace ot::rail::town {
#include "NegishiTown.inl"
struct Model {float length,depth,height;};
// Same order as town.items() in Tools/RailArt/town.py.
inline constexpr Model Models[]={
    {18.f,9.6f,9.7f},{24.f,11.f,15.7f},{18.f,10.f,15.7f},{24.f,11.f,24.7f},{24.f,11.f,24.7f},{24.f,11.f,33.7f},
    {26.f,13.f,45.7f},{28.f,22.f,84.7f},{14.f,11.f,11.7f},{20.f,14.f,22.5f},{20.f,14.f,36.9f},{30.f,26.f,80.1f},
    {32.f,12.f,11.3f},{34.f,22.f,13.6f},{8.4f,7.4f,7.2f},{8.4f,7.4f,7.2f},{8.4f,7.4f,7.2f}};
inline constexpr int Wall=17,BlueGantry=18,Girder=19,Highway=20,Count=21;
struct Reach {int from,to;};
template<int N> constexpr bool within(const Reach (&list)[N],double m){
    for(const auto& r:list)if(m>=r.from && m<r.to)return true;
    return false;
}
inline constexpr Reach Raised[]={{10351,12150},{14450,14850},{18154,22100}};
inline constexpr Reach Blue[]={{10351,12400},{14250,14950},{16861,17900},{18154,20100},{21300,22000}};
inline constexpr Reach Plate[]={{12200,12250},{17175,17225},{19200,19700},{21700,21750}};
struct Beside {int from,to,side;float value;};
// Parallel roads (value: their number) and the expressway (value: its distance).
inline constexpr Beside Yards[]={{300,1700,-1,4.f},{2875,3300,1,2.f},{13200,14250,1,3.f},{15275,16100,1,3.f}};
inline constexpr Beside Express[]={{11050,12050,1,24.f},{15275,16100,1,31.f}};
inline constexpr Beside Reeds[]={{1900,2600,1,0.f},{2900,3400,-1,0.f},{13200,14300,1,0.f},{15300,16100,-1,0.f}};
inline constexpr float Columns[]={-230.f,-120.f,-60.f,-28.f,-14.f,0.f,14.f,28.f,60.f,120.f,230.f};
inline float ground(double m,float y){
    const double u=std::clamp(m/25.,0.,double(std::size(NegishiGround))-1.001);
    const int i=int(u);const float f=float(u-i);
    y=std::clamp(y,-229.9f,229.9f);
    int c=0;while(Columns[c+1]<y)++c;
    const float t=(y-Columns[c])/(Columns[c+1]-Columns[c]);
    const auto row=[&](int r){return NegishiGround[r][c]+(NegishiGround[r][c+1]-NegishiGround[r][c])*t;};
    return .1f*(row(i)+(row(i+1)-row(i))*f);
}
inline const TownBuilding* first(double m){
    return std::lower_bound(std::begin(NegishiTown),std::end(NegishiTown),int(std::ceil(m*10.)),
        [](const TownBuilding& b,int v){return b.m<v;});
}
} // namespace ot::rail::town
