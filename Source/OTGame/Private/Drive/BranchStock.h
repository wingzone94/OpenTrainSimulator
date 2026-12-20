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
    {data::TrainSeries::Series113_Okayama,"113_okayama","113系 岡山",4,39000.,0.59,20.,3,"U113",2},
    {data::TrainSeries::Series223_5000,"223_5000","223系5000番台",2,36800.,0.74,20.,3,"U223",1},
    {data::TrainSeries::Series227_500,"227_500","227系500番台 Urara",2,36200.,0.77,20.,3,"U227",1},
    {data::TrainSeries::SeriesE131_0,"e131_0","E131系0番台",2,34000.,0.82,20.,4,"A131",1}
};
inline constexpr int StockCount=int(sizeof(Drivers)/sizeof(Drivers[0]));
constexpr int stock(data::TrainSeries series) {
    const int i=int(series)-int(Drivers[0].series);
    return i>=0 && i<StockCount && Drivers[i].series==series?i:-1;
}
static_assert(stock(data::TrainSeries::SeriesE131_0)==StockCount-1,"Train series order");
inline bool addRollingStock(data::ScenarioBundle& bundle){
    const auto it=std::find_if(bundle.carSpecs.begin(),bundle.carSpecs.end(),[](const auto& spec){return spec.id=="c_e235";});
    if(it==bundle.carSpecs.end())return false;
    const auto base=*it;
    for(const auto& item:Drivers){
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
