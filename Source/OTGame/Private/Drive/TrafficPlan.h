#pragma once
#include "Data/OTDataTypes.h"
#include "Sobu.h"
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
    {"E1310","E131系0番台",2,2,0},
    {"N700S","東海道新幹線 N700S",16,3,0},
    {"N700A","東海道新幹線 N700A",16,3,0},
    {"E2337000","相鉄・JR直通 E233系7000番台",10,2,0},
    {"E1311000","鶴見線 E131系1000番台",3,2,0},
    {"Keikyu1000","京急 1000形",8,1,0}
};
inline constexpr int Count=int(sizeof(Types)/sizeof(Types[0]));
enum TokyoFamily { N700S=14,N700A,Sotetsu,Tsurumi,Keikyu };
inline float carLength(int family) {
    return family==N700S || family==N700A?25.f:family==Keikyu?18.f:20.f;
}
// These are presentation datums. The operational consist and its saved
// braking, stopping and coupling state continue to use the original lengths.
inline double carPitchM(int family,int index) {
    const bool end=index==0 || index==Types[family].count-1;
    if(end) {
        if(family==N700S || family==N700A)return 27.350;
        if(family==7)return 20.270; // Metro 05, series 13
        if(family==8)return 20.070; // Metro 07, refurbished variant
        if(family==9)return 20.520; // Metro 15000
    }
    return carLength(family);
}
inline double carCentre(int family,int index) {
    const double middle=carLength(family);
    const double front=index>0?carPitchM(family,0)-middle:0.;
    return index*middle+front+.5*carPitchM(family,index);
}
inline double trainLength(int family) {
    const int n=Types[family].count;
    return carCentre(family,n-1)+.5*carPitchM(family,n-1);
}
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
    const auto& id=path.edgeIds[size_t(it-path.cumulativeM.begin()-1)];
    const auto* leg=game::rapidLeg(id);
    const std::string_view edge=leg?std::string_view(leg->source):std::string_view(id);
    const double local=pos-*(it-1)+(leg?leg->offset:0);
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
    float lateral=0.f,height=0.f,yaw=0.f,chain=0.f;
    bool visible() const { return family>=0 && distance<=480.f && distance+length>=-185.f; }
    float track() const {return yaw==90.f || lateral!=0.f?lateral:direction==2?10.5f:4.f;}
};
inline Encounter make(int id,int dir,float metres,float speed) {
    if (id<0 || id>=Count) return {};
    return {id,dir,metres,speed,float(trainLength(id)),Types[id].tone};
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
// Authored on the two all-stop edges only. BVE and the old express graph
// have no matching anchors. Keeping the cues in path space makes them
// independent of how long the player waits at the preceding station.
struct City {
    double yokohama=-1.,kosugi=-1.;
    explicit City(const data::ResolvedPath& path) {
        if (path.edgeIds.size()+1!=path.cumulativeM.size())return;
        for (size_t i=0;i<path.edgeIds.size();++i) {
            if (path.edgeIds[i]=="e_09a")yokohama=path.cumulativeM[i];
            if (path.edgeIds[i]=="e_09c")kosugi=path.cumulativeM[i];
        }
    }
    bool active() const {return yokohama>=0 && kosugi>yokohama;}
    static double deckY(double x) {return -14.+std::clamp((x-1300.)*.071,0.,36.);}
    static double deckZ(double x) {return 1.5+std::clamp((x-975.)*.021,0.,8.4);}
};
struct CityTraffic {Encounter fast,local,crossing;};
inline CityTraffic cityTraffic(const City& city,double head) {
    CityTraffic r;
    if (!city.active())return r;
    const double y=head-city.yokohama,k=head-city.kosugi;
    auto cue=[](int id,float gap,float speed,float track,float z,float yaw) {
        Encounter a=make(id,2,gap,speed);
        a.lateral=track;a.height=z;a.yaw=yaw;
        return a;
    };
    if (y>0 && y<2050.) {
        // Opposite direction on a separate pair of tracks.
        r.fast=cue(Keikyu,float((680.-y)*2.08),21.f,22.6f,0,0);
        if (y>860.)r.local=cue(Keikyu,float((y-1460.)*.91-144.),-28.f,18.f,0,180);
    }
    if (y>1640. && y<2420.) {
        const float side=float((2185.-y)*.89)+2.3f;
        if (side<138 && side> -194)
            r.crossing=cue(Tsurumi,float(2350.-y),15.f,side,9.f,90);
    }
    if (y>2730. && y<4140.)r.local=cue(Sotetsu,float((y-3300.)*.68-200.),-19.f,10.5f,0,180);
    if (k> -50. && k<1540.) {
        if (k<720.)r.local=cue(Sotetsu,float((324.-k)*2.45),18.f,4.f,0,0);
        // Place both leading couplers inside the cab's forward windscreen
        // at the existing 18,832 and 19,104 m camera marks on the curve.
        if (k<680.)r.fast=cue(N700A,float((384.-k)*3.82),46.f,-11.7f,1.5f,0);
        if (k>290.)r.crossing=cue(N700S,float((k-589.)*1.96-trainLength(N700S)),-48.f,-16.3f,1.5f,180);
        if (k>715.)r.local=cue(Sotetsu,float((k-975.)*1.34-200.),-23.f,10.5f,0,180);
    }
    r.fast.chain=r.crossing.chain=r.local.chain=float(k);
    return r;
}
} // namespace ot::traffic
