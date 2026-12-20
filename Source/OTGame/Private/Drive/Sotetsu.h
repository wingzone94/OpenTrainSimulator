#pragma once
#include "DownService.h"
#include <cmath>

namespace ot::game::sotetsu {
inline constexpr int First=DownSlot+DownCount, Count=24;
inline constexpr const char* Revision="/sotetsu-v2";
inline constexpr const char* Types[]={"特急","急行","通勤急行","各駅停車"};
inline constexpr const char* Stock[]={"E233系7000番台","相鉄12000系","相鉄20000系",
    "東急3020系","東急5050系4000番台","東急3000系  通常塗装","東急3000系  リニューアル","東急5080系"};
inline constexpr int RegularStocks=3;
inline constexpr int StockCount=int(sizeof(Stock)/sizeof(Stock[0]));
// The two slots after the original 24 services belong to the Fukui line.
// Keep all previous service numbers and save keys stable.
inline constexpr int ThroughFirst=First+Count+2;
inline constexpr int ThroughTypes=StockCount-RegularStocks;
inline constexpr int ThroughLast=ThroughFirst+2*ThroughTypes-1;
inline constexpr bool through(int slot){return slot>=ThroughFirst && slot<=ThroughLast;}
inline constexpr bool localSlot(int slot){return slot>=First && slot<First+Count;}
inline constexpr int direction(int slot) {
    return through(slot)?(slot-ThroughFirst)/ThroughTypes:(slot-First)/12;
}
inline constexpr int kindOf(int slot) {return through(slot)?0:((slot-First)%12)/RegularStocks;}
inline constexpr int modelOf(int slot) {
    return through(slot)?RegularStocks+(slot-ThroughFirst)%ThroughTypes:(slot-First)%RegularStocks;
}
inline constexpr int slotOf(int dir,int kind,int model) {
    if(dir<0 || dir>1 || kind<0 || kind>=4 || model<0 || model>=StockCount)return -1;
    if(model>=RegularStocks)return kind==0?ThroughFirst+dir*ThroughTypes+model-RegularStocks:-1;
    return First+dir*12+kind*RegularStocks+model;
}
inline constexpr const char* Codes[]={"e233_7000","sotetsu12000","sotetsu20000"};
struct Stop {const char* id;const char* name;int m;};
// Sotetsu operating distances, 2023-03-18. Not surveyed track chainage.
inline constexpr Stop Stops[]={
 {"so_yokohama","横浜",0},{"so_hiranumabashi","平沼橋",900},{"so_nishiyokohama","西横浜",1800},
 {"so_tennocho","天王町",2400},{"so_hoshikawa","星川",3300},{"so_wadamachi","和田町",4300},
 {"so_kamihoshikawa","上星川",5000},{"so_nishiya","西谷",6900},{"so_tsurugamine","鶴ケ峰",8500},
 {"so_futamatagawa","二俣川",10500},{"so_kibogaoka","希望ケ丘",12200},{"so_mitsukyo","三ツ境",13600},
 {"so_seya","瀬谷",15500},{"so_yamato","大和",17400},{"so_sagamiozuka","相模大塚",19300},
 {"so_sagamino","さがみ野",20500},{"so_kashiwadai","かしわ台",21800},{"so_ebina","海老名",24600}
};
inline constexpr bool serves(int kind,int i) {
    return i==0 || i==17 || kind==3 || (kind==0?(i==7 || i==9 || i==13):i>=(kind==1?9:7));
}
inline bool active(const std::string& id){return id.rfind("svc_so_",0)==0;}
// Provisional scenario ceilings, separate from verified route restrictions.
// Values from observations must not be marked as current railway instructions.
inline constexpr int Trial[2][17]={
 {65,70,55,75,70,65,85,60,85,70,80,85,100,80,80,75,90},
 {50,70,55,70,70,75,60,60,75,70,80,85,90,80,85,80,60}
};
inline bool append(data::ScenarioBundle& b) {
    if(b.services.size()!=First-1)return false;
    using namespace data;
    for(const auto& st:Stops)b.nodes.push_back({st.id,st.name,NodeKind::Station});
    const auto ref=std::find_if(b.carSpecs.begin(),b.carSpecs.end(),[](const auto& c){return c.id=="c_e235";});
    if(ref==b.carSpecs.end())return false;
    const auto car=*ref;
    for(int j=0;j<3;++j) {
        const std::string key=Codes[j];
        auto spec=car;
        spec.id="c_"+key;spec.modelId="train_"+key;
        spec.series=TrainSeries(int(TrainSeries::SeriesE233_7000)+j);
        // Estimated traction until per-car curves are available.
        spec.massKg=j==0?32000.:j==1?32500.:31500.;
        spec.driveCurveId="drive_"+key;
        ForceCurve curve;curve.id=spec.driveCurveId;
        const double force=spec.massKg*(j==0?.84:j==1?.86:.88);
        curve.samples={{0.,force},{15.,force*.97},{28.,force*.56},{34.,force*.39}};
        b.curves.push_back(curve);b.carSpecs.push_back(spec);
        Unit unit;unit.id="u_"+key;unit.series=spec.series;unit.carIds.assign(10,spec.id);
        b.units.push_back(unit);
        Formation set;set.id="f_"+key;set.units.push_back({unit.id,false});b.formations.push_back(set);
    }
    for(int dir=0;dir<2;++dir) {
        Path path;path.id=dir?"p_so_ebina":"p_so_yokohama";
        auto index=[&](int v){return dir?v:17-v;};
        std::vector<SpeedBand> bands;
        int m=0;
        for(int v=0;v<17;++v) {
            const int i=index(v),k=index(v+1),leg=std::min(i,k);
            Edge e;e.id=path.id+"_"+std::to_string(v);
            e.fromNodeId=Stops[i].id;e.toNodeId=Stops[k].id;
            e.lengthM=Stops[leg+1].m-Stops[leg].m;
            e.geometryId="g_"+e.id;e.operatorIds={"sotetsu"};
            for(int x=0;x<e.lengthM;x+=500) {
                const auto tid="tile_"+e.id+"_"+std::to_string(x);
                b.tiles.push_back({tid,double(x),std::min(double(x+500),e.lengthM),
                    leg<=4?"so_urban":leg==13 || leg==12?"so_yamato":"so_hills"});
                e.tileIds.push_back(tid);
            }
            path.edgeIds.push_back(e.id);b.edges.push_back(e);
            const double limit=Trial[dir][leg]/3.6;
            SpeedBand band{double(m),m+e.lengthM,limit,{}};
            if(!bands.empty() && bands.back().limitMps>limit)
                band.noticeM=std::max(bands.back().startM,m-900.);
            bands.push_back(band);
            m+=int(e.lengthM);
        }
        if(m!=24600)return false;
        b.paths.push_back(path);
        for(int kind=0;kind<4;++kind)for(int j=0;j<3;++j) {
            Service t;t.pathId=path.id;t.formationId=std::string("f_")+Codes[j];
            t.id=std::string("svc_so_")+(dir?"ebina_":"yokohama_")+std::to_string(kind)+"_"+Codes[j];
            t.seed=24000+dir*12+kind*3+j;t.serviceClass="so_trial_"+std::to_string(kind);
            t.era="fictional_mixed_era";t.speedBands=bands;
            // Ebina throat and the reverse curve. These provisional game
            // envelopes are separate from the schedule estimates above.
            if(!dir) {
                t.speedBands.front().startM=730.;
                t.speedBands.insert(t.speedBands.begin(),{{0.,115.,35./3.6,{}},
                    {115.,510.,55./3.6,{}},{510.,730.,70./3.6,{}}});
            } else {
                t.speedBands.back().endM=24090.;
                t.speedBands.push_back({24090.,24485.,55./3.6,23190.});
                t.speedBands.push_back({24485.,24600.,35./3.6,24090.});
            }
            int clock=0;
            t.calls.push_back({0,Stops[index(0)].id,0,0});
            for(int v=1;v<=17;++v) {
                const auto& band=bands[v-1];
                clock+=int(std::ceil((band.endM-band.startM)/band.limitMps));
                if(!serves(kind,index(v)))continue;
                clock+=32;
                const int depart=clock+(v==17?0:25);
                t.calls.push_back({v,Stops[index(v)].id,clock,depart});
                clock=depart;
            }
            b.services.push_back(t);
        }
    }
    return b.services.size()==First+Count-1;
}
}
