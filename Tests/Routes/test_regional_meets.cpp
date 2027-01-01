#include "Alignment.h"
#include "BranchMeets.h"
#include <cmath>
#include <iostream>
#include <set>
#include <string_view>

namespace ex=ot::game::expansion;
using T=ot::data::TrainSeries;
#define REQUIRE_MEET(expr) do { if(!(expr)){std::cerr<<id<<" at "<<__LINE__<<" "<<#expr<<"\n";return 1;} } while(false)

int main(){
    const char* id="regional";
    // Check against the actual car numbers, independently of the stock mask.
    for(auto series:{T::Series205_Musashino,T::Series209_Musashino,T::SeriesE231_Musashino}){
        const auto model=ex::stock(series);
        REQUIRE_MEET(model>=0);
        id=ex::Drivers[model].code;
        const ex::Passing opposing{ex::Route::PilotZ6,0,model,1000};
        REQUIRE_MEET(opposing.cars()==8);
        for(int n=1;n<=8;++n){
            const bool collector=n==2 || n==6;
            ot::data::PhysicalCar car{};
            car.series=series;
            car.unitNumber=n;
            for(bool reversed:{false,true}){
                car.reversed=reversed;
                REQUIRE_MEET(ot::game::carLayout(car).collector==collector);
            }
            REQUIRE_MEET((opposing.part(8-n)==ex::Passing::Power)==collector);
        }
    }
    // Use the generated services and actual stop times. The formation
    // transaction at Honda is independent of all the JE meeting sites.
    ot::data::ScenarioBundle pack;
    pack.services.resize(ex::Last);
    REQUIRE_MEET(ex::appendTrials(pack,true));
    std::set<ex::Route> routes;
    std::set<const ex::Passing*> exercised;
    unsigned services=0,encounters=0,loops=0;
    for(size_t i=0;i<std::size(ex::Trials);++i){
        const auto& work=ex::Trials[i];
        if(!ex::revisedRegional(work.route))continue;
        id=work.id;
        const auto& service=pack.services[ex::Last+i];
        REQUIRE_MEET(service.id==id && service.calls.size()>=2);
        const auto* info=ex::get(work.route);
        REQUIRE_MEET(info);
        ot::data::ResolvedPath path;
        path.id=service.pathId;
        path.totalLengthM=info->length();
        for(int j=0;j<info->count;++j)path.cumulativeM.push_back(info->stops[j].m);
        ot::rail::BranchTrack line;
        line.reset(path);
        REQUIRE_MEET(line.info==info);
        const auto era=ex::regionalEra(&work);
        const auto player=ex::Drivers[work.model].series;
        REQUIRE_MEET(era!=ex::MeetEra::Any);
        std::set<double> locations;
        for(const auto& e:ex::Traffic){
            if(e.route!=work.route || (e.era!=ex::MeetEra::Any && e.era!=era))continue;
            const double m=e.at(line);
            REQUIRE_MEET(m>0. && m<path.totalLengthM && e.length()>0.);
            REQUIRE_MEET(locations.insert(m).second);
            const auto series=ex::Drivers[e.model].series;
            if(player==T::Series205_Musashino)
                REQUIRE_MEET(series==T::Series205_Musashino || series==T::Series205_Keiyo);
            if(player==T::SeriesKiHa52)REQUIRE_MEET(series==T::SeriesKiHa52);
            if(player==T::SeriesKiHa75)REQUIRE_MEET(series!=T::Series315_3000);
            if(ex::oito(e.route) && (player==T::SeriesKiHa52 || player==T::SeriesKiHa120))
                REQUIRE_MEET(series==player && std::string_view(info->stops[e.station].name)=="根知");
            if(e.loop()){
                const auto plan=line.station(e.station);
                REQUIRE_MEET(plan.roads>1 && plan.other>=1 && plan.other<plan.roads);
                REQUIRE_MEET(e.length()<=20.*line.cars());
                ++loops;
            }else{
                REQUIRE_MEET(!info->single(m) && e.station>=0 && e.station+1<info->count);
                REQUIRE_MEET(m>line.mark(e.station)+300. && m+e.length()<line.mark(e.station+1)-500.);
            }
            const double scheduled=ex::meetingTime(path,service,m);
            REQUIRE_MEET(scheduled>0.);
            const auto tick=uint64_t(std::llround(60.*scheduled));
            const auto hit=ex::encounter(line,path,service,m,tick);
            const auto again=ex::encounter(line,path,service,m,tick);
            REQUIRE_MEET(hit.train==&e && again.train==&e && hit.front==again.front);
            double previous=path.totalLengthM;
            for(int delta=-90;delta<=90;delta+=2){
                const auto now=int64_t(tick)+delta*60;
                if(now<0)continue;
                const auto sample=ex::encounter(line,path,service,m,uint64_t(now));
                if(!sample.train){REQUIRE_MEET(!e.loop());continue;}
                REQUIRE_MEET(sample.train==&e && sample.speedKmh>=0. && sample.front<=previous);
                previous=sample.front;
                const auto rear=sample.front+e.length();
                REQUIRE_MEET(sample.front>0. && rear<path.totalLengthM);
                if(e.loop()){
                    REQUIRE_MEET(sample.front>=line.mark(e.station)-20.*line.cars());
                    REQUIRE_MEET(rear<=line.mark(e.station));
                }else{
                    REQUIRE_MEET(sample.front>=line.mark(e.station)+300. && rear<=line.mark(e.station+1)-500.);
                }
                // Sample both coupling planes and the full consist on
                // the actual road used by BranchTraffic, including curves.
                const int count=int(std::ceil(e.length()/2.));
                for(int j=0;j<=count;++j){
                    const double x=sample.front+e.length()*j/count;
                    REQUIRE_MEET(line.returnRoad(x)>=3.99);
                    if(!e.loop())REQUIRE_MEET(!info->single(x));
                }
            }
            exercised.insert(&e);++encounters;
        }
        REQUIRE_MEET(!locations.empty());
        routes.insert(work.route);++services;
    }
    id="coverage";
    for(const auto& e:ex::Traffic)if(ex::revisedRegional(e.route))REQUIRE_MEET(exercised.count(&e)==1);
    for(const auto& info:ex::Pilots)if(ex::revisedRegional(info.route))REQUIRE_MEET(routes.count(info.route)==1);
    REQUIRE_MEET(routes.size()==44 && loops>0 && loops<encounters);
    std::cout<<routes.size()<<" paths, "<<services<<" services, "<<exercised.size()
             <<" choices, "<<encounters<<" encounters including "<<loops<<" station loops\n";
}
