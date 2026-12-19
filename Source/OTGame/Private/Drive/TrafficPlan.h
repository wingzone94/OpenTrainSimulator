#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace ot::traffic {
// Fictional mixed-era working. This is pure presentation of an independent
// train. No opponent can affect stop calls, physics, BVE imports or tape data.
struct Series {
    const char* id;
    const char* name;
    int count;
    int tone;
    int alternate; // 1-based car number or 0
};
inline constexpr Series Types[]={
    {"E231s","E231系 近郊タイプ",15,1,4},
    {"115","115系 横須賀色",6,0,0},
    {"215","215系",10,1,0},
    {"E2310","E231系0番台",10,1,5},
    {"209500","209系500番台",10,1,0},
    {"209900","209系900番台",10,1,0},
    {"E231900","E231系900番台（旧209系950番台）",10,1,5},
    {"Metro05","東京メトロ05系",10,0,0},
    {"Metro07","東京メトロ07系",10,1,0},
    {"Metro15000","東京メトロ15000系",10,2,0},
    {"Metro5000","東京メトロ5000系",10,0,0},
    {"2092000","209系2000番台",4,1,0},
    {"E257500","E257系500番台",5,3,0},
    {"E1310","E131系0番台",2,2,0}
};
inline constexpr int Count=int(sizeof(Types)/sizeof(Types[0]));
enum Role : int { Front,Rear,Coach,Double,Six,Roles };
inline constexpr const char* Portions[]={"Front","Rear","Coach","Double","Six"};
inline Role role(int family,int index) {
    if (index==0 || (family==0 && index==10)) return Front;
    if (index==Types[family].count-1 || (family==0 && index==9)) return Rear;
    const int alt=Types[family].alternate;
    if (alt && family==0 && (index==alt || index+1==alt)) return Double;
    if (alt && index+1==alt) return Six;
    return Coach;
}
enum class Corridor { None, Tokaido,Keihin,Sobu,Tozai,Chiba,Coast,Local };
inline Corridor area(const data::ResolvedPath& path,double pos) {
    if (path.cumulativeM.size()!=path.edgeIds.size()+1 || path.edgeIds.empty() ||
        pos<0 || pos>=path.cumulativeM.back())return Corridor::None;
    auto it=std::upper_bound(path.cumulativeM.begin(),path.cumulativeM.end(),pos);
    if (it==path.cumulativeM.begin())return Corridor::None;
    const auto& edge=path.edgeIds[size_t(it-path.cumulativeM.begin()-1)];
    const double local=pos-*(it-1);
    if (edge.substr(0,4)=="e_08")return Corridor::Tokaido;
    if ((edge=="e_09a" && local<2500.) || (edge=="e_09d" && local>=450.))return Corridor::Keihin;
    if (edge=="e_09" && (local<2500. || local>=7000.))return Corridor::Keihin;
    if (edge=="e_12" && local>=6000.)return Corridor::Tozai;
    if (edge=="e_13")return Corridor::Tozai;
    if (edge=="e_12" || edge=="e_14")return Corridor::Sobu;
    if (edge=="e_ap_1" || edge=="e_bs_0")return Corridor::Chiba;
    if (edge=="e_ks_2" || edge=="e_ks_3" || edge=="e_st_3" || edge=="e_st_4" ||
        edge=="e_uc_3" || edge=="e_uc_4" || edge=="e_uc_5")return Corridor::Local;
    if (edge=="e_st_1" || edge=="e_st_2" || edge=="e_uc_1" || edge=="e_uc_2")return Corridor::Coast;
    return Corridor::None;
}
inline bool parallel(Corridor a) {
    return a==Corridor::Tokaido || a==Corridor::Keihin || a==Corridor::Sobu || a==Corridor::Tozai;
}
inline int select(Corridor areaId,int slot) {
    constexpr int east[]={0,2,0,1};
    constexpr int sobu[]={3,4,6};
    constexpr int metro[]={7,8,9,10,3};
    constexpr int coast[]={11,12,11};
    constexpr int local[]={13,11,13,12};
    switch(areaId) {
    case Corridor::Tokaido:return east[slot%4];
    case Corridor::Keihin:return 5;
    case Corridor::Sobu:return sobu[slot%3];
    case Corridor::Tozai:return metro[slot%5];
    case Corridor::Chiba:return 11;
    case Corridor::Coast:return coast[slot%3];
    case Corridor::Local:return local[slot%4];
    default:return -1;
    }
}
struct Encounter {
    int family=-1;
    int direction=0;
    float distance=0;
    float speed=0;
    float length=0;
    int tone=0;
    bool visible() const { return family>=0 && distance<=480.f && distance+length>=-185.f; }
    float track() const {return direction==2?10.5f:4.f;}
};
inline Encounter make(int id,int dir,float metres,float speed) {
    if (id<0 || id>=Count) return {};
    return {id,dir,metres,speed,20.f*Types[id].count,Types[id].tone};
}
// Same movement from the absolute tick on a replay, a seek or a new tile.
// Each region has a fixed set of train paths, spaced 1.8 km apart. Require
// usable track for the whole train and do not place a parallel on a tunnel.
inline Encounter at(const data::ResolvedPath& path,double head,uint64_t tick) {
    constexpr double spacing=1800.,speed=22.5;
    const double phase=head+speed*(double(tick)/60.)-623.;
    const int sequence=int(std::floor((phase+950.)/spacing));
    if (sequence<0) return {};
    const double distance=spacing*sequence-phase;
    if (distance>820. || distance< -506.)return {};
    const auto corridor=area(path,head+distance);
    const int family=select(corridor,sequence);
    if (family<0)return {};
    auto train=make(family,parallel(corridor)?2:1,float(distance),float(speed));
    const auto end=area(path,head+distance+train.length);
    if (end==Corridor::None || parallel(end)!=parallel(corridor))return {};
    return train;
}
} // namespace ot::traffic
