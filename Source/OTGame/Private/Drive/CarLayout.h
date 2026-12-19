#pragma once
#include "Data/OTDataTypes.h"
#include "CollectorPositions.h"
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

struct CarLayout {
    int series;
    CarKind kind;
    bool reverse, collector;
    bool reserve=false;
    bool additional=false;
    const CarGeometry& geometry() const { return kGeometry[series][int(kind)]; }
    bool green() const { return kind == CarKind::Green4 || kind == CarKind::Green5; }
    bool twoDecks() const { return green() && !(series==0 && kind==CarKind::Green5); }
};

inline CarLayout carLayout(const data::PhysicalCar& car) {
    const int n=car.unitNumber;
    const bool main=car.unitRole == data::UnitRole::Main;
    const bool cab=n==1 || n==(main?11:4);
    const auto k=cab?CarKind::Front:main && n==4?CarKind::Green4:
                 main && n==5?CarKind::Green5:CarKind::Coach;
    const int series=static_cast<int>(car.series);
    const auto gear=stock::equipment(series,main?11-n:15-n);
    return {series,k,(n==1)!=car.reversed,k==CarKind::Coach && !gear.empty(),
            k==CarKind::Coach && gear.size()==2,!main};
}
inline float leafCenter(const CarGeometry& g,int door,int side,float open) {
    return g.doors[door]+side*g.leaf*(g.portals==2?open:(.5f+open));
}
} // namespace ot::game

