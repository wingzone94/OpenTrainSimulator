#pragma once
#include <string_view>

namespace ot::game {
// Identical order to Tools/RailArt/jo_sources.csv. JO numbers refer to the
// through line. Distinct parallel platforms use their own JK or JB identifier.
struct NumberedStation {
    std::string_view code;
    std::string_view name;
};
inline constexpr NumberedStation kStationNumbers[]={
    {"JO01","久里浜"},
    {"JO02","衣笠"},
    {"JO03","横須賀"},
    {"JO04","田浦"},
    {"JO05","東逗子"},
    {"JO06","逗子"},
    {"JO07","鎌倉"},
    {"JO08","北鎌倉"},
    {"JO09","大船"},
    {"JO10","戸塚"},
    {"JO11","東戸塚"},
    {"JO12","保土ケ谷"},
    {"JO13","横浜"},
    {"JO14","新川崎"},
    {"JO15","武蔵小杉"},
    {"JO16","西大井"},
    {"JO17","品川"},
    {"JO18","新橋"},
    {"JO19","東京"},
    {"JO20","新日本橋"},
    {"JO21","馬喰町"},
    {"JO22","錦糸町"},
    {"JO23","新小岩"},
    {"JO24","市川"},
    {"JO25","船橋"},
    {"JO26","津田沼"},
    {"JO27","稲毛"},
    {"JO28","千葉"},
    {"JO29","東千葉"},
    {"JO30","都賀"},
    {"JO31","四街道"},
    {"JO32","物井"},
    {"JO33","佐倉"},
    {"JO34","酒々井"},
    {"JO35","成田"},
    {"JO36","空港第２ビル"},
    {"JO37","成田空港"},
    {"JK13","東神奈川"},
    {"JK14","新子安"},
    {"JK15","鶴見"},
    {"JK16","川崎"},
    {"JK17","蒲田"},
    {"JK18","大森"},
    {"JK19","大井町"},
    {"JB21","両国"},
    {"JB23","亀戸"},
    {"JB24","平井"},
    {"JB26","小岩"},
    {"JB28","本八幡"},
    {"JB29","下総中山"},
    {"JB30","西船橋"},
    {"JB32","東船橋"},
    {"JB34","幕張本郷"},
    {"JB35","幕張"},
    {"JB36","新検見川"},
    {"JB38","西千葉"},
};
constexpr int numStations=int(sizeof(kStationNumbers)/sizeof(kStationNumbers[0]));
static_assert(numStations<=56,"station atlas full");
inline constexpr int stationIcon(std::string_view name) {
    if (name=="保土ヶ谷")name="保土ケ谷";
    if (name=="空港第2ビル")name="空港第２ビル";
    for(int i=0;i<numStations;++i) if(kStationNumbers[i].name==name)return i;
    return -1;
}
// The 4K physical sign atlas packs only the stops with three-dimensional
// platforms. Preserve all JO indices of the HUD and wide-area map.
inline constexpr int platformSlot(int icon) {
    return icon>=0 && icon<28?icon:icon==32?28:icon>=34 && icon<=36?icon-5:-1;
}
// These codes belong to the interchange station, not to every operator
// at that site. Keep full three-letter tabs on the through and pass-by HUD.
struct HubCode {std::string_view name,letters;};
inline constexpr HubCode kHubs[]={
    {"大船","OFN"},{"戸塚","TTK"},{"横浜","YHM"},{"武蔵小杉","MKG"},
    {"品川","SGW"},{"新橋","SMB"},{"東京","TYO"},{"川崎","KWS"}
};
inline constexpr std::string_view stationHub(std::string_view station) {
    for(auto h:kHubs)if(h.name==station)return h.letters;
    return "";
}
inline constexpr std::string_view transferHub(std::string_view station,std::string_view route) {
    return route.size()==4 && route.front()=='J'?stationHub(station):"";
}
// All geographic names below belong to the built-in through services only.
// The arrival at Soga has two passenger route names on the same track.
inline constexpr bool uchiboBound(std::string_view end) {
    return end=="kimitsu" || end=="tateyama";
}
inline constexpr const char* stationLine(std::string_view name,std::string_view end) {
    const int pos=stationIcon(name);
    if (pos>=0) {
        if (pos<19)return "横須賀線";
        if (pos<28)return "総武快速線";
        if (pos<33)return "総武本線";
        if (pos<37)return "成田線";
        if (pos<44)return "京浜東北線";
        return "中央・総武線";
    }
    if (name=="佐原" || name=="香取")return "成田線";
    if (name=="鹿島神宮")return "鹿島線";
    if (name=="蘇我")return uchiboBound(end)?"内房線":"外房線";
    if (name=="五井" || name=="木更津" || name=="君津" || name=="浜金谷" || name=="館山")return "内房線";
    if (name=="大網" || name=="上総一ノ宮" || name=="大原" || name=="勝浦")return "外房線";
    return "";
}
struct StationCrop {
    int u,v,w,h;
};
inline constexpr StationCrop iconRect(int slot,bool full) {
    const int u=slot%8*128,v=slot/8*144;
    return full?StationCrop{u+12,v+10,103,124}:StationCrop{u+20,v+38,87,87};
}
inline constexpr StationCrop iconRect(int slot) {
    return iconRect(slot,slot>=0 && slot<numStations && !stationHub(kStationNumbers[slot].name).empty());
}
}
