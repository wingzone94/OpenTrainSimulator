#pragma once
#include <string_view>

namespace ot::game {
// The derived rapid service subdivides the four existing edges for the
// simulation. Tile and parallel-line queries still use the original datum.
struct RapidLeg {
    const char* id;
    const char* source;
    int offset;
    int length;
    const char* station;
    const char* name;
    int arrive; // relative to Tokyo departure, fictional operating schedule
};
inline constexpr RapidLeg SobuRapid[]={
    {"e_11a","e_11",0,1080,"shin_nihombashi","新日本橋",120},
    {"e_11b","e_11",1080,970,"bakurocho","馬喰町",270},
    {"e_11c","e_11",2050,2450,"kinshicho","錦糸町",540},
    {"e_12a","e_12",0,2015,"shin_koiwa","新小岩",810},
    {"e_12b","e_12",2015,1765,"ichikawa","市川",1050},
    {"e_12c","e_12",3780,3220,"funabashi","船橋",1380},
    {"e_13","e_13",0,3500,"tsudanuma","津田沼",1590},
    {"e_14a","e_14",0,4330,"inage","稲毛",2010},
    {"e_14b","e_14",4330,2170,"chiba","千葉",2280}
};
inline const RapidLeg* rapidLeg(std::string_view id) {
    if (id.size()!=5 || id[0]!='e' || id[2]!='1')return nullptr;
    for(const auto& section:SobuRapid)if(id==section.id)return &section;
    return nullptr;
}
}
