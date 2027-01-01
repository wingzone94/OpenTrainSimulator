#pragma once
#include "Data/OTDataTypes.h"
#include "CollectorPositions.h"
#include "BranchStock.h"
#include <array>
#include <cstdint>

namespace ot::game {
enum class CarKind : uint8_t { Front, Coach, Green4, Green5 };
struct CarGeometry {
    float pitch, halfWidth, leaf, bogieCentres;
    int portals;
    std::array<float,4> doors;
};
#include "StockData.inl"
#include "BranchGeometry.inl"

inline constexpr CarGeometry HFGeometry{20.1f,1.475f,.65f,13.8f,3,{-7.11f,-.11f,6.87f}};
// Door centres follow the locally generated meshes (PhotoFleet/stock.js).
inline constexpr CarGeometry TokyuGeometry[][2]={
    {{20.f,1.394f,.65f,13.8f,4,{-7.65f,-2.85f,1.95f,6.75f}},{20.f,1.394f,.65f,13.8f,4,{-7.2f,-2.4f,2.4f,7.2f}}},
    {{20.f,1.410f,.65f,13.8f,4,{-7.51f,-2.71f,2.09f,6.89f}},{20.f,1.410f,.65f,13.8f,4,{-7.2f,-2.4f,2.4f,7.2f}}},
    {{20.f,1.394f,.65f,13.8f,4,{-7.52f,-2.72f,2.08f,6.88f}},{20.f,1.394f,.65f,13.8f,4,{-7.2f,-2.4f,2.4f,7.2f}}},
    {{20.f,1.394f,.65f,13.8f,4,{-7.51f,-2.71f,2.09f,6.89f}},{20.f,1.394f,.65f,13.8f,4,{-7.2f,-2.4f,2.4f,7.2f}}},
    {{20.f,1.394f,.65f,13.8f,4,{-7.61f,-2.81f,1.99f,6.79f}},{20.f,1.394f,.65f,13.8f,4,{-7.2f,-2.4f,2.4f,7.2f}}} // Sotetsu 20000
};
// Cars 4 and 5 of the ten-car E231-1000 and E233-3000 sets (cars.py, TOKAIDO).
inline constexpr CarGeometry TokaidoGreen{20.5f,1.45f,.81f,14.15f,2,{-5.86f,5.86f}};
inline bool tokaidoGreen(int branch) {
    return branch>=0 && branch<expansion::StockCount && (expansion::Drivers[branch].series==data::TrainSeries::SeriesE231_1000_Ten ||
        expansion::Drivers[branch].series==data::TrainSeries::SeriesE233_3000_Ten);
}
struct CarLayout {
    int series;
    CarKind kind;
    bool reverse, collector;
    bool reserve=false;
    bool additional=false;
    bool hf01=false;
    int tokyuBody=-1;
    int branch=-1;
    const CarGeometry& geometry() const {
        if(tokaidoGreen(branch) && green())return TokaidoGreen;
        if(branch>=0 && green())return kGeometry[0][int(kind)];
        if(branch>=0)return BranchGeometry[branch][kind==CarKind::Front?0:1];
        if(tokyuBody>=0)return TokyuGeometry[tokyuBody][kind==CarKind::Front?0:1];
        return hf01?HFGeometry:kGeometry[series][int(kind)];
    }
    bool green() const { return kind == CarKind::Green4 || kind == CarKind::Green5; }
    bool twoDecks() const { return green() && !(series==0 && kind==CarKind::Green5 && !tokaidoGreen(branch)); }
};

inline CarLayout carLayout(const data::PhysicalCar& car) {
    const int n=car.unitNumber;
    const int type=expansion::stock(car.series);
    if(type>=0){
        const auto entry=expansion::specFor(type,car.series==data::TrainSeries::Series227_500);
        const bool keiyo=car.series==data::TrainSeries::SeriesE233_5000;
        const int count=keiyo && car.unitCars?car.unitCars:entry.cars;
        const bool cab=n==count || (n==1 && car.series!=data::TrainSeries::SeriesEF81_24);
        const bool fourKeiyo=keiyo && (count==4 || car.unitRole==data::UnitRole::Addon);
        const int number=fourKeiyo?n+6:n;
        const bool collector=(!keiyo || !cab) && number>0 && number<=entry.cars && (entry.pantographs&(1<<(number-1)))!=0;
        // Car 9 is a 5400 in the fixed set and a 5600 in the split set.
        const bool reserve=keiyo && collector && (number==5 || (number==9 && fourKeiyo));
        // The two Green cars of the Tokaido 113, 211, E231 and E233. Car 1 of the real sets
        // is at the Atami end, while unitNumber counts from the Tokyo end.
        const int real=entry.cars+1-n;
        const bool sleeperCoach=car.series==data::TrainSeries::Series285 &&
            expansion::sunriseCoachReversed(real-1,false);
        // The service ends of the E231 and E233 pair face each other.
        const bool pair=tokaidoGreen(type) && (real==4 || real==5);
        const bool green=pair || car.series==data::TrainSeries::Series113_Shonan || car.series==data::TrainSeries::Series211_3000;
        return {BranchCab[type],cab?CarKind::Front:green && real==4?CarKind::Green4:green && real==5?CarKind::Green5:CarKind::Coach,((n==1 && entry.cars>1) || pair || sleeperCoach)!=car.reversed,collector,reserve,fourKeiyo,false,-1,type};
    }
    if(car.series==data::TrainSeries::Series521)return {2,CarKind::Front,(n==1)!=car.reversed,car.carSpecId=="c_hp520",false,false,true};
    if(car.series>=data::TrainSeries::Tokyu3020 && car.series<=data::TrainSeries::Tokyu5080){
        const int index=int(car.series)-int(data::TrainSeries::Tokyu3020);
        const int body[]={0,1,2,2,3};
        const bool ten=car.series==data::TrainSeries::Tokyu5050_4000;
        const bool end=n==1 || n==(ten?10:8);
        const bool pan=ten?(n==2 || n==5 || n==9):(n==2 || n==5 || n==7);
        return {2,end?CarKind::Front:CarKind::Coach,(n==1)!=car.reversed,pan,false,false,false,body[index]};
    }
    if(car.series>=data::TrainSeries::SeriesE233_7000) {
        const bool end=n==1 || n==10;
        return {2,end?CarKind::Front:CarKind::Coach,(n==1)!=car.reversed,
                car.series==data::TrainSeries::Sotetsu20000?(n==2 || n==5 || n==8):(n==3 || n==7 || n==9),
                false,false,false,car.series==data::TrainSeries::Sotetsu20000?4:-1};
    }
    const bool main=car.unitRole == data::UnitRole::Main;
    const bool cab=n==1 || n==(main?11:4);
    const auto k=cab?CarKind::Front:main && n==4?CarKind::Green4:
                 main && n==5?CarKind::Green5:CarKind::Coach;
    const int series=static_cast<int>(car.series);
    const auto gear=stock::equipment(series,main?11-n:15-n);
    return {series,k,(n==1)!=car.reversed,k==CarKind::Coach && !gear.empty(),
            k==CarKind::Coach && gear.size()==2,!main};
}
inline bool singleLeaf(const CarGeometry& g) {return g.portals<=2 && g.leaf>.66f;}
inline float leafCenter(const CarGeometry& g,int door,int side,float open) {
    // The Green cars, the KiHa 11 and the expresses other than the 373 have one
    // leaf per doorway. The rest close with a pair of 0.65 m leaves.
    const bool single=singleLeaf(g);
    return g.doors[door]+side*g.leaf*(single?open:(.5f+open));
}
} // namespace ot::game
