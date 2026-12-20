#pragma once
#include "Hapi.h"

namespace ot::game::tokyu {
static_assert(hapi::Rapid+1==sotetsu::ThroughFirst,"append-only timetable index");
inline constexpr const char* Revision="/tokyu-limited-v1";
struct StockSpec {
    data::TrainSeries series;
    const char *code,*mesh;
    int cars;
    double mass,acceleration;
};
// Load and force curves describe the playable scenario. They are not
// manufacturer limits or evidence of a particular real timetable.
inline constexpr StockSpec Fleet[]={
    {data::TrainSeries::Tokyu3020,"tokyu3020","T3020",8,31600.,0.88},
    {data::TrainSeries::Tokyu5050_4000,"tokyu5050_4000","T50504000",10,31500.,0.9},
    {data::TrainSeries::Tokyu3000,"tokyu3000","T3000",8,32400.,0.88},
    {data::TrainSeries::Tokyu3000Renewal,"tokyu3000renewal","T3000R",8,32400.,0.88},
    {data::TrainSeries::Tokyu5080,"tokyu5080","T5080",8,31400.,0.9}
};
static_assert(sizeof(Fleet)/sizeof(Fleet[0])==sotetsu::ThroughTypes,"stock selection");
inline bool append(data::ScenarioBundle& b) {
    using namespace data;
    if(b.services.size()!=sotetsu::ThroughFirst-1)return false;
    const auto ref=std::find_if(b.carSpecs.begin(),b.carSpecs.end(),[](const auto& c){return c.id=="c_e235";});
    if(ref==b.carSpecs.end())return false;
    const auto base=*ref;
    for(const auto& item:Fleet) {
        const std::string key=item.code;
        auto spec=base;
        spec.id="c_"+key;spec.modelId="train_"+key;spec.series=item.series;
        spec.massKg=item.mass;spec.lengthM=20.;
        spec.driveCurveId="drive_"+key;
        ForceCurve curve;curve.id=spec.driveCurveId;
        const double force=item.mass*item.acceleration;
        curve.samples={{0.,force},{15.,force*.97},{28.,force*.56},{34.,force*.39}};
        b.curves.push_back(curve);b.carSpecs.push_back(spec);
        Unit unit;unit.id="u_"+key;unit.series=spec.series;
        unit.carIds.assign(item.cars,spec.id);b.units.push_back(unit);
        Formation set;set.id="f_"+key;set.units.push_back({unit.id,false});b.formations.push_back(set);
    }
    for(int dir:{0,1}) {
        // Reuse the limited express stopping pattern, limits and signal data
        // of this direction. The old 24 slots and both Fukui routes stay put.
        const Service pattern=b.services[sotetsu::slotOf(dir,0,0)-1];
        if(!sotetsu::active(pattern.id) || pattern.calls.size()!=5)return false;
        for(const auto& item:Fleet){
            Service t=pattern;
            t.id=std::string("svc_so_")+(dir?"ebina_":"yokohama_")+"0_"+item.code;
            t.formationId=std::string("f_")+item.code;
            t.seed=24000+b.services.size()+1-sotetsu::First;
            b.services.push_back(t);
        }
    }
    return b.services.size()==sotetsu::ThroughLast;
}
} // namespace ot::game::tokyu
