#include "Alignment.h"
#include "BranchMeets.h"
#include <cmath>
#include <iostream>
#include <set>
#include <string>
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
    // Check actual leading positions for both directions, separately
    // from the unit-number tests. Include through trains to Omiya.
    for(auto series:{T::Series205_Musashino,T::Series209_Musashino,T::SeriesE231_Musashino}){
        using R=ex::Route;
        for(auto route:{R::PilotZ6,R::PilotZ7,R::PilotZ8,R::PilotZ9,R::PilotZA,R::PilotZB,R::PilotZC,R::PilotZD}){
            const bool one=route==R::PilotZ6 || route==R::PilotZ9 || route==R::PilotZA || route==R::PilotZC;
            REQUIRE_MEET(ex::reverseCoastalView(route,series,8,8)==one);
            const ex::Passing other{route,-1,ex::stock(series),1000};
            for(int n=1;n<=8;++n)
                REQUIRE_MEET((other.part(one?8-n:n-1)==ex::Passing::Power)==(n==2 || n==6));
        }
    }
    for(auto series:{T::Series103_Keiyo,T::Series201_Keiyo,T::Series205_Keiyo,T::Series209_Keiyo}){
        using R=ex::Route;
        id=ex::Drivers[ex::stock(series)].code;
        for(auto route:{R::PilotZ4,R::PilotZ5}){
            const bool one=route==R::PilotZ5;
            REQUIRE_MEET(ex::reverseCoastalView(route,series,10,10)==one);
            const ex::Passing other{route,-1,ex::stock(series),1000};
            for(int n=1;n<=10;++n){
                const bool pan=series==T::Series209_Keiyo?(n==3 || n==8):
                    n==3 || n==9 || n==(series==T::Series201_Keiyo?5:6);
                ot::data::PhysicalCar car{};car.series=series;car.unitNumber=n;
                REQUIRE_MEET(ot::game::carLayout(car).collector==pan);
                REQUIRE_MEET((other.part(one?10-n:n-1)==ex::Passing::Power)==pan);
            }
        }
    }
    // Physical car numbers are counted from the Tsudanuma / Toyo end.
    // Do not derive the expected locations from the production bit masks.
    for(auto series:{T::Series209_Keihin,T::Series209_500_Keihin,T::Series209_500,
                     T::Series209_Keiyo,T::SeriesE231_Joban,T::SeriesE231_900,
                     T::SeriesE231_800,T::Metro05,T::Metro07,T::Metro15000,T::Toyo2000}){
        const int model=ex::stock(series);
        REQUIRE_MEET(model>=0);
        id=ex::Drivers[model].code;
        const bool east=series==T::SeriesE231_800 || series==T::Metro05 ||
            series==T::Metro07 || series==T::Metro15000 || series==T::Toyo2000;
        const auto route=series==T::Toyo2000?ex::Route::ToyoThrough:
            east?ex::Route::TozaiThrough:
            series==T::Series209_Keihin?ex::Route::KeihinRefresh:
            series==T::Series209_500_Keihin?ex::Route::KeihinTohoku:
            series==T::Series209_Keiyo?ex::Route::PilotZ4:
            series==T::SeriesE231_Joban?ex::Route::JobanDown:ex::Route::ChuoLocal;
        const ex::Passing opposing{route,-1,model,1000};
        REQUIRE_MEET(opposing.cars()==10);
        for(int n=1;n<=10;++n){
            const bool raised=series==T::Metro07?(n==2 || n==4 || n==7 || n==9):
                east?(n==2 || n==5 || n==8):(n==3 || n==8);
            ot::data::PhysicalCar car{};
            car.series=series;
            car.unitNumber=11-n;
            for(bool backwards:{false,true}){
                car.reversed=backwards;
                REQUIRE_MEET(ot::game::carLayout(car).collector==raised);
            }
            REQUIRE_MEET((opposing.part(10-n)==ex::Passing::Power)==raised);
        }
    }
    {
        id="KE5 view";
        using R=ex::Route;
        constexpr T ke5=T::SeriesE233_5000;
        REQUIRE_MEET(ex::reverseCoastalView(R::PilotZ5,ke5,10,10));
        REQUIRE_MEET(!ex::reverseCoastalView(R::PilotZ5,ke5,1,10));
        REQUIRE_MEET(!ex::reverseCoastalView(R::PilotZ4,ke5,10,10));
        REQUIRE_MEET(!ex::reverseCoastalView(R::PilotZ5,T::Series321,10,10));
        for(auto down:{R::PilotZ0,R::PilotZ2}){
            REQUIRE_MEET(!ex::reverseCoastalView(down,ke5,10,10));
            REQUIRE_MEET(std::string_view(ex::keiyoPortionSign(down,true))=="Naruto");
            REQUIRE_MEET(std::string_view(ex::keiyoPortionSign(down,false))=="Katsuura");
        }
        for(auto up:{R::PilotZ1,R::PilotZ3})for(bool four:{false,true}){
            REQUIRE_MEET(!ex::reverseCoastalView(up,ke5,1,four?4:6));
            REQUIRE_MEET(std::string_view(ex::keiyoPortionSign(up,four))=="Tokyo");
        }
    }
    // Exercise the real encounter list in both directions, including the
    // Musashino through pair. A fixed set has no spare on car 9.
    {
        id="KE5 fixed";
        using P=ex::Passing;
        using R=ex::Route;
        std::set<R> checked;
        for(const auto& train:ex::Traffic){
            if(train.model!=ex::stock(T::SeriesE233_5000))continue;
            checked.insert(train.route);
            const bool down=train.route==R::PilotZ1 || train.route==R::PilotZ3 ||
                            train.route==R::PilotZ5 || train.route==R::PilotZ9;
            REQUIRE_MEET(train.cars()==10);
            for(int i=0;i<10;++i){
                const int n=down?10-i:i+1;
                const auto piece=train.part(i);
                const auto expected=i==0?P::Front:i==9?P::Tail:n==5?P::SparePower:
                                    (n==3 || n==9)?P::Power:P::Middle;
                REQUIRE_MEET(piece==expected);
                ot::data::PhysicalCar car{};
                car.series=T::SeriesE233_5000;car.unitCars=10;car.unitNumber=n;
                const auto layout=ot::game::carLayout(car);
                REQUIRE_MEET(layout.reserve==(piece==P::SparePower));
                REQUIRE_MEET(layout.collector==(piece==P::SparePower || piece==P::Power));
                REQUIRE_MEET(train.part(i,true)!=P::SparePower);
                REQUIRE_MEET((train.part(i,true)==P::Power)==(i==1 || i==5 || i==7));
            }
        }
        const std::set<R> routes{R::PilotZ0,R::PilotZ1,R::PilotZ2,R::PilotZ3,
                                 R::PilotZ4,R::PilotZ5,R::PilotZ8,R::PilotZ9};
        REQUIRE_MEET(checked==routes);
    }
    {
        using R=ex::Route;
        std::set<R> seen;
        for(const auto& train:ex::Traffic){
            if(train.route<R::PilotZ0 || train.route>R::PilotZD)continue;
            id=train.mesh();
            seen.insert(train.route);
            std::string_view badge=train.coastalBadge();
            const bool keiyo=badge.front()=='K';
            const char* expected=nullptr;
            switch(train.route){
            case R::PilotZ0:case R::PilotZ2:case R::PilotZ4:case R::PilotZ8:expected="Tokyo";break;
            case R::PilotZ1:case R::PilotZ3:case R::PilotZ5:expected="Soga";break;
            case R::PilotZ6:case R::PilotZA:case R::PilotZC:expected="Fuchu";break;
            case R::PilotZ7:case R::PilotZB:expected="Nishi";break;
            case R::PilotZ9:expected=keiyo?"Soga":"Fuchu";break;
            case R::PilotZD:expected="Makuhari";break;
            default:break;
            }
            REQUIRE_MEET(expected && std::string_view(train.board())==expected);
            REQUIRE_MEET(!*train.board(true));
            REQUIRE_MEET(badge=="K5L" || badge=="K205" || badge=="K201" || badge=="K209" ||
                         badge=="U205" || badge=="U209" || badge=="U231");
        }
        REQUIRE_MEET(seen.size()==14);
    }
    {
        id="W321";
        const auto line=ex::Route::TokaidoKansai;
        REQUIRE_MEET(ex::reverse321View(line,T::Series321,7,7));
        REQUIRE_MEET(!ex::reverse321View(line,T::Series321,1,7));
        int visitors=0;
        for(const auto& other:ex::Traffic)if(other.model==ex::stock(T::Series321)){
            ++visitors;
            REQUIRE_MEET(other.powered321Cab() && !other.powered321Cab(true));
            for(int n=1;n<=7;++n){
                ot::data::PhysicalCar car{};car.series=T::Series321;car.unitNumber=n;
                const bool pan=n==2 || n==5 || n==7;
                REQUIRE_MEET(ot::game::carLayout(car).collector==pan);
                const bool picked=n==7?other.powered321Cab():other.part(7-n)==ex::Passing::Power;
                REQUIRE_MEET(picked==pan);
            }
        }
        REQUIRE_MEET(visitors>0);
    }
    {
        id="W285";
        const float scale=ex::cabSpeedScale(T::Series285,false);
        REQUIRE_MEET(scale==160.f && ex::cabSpeedScale(T::Series285,true)==140.f);
        REQUIRE_MEET(ex::cabSpeedScale(T::Series321,false)==140.f);
        for(int tick=0;tick<=32;++tick)
            REQUIRE_MEET(std::abs(ex::speedNeedleRadians(tick*5.f,scale)-(-2.33+4.66*tick/32.))<1e-6);
        REQUIRE_MEET(ex::speedNeedleRadians(-1.f,scale)==-2.33f && ex::speedNeedleRadians(170.f,scale)==2.33f);
        const ex::Passing visitor{ex::Route::TokaidoEast,-1,ex::stock(T::Series285),94500};
        REQUIRE_MEET(visitor.cars()==7 && std::abs(visitor.length()-149.84)<.0001);
        const char* west[]={"Mid","Pan","Deluxe","Nobi","Mid"};
        for(int n=1;n<6;++n){
            REQUIRE_MEET(std::string(ex::sunriseCoach(n,false))==west[n-1]);
            REQUIRE_MEET(std::string(ex::sunriseCoach(n,true))==west[5-n]);
            const auto part=visitor.part(n);
            const char* role=part==ex::Passing::SparePower?visitor.extraPowerRole():
                part==ex::Passing::DoubleDeck?visitor.doubleDeckRole():part==ex::Passing::Power?"Pan":"Mid";
            REQUIRE_MEET(std::string(role)==west[5-n]);
            REQUIRE_MEET(visitor.part(n,true)==((n==2 || n==4)?ex::Passing::Power:ex::Passing::Middle));
        }
        for(int n=0;n<7;++n)
            REQUIRE_MEET(std::abs(visitor.pitch(n)-(n==0 || n==6?21.67:21.3))<.0001);
    }
    for(bool toNamba:{false,true}){
        id="ND620";
        const auto line=toNamba?ex::Route::PilotZI:ex::Route::PilotZJ;
        const ex::Passing opposing{line,-1,ex::stock(T::Series201_Yamatoji),1000};
        REQUIRE_MEET(opposing.cars()==6);
        for(int i=0;i<6;++i){
            const bool fromNambaEnd=i==1 || i==3;
            const bool fromKamoEnd=i==2 || i==4;
            REQUIRE_MEET(ex::yamatojiCollector(i,toNamba)==(toNamba?fromNambaEnd:fromKamoEnd));
            REQUIRE_MEET((opposing.part(i)==ex::Passing::Power)==(toNamba?fromKamoEnd:fromNambaEnd));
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
