#pragma once
#include <string_view>

namespace ot::game {
// Geographic order for platform textures and timetable lookups.
// A slot is local to the backing array and is never typeset.
inline constexpr std::string_view kStationNames[]={
    "久里浜",
    "衣笠",
    "横須賀",
    "田浦",
    "東逗子",
    "逗子",
    "鎌倉",
    "北鎌倉",
    "大船",
    "戸塚",
    "東戸塚",
    "保土ケ谷",
    "横浜",
    "新川崎",
    "武蔵小杉",
    "西大井",
    "品川",
    "新橋",
    "東京",
    "新日本橋",
    "馬喰町",
    "錦糸町",
    "新小岩",
    "市川",
    "船橋",
    "津田沼",
    "稲毛",
    "千葉",
    "東千葉",
    "都賀",
    "四街道",
    "物井",
    "佐倉",
    "酒々井",
    "成田",
    "空港第２ビル",
    "成田空港",
    "東神奈川",
    "新子安",
    "鶴見",
    "川崎",
    "蒲田",
    "大森",
    "大井町",
    "両国",
    "亀戸",
    "平井",
    "小岩",
    "本八幡",
    "下総中山",
    "西船橋",
    "東船橋",
    "幕張本郷",
    "幕張",
    "新検見川",
    "西千葉",
};
constexpr int numStations=int(sizeof(kStationNames)/sizeof(kStationNames[0]));
static_assert(numStations==56,"station order changed");
inline constexpr int stationIndex(std::string_view name) {
    if (name=="保土ヶ谷")name="保土ケ谷";
    if (name=="空港第2ビル")name="空港第２ビル";
    for(int i=0;i<numStations;++i) if(kStationNames[i]==name)return i;
    return -1;
}
// The 4K physical sign atlas packs only the stops with three-dimensional
// platforms. All other locations use just the timetable name.
inline constexpr int platformSlot(int index) {
    return index>=0 && index<28?index:index==32?28:index>=34 && index<=36?index-5:-1;
}
// All geographic names below belong to the built-in through services only.
// The arrival at Soga has two passenger route names on the same track.
inline constexpr bool uchiboBound(std::string_view end) {
    return end=="kimitsu" || end=="tateyama";
}
inline constexpr const char* stationLine(std::string_view name,std::string_view end) {
    const int pos=stationIndex(name);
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
    if (name=="熊ノ平")return "信越本線";
    if (name=="蘇我")return uchiboBound(end)?"内房線":"外房線";
    if (name=="五井" || name=="木更津" || name=="君津" || name=="浜金谷" || name=="館山")return "内房線";
    if (name=="大網" || name=="上総一ノ宮" || name=="大原" || name=="勝浦")return "外房線";
    return "";
}
} // namespace ot::game
