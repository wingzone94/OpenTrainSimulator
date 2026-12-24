#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <string>
#include <string_view>

namespace ot::game::expansion {
// Estimated traction, weight and vehicle pitch for mixed-era trial services.
// The actual guard/physics clock, drag curve and brake tables stay unchanged.
struct Train {
    data::TrainSeries series;
    const char* code;
    const char* name;
    int cars;
    double kg,accel,pitch;
    int doors;
    const char* mesh;
    int pantographs;
};
inline constexpr Train Drivers[]={
    {data::TrainSeries::Series313_3000,"313_3000","313系3000番台",2,36600.,0.74,20.,3,"G313",1},
    {data::TrainSeries::Series211_5000,"211_5000","211系5000番台",3,34100.,0.63,20.,3,"G211",2},
    {data::TrainSeries::Series315_3000,"315_3000","315系3000番台",4,35700.,0.75,20.,3,"G315",2},
    {data::TrainSeries::SeriesE233_1000,"e233_1000","E233系1000番台",10,32400.,0.9,20.,4,"N233",274},
    {data::TrainSeries::SeriesE233_6000,"e233_6000","E233系6000番台",8,32700.,0.84,20.,4,"Y233",82},
    {data::TrainSeries::Series205_Yokohama,"205_yokohama","205系 横浜線",8,34100.,0.71,20.,4,"Y205",18},
    {data::TrainSeries::Series113_Okayama,"113_okayama","113系 B編成",4,39000.,0.59,20.,3,"U113",2},
    {data::TrainSeries::Series223_0,"223_0","223系0番台",2,36800.,0.74,20.,3,"U223",1},
    {data::TrainSeries::Series227_500_L,"227_500_l","227系 Urara L編成",3,36200.,0.77,20.,3,"U227",1},
    {data::TrainSeries::SeriesE131_0,"e131_0","E131系0番台",2,34000.,0.82,20.,4,"A131",1},
    {data::TrainSeries::Series115_Okayama,"115_okayama","115系 D編成",3,39100.,0.60,20.,3,"U115",2},
    {data::TrainSeries::Series115_Shinano,"115_shinano","115系 しなの鉄道色",3,39100.,0.60,20.,3,"K115",2},
    {data::TrainSeries::Series115_Nagano,"115_nagano","115系 長野色",3,39100.,0.60,20.,3,"N115",2},
    {data::TrainSeries::Series115_Shonan,"115_shonan","115系 湘南色",6,39100.,0.60,20.,3,"S115",18},
    {data::TrainSeries::SeriesSR1,"sr1","SR1系200番台",2,35900.,0.78,20.,3,"KSR1",1},
    {data::TrainSeries::SeriesET127,"et127","ET127系",2,33100.,0.72,20.,3,"E127",1},
    {data::TrainSeries::Series189,"189","189系 あさま色",9,40200.,0.58,20.,2,"L189",82}
};
inline constexpr int StockCount=int(sizeof(Drivers)/sizeof(Drivers[0]));
constexpr int stock(data::TrainSeries series) {
    // Earlier recordings retain their unit IDs and physics. Only the
    // corresponding visual family is shared with the revised trains.
    if(series==data::TrainSeries::Series223_5000)series=data::TrainSeries::Series223_0;
    if(series==data::TrainSeries::Series227_500)series=data::TrainSeries::Series227_500_L;
    for(int i=0;i<StockCount;++i)if(Drivers[i].series==series)return i;
    return -1;
}
constexpr int Uno113=stock(data::TrainSeries::Series113_Okayama);
constexpr int Uno115=stock(data::TrainSeries::Series115_Okayama);
constexpr int Uno223=stock(data::TrainSeries::Series223_0);
constexpr int Uno227=stock(data::TrainSeries::Series227_500_L);
// The limited express is driven from a raised cab, 0.42 m above a commuter's.
constexpr double cabRise(int model){return model==stock(data::TrainSeries::Series189)?.76:0.;}
constexpr bool fixedBoard(int model){
    return (model>=stock(data::TrainSeries::Series115_Shinano) && model!=stock(data::TrainSeries::SeriesSR1) &&
            model!=stock(data::TrainSeries::SeriesET127)) || model==Uno113 || model==Uno115 || model==stock(data::TrainSeries::Series211_5000);
}
constexpr Train specFor(int model,bool previousUno){
    Train item=Drivers[model];
    if(previousUno && model==Uno223){
        item.series=data::TrainSeries::Series223_5000;
        item.code="223_5000";
    }else if(previousUno && model==Uno227){
        item.series=data::TrainSeries::Series227_500;
        item.code="227_500";
        item.cars=2;
    }
    return item;
}
inline bool addRollingStock(data::ScenarioBundle& bundle,bool previousUno=false){
    const auto it=std::find_if(bundle.carSpecs.begin(),bundle.carSpecs.end(),[](const auto& spec){return spec.id=="c_e235";});
    if(it==bundle.carSpecs.end())return false;
    const auto base=*it;
    for(int model=0;model<StockCount;++model){
        const auto item=specFor(model,previousUno);
        const std::string code=item.code;
        auto car=base;
        car.series=item.series;
        car.id="c_"+code;
        car.modelId="train_"+code;
        car.massKg=item.kg;car.lengthM=item.pitch;
        car.driveCurveId="drive_"+code;
        const double f=item.kg*item.accel;
        data::ForceCurve curve;
        curve.id=car.driveCurveId;
        curve.samples={{0.,f},{12.,f*.99},{19.,f*.84},{28.,f*.52},{35.,f*.38}};
        bundle.curves.push_back(curve);
        bundle.carSpecs.push_back(car);
        data::Unit unit;
        unit.series=car.series;unit.id="u_"+code;
        unit.carIds.assign(item.cars,car.id);
        bundle.units.push_back(unit);
        data::Formation formation;
        formation.id="f_"+code;formation.units.push_back({unit.id,false});
        bundle.formations.push_back(formation);
    }
    return true;
}
} // namespace ot::game::expansion
