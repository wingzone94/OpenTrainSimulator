#pragma once
#include "Data/OTDataTypes.h"
#include "Sobu.h"
#include "CollectorPositions.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <optional>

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
    if ((edge=="e_09d" && local>=450.) || (edge=="e_09" && local>=7000.))
        return Corridor::KeihinShinagawa;
    if ((edge=="e_09a" || edge=="e_09") && local<2500.)return Corridor::Keihin;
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
    case Corridor::Keihin:return 5;
    // The Shinagawa approach already has a dedicated Keihin E233 working
    // in KanagawaTraffic. Do not spawn the generic 209-900 there as well.
    case Corridor::KeihinShinagawa:return -1;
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
    if (end==Corridor::None || parallel(end)!=parallel(corridor) || (family==5 && end!=Corridor::Keihin))return {};
    return train;
}
// Authored on the two all-stop edges only. BVE and the old express graph
// have no matching anchors. The geographical reference is shared by
// scenery, train positions and the scheduled Musashi-Kosugi encounters.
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
    // Keep the deck beside the line across the Tama River, then climb and
    // move above the conventional tracks toward Nishi-Oi. The chainage is
    // compressed and the offsets are visual estimates, not survey data.
    static double ease(double x) {const double t=std::clamp(x,0.,1.);return t*t*(3.-2.*t);}
    static double deckY(double x) {
        return -14.+16.*ease((x-1050.)/430.)-16.*ease((x-1900.)/350.);
    }
    // Rise first, so the underside clears the catenary before crossing.
    static double deckZ(double x) {return 1.5+8.4*ease((x-550.)/530.)-8.4*ease((x-2075.)/600.);}
    static double deckRail(double x,double base) {return base+deckZ(x);}
    // Seconds from the first departure to the scheduled pass/departure
    // at Kosugi. A rapid train can pass a graph vertex it does not call at.
    static std::optional<double> kosugiTime(const data::ResolvedPath& route,const data::Service& service) {
        if(service.calls.empty() || route.cumulativeM.size()!=route.vertexNodeIds.size())return {};
        const auto at=std::find(route.vertexNodeIds.begin(),route.vertexNodeIds.end(),"musashi_kosugi");
        if(at==route.vertexNodeIds.end())return {};
        const size_t vertex=size_t(at-route.vertexNodeIds.begin());
        const double start=double(service.calls.front().depS);
        for(size_t i=0;i<service.calls.size();++i) {
            const auto& call=service.calls[i];
            if(call.vertex<0 || size_t(call.vertex)>=route.cumulativeM.size())return {};
            if(size_t(call.vertex)==vertex)return double(call.depS)-start;
            if(i && size_t(call.vertex)>vertex) {
                const auto& from=service.calls[i-1];
                if(from.vertex<0 || size_t(from.vertex)>=vertex)return {};
                const auto span=route.cumulativeM[call.vertex]-route.cumulativeM[from.vertex];
                if(span<=0.)return {};
                const auto f=(route.cumulativeM[vertex]-route.cumulativeM[from.vertex])/span;
                return double(from.depS)+(double(call.arrS)-from.depS)*f-start;
            }
        }
        return {};
    }
};
struct CityTraffic {Encounter fast,local,crossing;};
// The opposing Saikyo/Sotetsu trains now have their own moving world
// position. Their speed no longer depends on the driver's speed or dwell.
inline Encounter kosugiMeet(const City& city,double head,double secondsFromKosugi,bool down=false) {
    if(!city.active())return {};
    const double k=head-city.kosugi;
    if((!down && (k< -950. || k>2250.)) || (down && (k< -2250. || k>950.)))return {};
    for(double meeting:{324.,1230.}) {
        const double meetTime=meeting==324.?30.:70.;
        const double nose=(down?-1.:1.)*(meeting-18.*(secondsFromKosugi-meetTime));
        const double gap=down?k-nose:nose-k;
        if(gap>820. || gap+trainLength(Sotetsu)<-232.)continue;
        auto train=make(Sotetsu,1,float(gap),18.f);
        train.lateral=0.f; // main opposite road, including the down alignment
        return train;
    }
    return {};
}
inline CityTraffic cityTraffic(const City& city,double head,std::optional<double> secondsFromKosugi={}) {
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
        if (!secondsFromKosugi && k<720.)r.local=cue(Sotetsu,float((324.-k)*2.45),18.f,4.f,0,0);
        // Place both leading couplers inside the cab's forward windscreen
        // at the existing 18,832 and 19,104 m camera marks on the curve.
        if (k<680.)r.fast=cue(N700A,float((384.-k)*3.82),46.f,-11.7f,1.5f,0);
        if (k>290.)r.crossing=cue(N700S,float((k-589.)*1.96-trainLength(N700S)),-48.f,-16.3f,1.5f,180);
        // Meets on the down line; there is no third or fourth track here.
        if (!secondsFromKosugi && k>=900.)r.local=cue(Sotetsu,float((1230.-k)*2.45),18.f,4.f,0,0);
    }
    if(secondsFromKosugi){
        auto meet=kosugiMeet(city,head,*secondsFromKosugi);
        if(meet.family>=0)r.local=meet;
    }
    r.fast.chain=r.crossing.chain=r.local.chain=float(k);
    return r;
}
} // namespace ot::traffic
