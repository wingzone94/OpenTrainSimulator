#pragma once
#include "Sotetsu.h"
#include "RegionalBores.h"
namespace ot::game::hapi {
inline constexpr int First=sotetsu::First+sotetsu::Count;
inline constexpr int Rapid=First+1;
inline constexpr const char* Revision="/hapi-shared-hf01-v3";
inline bool active(const std::string& s){return s=="svc_hp_1023m" || s=="svc_hp_daishoji";}
inline constexpr sotetsu::Stop Stops[]={
 {"hp_tsuruga","敦賀",0},{"hp_minami_imajo","南今庄",16600},{"hp_imajo","今庄",19200},
 {"hp_yunoo","湯尾",22800},{"hp_nanjo","南条",26300},{"hp_oshio","王子保",30800},
 {"hp_shikibu","しきぶ",33300},{"hp_takefu","武生",35100},{"hp_sabae","鯖江",40300},
 {"hp_kita_sabae","北鯖江",43500},{"hp_odoro","大土呂",48200},{"hp_echizen_hanando","越前花堂",51400},
 {"hp_fukui","福井",54000},{"hp_morita","森田",59900},{"hp_harue","春江",62200},
 {"hp_maruoka","丸岡",65900},{"hp_awara_onsen","芦原温泉",71700},{"hp_hosorogi","細呂木",75500},
 {"hp_ushinoya","牛ノ谷",78600},{"hp_daishoji","大聖寺",84300}
};
// Game timings and provisional ceilings. None of these are verified local limits.
// Planning values for the fictional local's timetable only.
inline constexpr int Trial[]={100,85,95,95,100,105,100,100,95,100,85,75,100,85,95,105,95,85,95};
// Simulation metres measured from the Tsuruga stop. These are provisional
// game envelopes, not historical or current route instructions. In particular
// a train's top speed and the average speed in the bore are not turnout limits.
struct TrialPoint {int m,kmh;};
inline constexpr TrialPoint Profile[]={
    {0,45},{420,65},{980,85},{1500,105},{15300,95},{16600,85},
    {19200,95},{23200,85},{24000,95},{26300,100},{30800,105},
    {33300,95},{34300,75},{35100,85},{35900,100},{38200,90},
    {39800,80},{40500,95},{43500,100},{48200,85},{51400,75},
    {52600,60},{53500,35},{54000,45},{54750,75},{55600,100},
    {59900,85},{62200,95},{65900,105},{71700,95},{75500,85},{78600,95},
    {83400,70},{84000,45}
};
inline void installProfile(data::Service& s,int terminal) {
    s.speedBands.clear();
    for(const auto& p:Profile) {
        if(p.m>=terminal)break;
        data::SpeedBand b{double(p.m),double(terminal),double(p.kmh)/3.6,{}};
        if(!s.speedBands.empty()) {
            auto& prev=s.speedBands.back();
            prev.endM=b.startM;
            if(prev.limitMps>b.limitMps)b.noticeM=std::max(prev.startM,b.startM-1100.);
        }
        s.speedBands.push_back(b);
    }
}
struct Meet {int at,style,cars,kmh;};
// Scheduled opposing paths. Style 0 JR 521, 1 Hapi 521, 2 IR 521, 3 681, 4 683,
// 5 a goods train: EF510 with container wagons.
inline constexpr Meet Meets[]={
 {950,0,4,70},{12600,3,6,105},{20100,1,2,80},{28400,2,2,85},{32700,5,21,80},{36900,4,9,95},{41300,5,21,80},
 {45900,0,2,90},{52300,1,4,70},{58200,3,6,100},{64800,2,4,85},{69300,5,21,80},{73700,4,6,90},{81000,1,2,75}
};
inline double length(const Meet& p){return p.style==5?19.8+20.4*(p.cars-1):p.style<3?20.1*p.cars:20.5*p.cars+1.2;}
inline int legSeconds(int n) {
    return int(std::ceil((Stops[n+1].m-Stops[n].m)*3.6/Trial[n]))+39;
}
inline int dwell(int n){return n==19?0:n==12?75:30;}
inline double meetingTime(int m) {
    double t=0;
    for(int n=0;n<19;++n) {
        if(m<=Stops[n+1].m)return t+legSeconds(n)*double(m-Stops[n].m)/(Stops[n+1].m-Stops[n].m);
        t+=legSeconds(n)+dwell(n+1);
    }
    return t;
}
inline double front(const Meet& p,double elapsed,bool rapid) {
    double t=meetingTime(p.at);
    if(rapid) {
        constexpr int index[]={0,4,7,8,12},dep[]={0,1140,1560,1880},arr[]={1080,1500,1860,2460};
        for(int i=0;i<4;++i) {
            const int a=Stops[index[i]].m,b=Stops[index[i+1]].m;
            if(p.at>=a && p.at<=b)t=dep[i]+double(p.at-a)*(arr[i]-dep[i])/(b-a);
        }
    }
    return p.at+(t-elapsed)*p.kmh/3.6;
}
inline bool append(data::ScenarioBundle& b) {
    using namespace data;
    if(b.services.size()!=First-1)return false;
    for(const auto& st:Stops)b.nodes.push_back({st.id,st.name,NodeKind::Station});
    const auto ref=std::find_if(b.carSpecs.begin(),b.carSpecs.end(),[](const auto& c){return c.id=="c_e235";});
    if(ref==b.carSpecs.end())return false;
    auto car=*ref;
    car.lengthM=20.1;
    car.id="c_hp521";car.modelId="train_hp521";car.series=TrainSeries::Series521;
    car.massKg=43200.;car.driveCurveId="drive_hp521";
    b.carSpecs.push_back(car);
    auto trailer=car;
    trailer.id="c_hp520";trailer.modelId="train_hp520";trailer.massKg=44300.;
    trailer.driveCurveId="hp_no_traction";
    b.carSpecs.push_back(trailer);
    ForceCurve idle;idle.id=trailer.driveCurveId;idle.samples={{0.,0.},{34.,0.}};
    b.curves.push_back(idle);
    ForceCurve curve;curve.id=car.driveCurveId;
    curve.samples={{0.,63500.},{15.,58700.},{28.,37200.},{34.,26400.}};
    b.curves.push_back(curve);
    Unit unit;unit.id="u_hp521";unit.series=car.series;unit.carIds={car.id,trailer.id};b.units.push_back(unit);
    Formation set;set.id="f_hp521";set.units.push_back({unit.id,false});b.formations.push_back(set);
    Path path;path.id="p_hp_daishoji";
    Service train;train.id="svc_hp_daishoji";train.pathId=path.id;train.formationId=set.id;
    train.seed=521681683;train.era="fictional_mixed_era";train.serviceClass="hp_shared_local_trial";
    train.calls.push_back({0,Stops[0].id,0,0});
    int elapsed=0;
    for(int n=0;n<19;++n) {
        Edge e;e.id="hp_leg_"+std::to_string(n);e.geometryId="g_"+e.id;
        e.fromNodeId=Stops[n].id;e.toNodeId=Stops[n+1].id;
        e.operatorIds={"jr_west","hapi_line","ir_ishikawa"};
        e.lengthM=Stops[n+1].m-Stops[n].m;
        for(int x=0;x<e.lengthM;x+=500) {
            const auto key="tile_"+e.id+"_"+std::to_string(x);
            const int m=x+Stops[n].m;
            const auto zone=std::any_of(std::begin(rail::FukuiBores),std::end(rail::FukuiBores),
                [&](const auto& tunnel){return tunnel.contains(m);})?"hp_tunnel":
                m<1500 || (m>=33000 && m<42000) || (m>=51000 && m<56500)?"hp_urban":
                m<31000 || m>74000?"hp_hills":"hp_rural";
            b.tiles.push_back({key,double(x),std::min(double(x+500),e.lengthM),zone});
            e.tileIds.push_back(key);
        }
        b.edges.push_back(e);path.edgeIds.push_back(e.id);
        elapsed+=legSeconds(n);
        train.calls.push_back({n+1,Stops[n+1].id,elapsed,elapsed+dwell(n+1)});
        elapsed+=dwell(n+1);
    }
    installProfile(train,Stops[19].m);
    b.paths.push_back(path);b.services.push_back(train);
    path.id="p_hp_fukui";
    path.edgeIds.resize(12);
    b.paths.push_back(path);
    train.pathId=path.id;
    train.id="svc_hp_1023m";
    train.serviceClass="hp_rapid_1023m_trial";
    train.seed=1023;
    installProfile(train,Stops[12].m);
    // Published minutes, provisional 20 s dwell at Sabae.
    train.calls={{0,Stops[0].id,29040,29040},{4,Stops[4].id,30120,30180},
                 {7,Stops[7].id,30540,30600},{8,Stops[8].id,30900,30920},
                 {12,Stops[12].id,31500,31500}};
    b.services.push_back(train);
    return true;
}
}
