#pragma once
#include "Data/OTDataTypes.h"
#include "Sobu.h"
#include "Sim/OfunaProfile.h"
#include "CollectorPositions.h"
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
    {"E2337000","埼京線 E233系7000番台",10,2,0},
    {"E1311000","鶴見線 E131系1000番台",3,2,0},
    {"Keikyu1000","京急 1000形",8,1,0},
    {"285","285系 サンライズ瀬戸・出雲",14,3,0},
    {"373","373系 特急東海",6,3,0},
    {"E233Boso","E233系0番台 房総色",6,2,0},
    {"E259","E259系",6,3,0},
    {"2090K","京浜東北線 209系0番台",10,1,6},
    {"209500K","京浜東北線 209系500番台",10,1,0},
    {"E2331000","京浜東北線 E233系1000番台",10,2,0},
    {"205Y","横浜線 205系",8,1,2},
    {"E2336000","横浜線 E233系6000番台",8,2,0},
    {"E2350","中央・総武線各駅停車 E235系0番台",10,2,0}
};
inline constexpr int Count=int(sizeof(Types)/sizeof(Types[0]));
enum TokyoFamily { Boso209=11,Boso131=13,N700S=14,N700A,Sotetsu,Tsurumi,Keikyu,
                   Sunrise,Tokai,Boso233,NaritaExpress,
                   Keihin209,KeihinWide,Keihin233,Yokohama205,Yokohama233,Sobu235 };
static_assert(Sobu235+1==Count && Count+stock::drivable==stock::total);
inline constexpr bool validOrders() {
    for(int n=0;n<Count;++n) {
        const auto& record=stock::roster[stock::drivable+n];
        if(record.id!=Types[n].id || record.cars!=Types[n].count)return false;
    }
    return true;
}
static_assert(validOrders(),"Regenerate CollectorTable.inl when the fleet changes");
struct Sightings {
    bool sleeper=false,express=false;
    bool allow(int i)const {return i==Sunrise?sleeper:i==Tokai?express:true;}
    void pass(int i,float distance) {
        if(distance>70.f || distance< -160.f)return;
        if(i==Sunrise)sleeper=true;
        if(i==Tokai)express=true;
    }
    int total()const {return Count-2+int(sleeper)+int(express);}
    int ordinal(int index)const {
        int n=0;
        for(int i=0;i<=index;++i)n+=int(allow(i));
        return n;
    }
    int step(int index,bool forward)const {
        do {index=(index+Count+(forward?1:-1))%Count;}while(!allow(index));
        return index;
    }
};
inline float carLength(int family) {
    if(family==Sunrise || family==Tokai)return 21.3f;
    if(family==NaritaExpress)return 20.5f;
    return family==N700S || family==N700A?25.f:family==Keikyu?18.f:20.f;
}
// These are presentation datums. The operational consist and its saved
// braking, stopping and coupling state continue to use the original lengths.
inline double carPitchM(int family,int index) {
    if(family==Sunrise)return index%7==0 || index%7==6?21.670:21.300;
    const bool end=index==0 || index==Types[family].count-1;
    if(end) {
        if(family==N700S || family==N700A)return 27.350;
        if(family==NaritaExpress)return 21.430;
        if(family==7)return 20.270; // Metro 05, series 13
        if(family==8)return 20.070; // Metro 07, refurbished variant
        if(family==9)return 20.520; // Metro 15000
    }
    return carLength(family);
}
inline double carCentre(int family,int index) {
    if(family==Sunrise) {
        const double unit=21.670*2.+21.300*5.;
        return (index/7)*unit+(index%7)*21.300+(index%7==0?0.:.370)+.5*carPitchM(family,index);
    }
    const double middle=carLength(family);
    const double front=index>0?carPitchM(family,0)-middle:0.;
    return index*middle+front+.5*carPitchM(family,index);
}
inline double trainLength(int family) {
    const int n=Types[family].count;
    return carCentre(family,n-1)+.5*carPitchM(family,n-1);
}
enum Role : int { Front,Rear,Coach,Double,Six,Solo,Suite,Seats,Link,Roles };
inline constexpr const char* Portions[]={"Front","Rear","Coach","Double","Six","Solo","Suite","Seats","Link"};
inline Role role(int family,int index) {
    if(family==Sunrise) {
        constexpr Role unit[]={Front,Coach,Solo,Suite,Seats,Coach,Rear};
        return unit[index%7];
    }
    if(family==Tokai)return index%3==0?Front:index%3==2?Rear:Coach;
    if (index==0 || (family==0 && index==10)) return Front;
    if (index==Types[family].count-1 || (family==0 && index==9)) return Rear;
    const int alt=Types[family].alternate;
    if (alt && family==0 && (index==alt || index+1==alt)) return Double;
    if (alt && index+1==alt) return Six;
    return Coach;
}
inline Role shell(int family,int index,bool down=false) {
    if((family==Sunrise && (index==6 || index==7)) ||
       (family==Tokai && (index==2 || index==3)))return Link;
    // Numbering begins at the Ofuna end. Swap only intermediate
    // shells when meeting the northbound consist, keeping the lamps.
    if(down && family>=Keihin209 && family<=Yokohama233 &&
       index>0 && index+1<Types[family].count)
        return role(family,Types[family].count-1-index);
    if(down && family==Sunrise && (index%7==2 || index%7==4))
        return role(family,Types[family].count-1-index);
    return role(family,index);
}
enum Gear:int { Single=Roles,Diamond,FoldSingle,FoldDiamond,ExpressArm,PartsCount };
inline constexpr const char* RoofNames[]={"Single","Diamond","FoldSingle","FoldDiamond","ExpressArm"};
inline Gear gearFor(char id) {
    return id=='D'?Diamond:id=='s'?FoldSingle:id=='d'?FoldDiamond:id=='H'?ExpressArm:Single;
}
struct RoofPart {
    Gear kind;
    float axis;
    float elevation;
    bool mirror;
};
// Component origins are absolute metres on the car's rigid, bogie-derived
// local frame. A folded spare never receives an active contact shoe.
template<class Visit> void visitRoof(int family,int index,bool down,Visit visit) {
    const bool westFirst=family==Boso209 || family==Boso233 || family==NaritaExpress;
    // The Saikyo cab model carries car 10 at the lit end. The source
    // roster runs from Kawagoe (1) to Osaki (10), opposite the mesh order.
    const bool reverseOrder=(family>=Keihin209 && family<=Yokohama233 && down) ||
        family==Sotetsu || (westFirst && !down) ||
        ((family==Tokai || family==Sunrise) && down);
    const int slot=reverseOrder?Types[family].count-1-index:index;
    const auto code=stock::equipment(stock::drivable+family,slot);
    const bool cab=role(family,index)==Rear || role(family,index)==Front;
    const float height=family==2?3.96f:family==Sunrise?3.736f:family==NaritaExpress?3.655f:
        family==Tokai?3.617f:family==N700A || family==N700S?3.60f:3.625f;
    for(size_t k=0;k<code.size();++k) {
        const bool high=code[k]=='H';
        const bool other=k!=0;
        // The control-car collector is always at the gangway end.
        const float offset=high?0.f:family==2?4.93f:family==Keikyu?5.42f:6.12f;
        const bool flipped=other!=(reverseOrder && !cab);
        visit(RoofPart{gearFor(code[k]),flipped?offset:-offset,height-3.625f,flipped});
    }
}
enum class Corridor { None, Tokaido,Keihin,KeihinShinagawa,Sobu,Tozai,Chiba,Coast,Local };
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
    if ((edge=="e_09a" && local<2500.) || (edge=="e_09" && local<2500.))return Corridor::Keihin;
    if ((edge=="e_09d" && local>=450.) || (edge=="e_09" && local>=7000.))return Corridor::KeihinShinagawa;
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
    return a==Corridor::Tokaido || a==Corridor::Keihin || a==Corridor::KeihinShinagawa || a==Corridor::Sobu || a==Corridor::Tozai;
}
inline int select(Corridor areaId,int slot) {
    // No 115 series here: it never ran beside the Yokosuka line in this era.
    constexpr int east[]={0,2,0,0};
    // Every other train beside the Sobu rapid line is the canary E235.
    constexpr int sobu[]={Sobu235,3,Sobu235,4,Sobu235,6};
    constexpr int metro[]={7,8,9,10,3};
    constexpr int coast[]={11,12,11};
    constexpr int local[]={13,11,13,12};
    switch(areaId) {
    case Corridor::Tokaido:return east[slot%4];
    case Corridor::Keihin:return 5; // Preserve the historical mixed-era working north of Yokohama.
    case Corridor::KeihinShinagawa:return Keihin233; // Not the 209-900 prototype near Shinagawa.
    case Corridor::Sobu:return sobu[slot%6];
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
    bool nagano=false;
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
// The legacy express edge spans the same compressed eight kilometres.
// Resolve the same anchors even when the player passes Musashi-Kosugi.
// Imported BVE routes have no matching edge IDs.
struct City {
    double yokohama=-1.,kosugi=-1.;
    explicit City(const data::ResolvedPath& path) {
        if (path.edgeIds.size()+1!=path.cumulativeM.size())return;
        for (size_t i=0;i<path.edgeIds.size();++i) {
            if (path.edgeIds[i]=="e_09a")yokohama=path.cumulativeM[i];
            if (path.edgeIds[i]=="e_09c")kosugi=path.cumulativeM[i];
            if(path.edgeIds[i]=="e_09" && std::abs(path.cumulativeM[i+1]-path.cumulativeM[i]-8000.)<.01) {
                yokohama=path.cumulativeM[i];kosugi=yokohama+4960.;
            }
        }
    }
    bool active() const {return yokohama>=0 && kosugi>yokohama;}
    // The Shinkansen keeps left of the line, climbs over it on portal frames
    // and is back on the left before the platforms of Nishi-Oi end.
    static double deckY(double x) {
        const double t=std::clamp(std::min(x-900.,1450.-x)/200.,0.,1.);
        return -14.+16.*(t*t*(3.-2.*t));
    }
    static double deckZ(double x) {const double t=std::clamp((x-400.)/510.,0.,1.);
        return 2.4+8.4*t*t*(3.-2.*t);}
};
struct CityTraffic {Encounter fast,local,crossing;};
// Passes are scheduled against the simulation clock, including time spent braking or stopped.
struct KosugiClock {
    uint64_t epoch=0,last=0;
    bool armed=false;
    double advance(double k,uint64_t tick,bool reset){
        if(reset || tick<last || k<0. || k>6400.)armed=false;
        last=tick;
        if(!armed && k>=0. && k<6400.){epoch=tick;armed=true;}
        return armed?double(tick-epoch)/60.:-1.;
    }
};
// Timetable time at a geographical point: interpolate across skipped calls,
// and use the departure/arrival endpoints on each leg. The clock does not
// stop when the player is held at the platform (unless the game is paused).
inline double journeyAt(const data::ResolvedPath& path,double geography,bool down) {
    // The full reverse Yokosuka route's physical stop datum is 245 m
    // behind its northbound marker; use the same origin as Alignment.
    return down?(path.totalLengthM==60000.?sim::ofuna::DownOrigin:path.totalLengthM)-geography:geography;
}
inline double timeAt(const data::ResolvedPath& path,const data::Service& service,double m) {
    if(service.calls.empty())return -1.e6;
    const auto first=service.calls.front().vertex;
    if(first<0 || size_t(first)>=path.cumulativeM.size() || m<path.cumulativeM[first])return -1.e6;
    for(size_t i=1;i<service.calls.size();++i) {
        const auto& a=service.calls[i-1];const auto& b=service.calls[i];
        if(a.vertex<0 || b.vertex<0 || size_t(b.vertex)>=path.cumulativeM.size() ||
           size_t(a.vertex)>=path.cumulativeM.size())continue;
        const double x=path.cumulativeM[a.vertex],y=path.cumulativeM[b.vertex];
        if(y>x && m>=x && m<=y)
            return a.depS+(b.arrS-a.depS)*(m-x)/(y-x)-service.calls.front().depS;
    }
    return -1.e6;
}
// A working advances at its own speed in geographical space. Reversal
// changes only the player's relative view. Whole consists must fit the
// authored track; return early for asset prefetch, not just visibility.
inline Encounter cityWorking(int family,double head,double anchor,double now,double target,
    float speed,bool northbound,bool down,double begin,double end,float track) {
    const double length=trainLength(family);
    const double sign=northbound?1.:-1.;
    const double nose=anchor+sign*speed*(now-target);
    const double tail=nose-sign*length;
    if(std::min(nose,tail)<begin || std::max(nose,tail)>end)return {};
    const bool opposite=northbound==down;
    const double gap=(nose-head)*(down?-1.:1.)-(opposite?0.:length);
    if(gap>820. || gap+length< -232.)return {};
    auto e=make(family,track==0.f?1:2,float(gap),opposite?speed:-speed);
    e.lateral=track;e.yaw=opposite?0.f:180.f;
    return e;
}
inline CityTraffic cityTraffic(const City& city,double head,const data::ResolvedPath& path,
                               const data::Service& service,uint64_t tick,bool down=false,double elapsed=-1.) {
    CityTraffic r;
    if (!city.active())return r;
    const double y=head-city.yokohama,k=head-city.kosugi;
    auto cue=[](int id,float gap,float speed,float track,float z,float yaw) {
        Encounter a=make(id,2,gap,speed);
        a.lateral=track;a.height=z;a.yaw=yaw;
        return a;
    };
    if (!down && y>0 && y<2050.) {
        // Opposite direction on a separate pair of tracks.
        r.fast=cue(Keikyu,float((680.-y)*2.08),21.f,22.6f,0,0);
        if (y>860.)r.local=cue(Keikyu,float((y-1460.)*.91-144.),-28.f,18.f,0,180);
    }
    if (!down && y>1640. && y<2420.) {
        const float side=float((2185.-y)*.89)+2.3f;
        if (side<138 && side> -194)
            r.crossing=cue(Tsurumi,float(2350.-y),15.f,side,9.f,90);
    }
    if (!down && y>2730. && y<4140.)r.local=cue(Sotetsu,float((y-3300.)*.68-200.),-19.f,10.5f,0,180);
    if(elapsed>=0. && k>=0. && k<6400.){
        auto pass=[&](int id,double position,float speed,float side,float z){
            const float d=float(position-k);
            if(d>820.f || d+trainLength(id)<-250.f)return Encounter{};
            return cue(id,d,speed,side,z,speed<0?180.f:0.f);
        };
        r.local=pass(Sotetsu,1100.-18.*elapsed,18.f,4.f,0.f);
        if(elapsed>75.)r.local=pass(Sotetsu,6200.-18.*(elapsed-75.),18.f,4.f,0.f);
        r.fast=pass(N700A,1290.-46.*elapsed,46.f,-11.7f,2.4f);
        r.crossing=pass(N700S,-2500.+48.*elapsed,-48.f,-16.3f,2.4f);
    }
    else if (k>=-600.-820. && k<=2250.+820.) {
        const double now=double(tick)/60.;
        // Nominal meeting locations are references for the fictional
        // working, not triggers tied to the driver's distance.
        auto when=[&](double at){return timeAt(path,service,journeyAt(path,at,down));};
        const double start=city.kosugi;
        auto working=[&](int family,double relative,float speed,bool north,float track,double lo,double hi){
            const double anchor=start+relative;
            return cityWorking(family,head,anchor,now,when(anchor),speed,north,down,start+lo,start+hi,track);
        };
        // Two physical Shinkansen roads, in both driving directions.
        r.fast=working(N700A,384.,46.f,false,-11.7f,-600.,2250.);
        r.crossing=working(N700S,589.,48.f,true,-16.3f,-600.,2250.);
        // Keep the Saikyo trains on the opposite JR road, not a fictional
        // third road. A late driver may miss a scheduled encounter.
        auto first=working(Sotetsu,324.,18.f,down,0.f,-100.,1590.);
        auto second=working(Sotetsu,1230.,18.f,down,0.f,-100.,1590.);
        if(first.family>=0 || second.family>=0)r.local=first.visible() || (first.family>=0 && !second.visible())?first:second;
    }
    r.fast.chain=r.crossing.chain=r.local.chain=float(k);
    return r;
}
} // namespace ot::traffic
