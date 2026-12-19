#pragma once
#include <string_view>
namespace ot::stock {
struct RoofOrder {
    std::string_view id;
    int cars;
    std::string_view pantograph[16];
};
inline constexpr RoofOrder roster[]={
#include "CollectorTable.inl"
};
inline constexpr int drivable=3;
inline constexpr int total=int(sizeof(roster)/sizeof(roster[0]));
inline constexpr std::string_view equipment(int slot,int index) {
    if(slot<0 || slot>=total || index<0 || index>=roster[slot].cars)return {};
    return roster[slot].pantograph[index];
}
} // namespace ot::stock
