#pragma once
#include "StationNames.h"
#include <string_view>

namespace ot::game::area {
// Schematic, ordered in the direction out of Kurihama. A blank id is a
// reference stop on another track. Only the service's own call ids can be
// used to initiate travel, including at an interchange with identical names.
struct Point { const char* name;const char* id="";const char* alternate=""; };
inline constexpr Point through[]={
    {"久里浜","kurihama"},{"衣笠","kinugasa"},{"横須賀","yokosuka"},{"田浦","taura"},
    {"東逗子","higashi_zushi"},{"逗子","zushi"},{"鎌倉","kamakura"},{"北鎌倉","kita_kamakura"},
    {"大船","ofuna"},{"戸塚","totsuka"},{"東戸塚","higashi_totsuka"},{"保土ケ谷","hodogaya"},
    {"横浜","yokohama"},{"新川崎","shin_kawasaki"},{"武蔵小杉","musashi_kosugi"},{"西大井","nishi_oi"},
    {"品川","shinagawa"},{"新橋","shimbashi"},{"東京","tokyo"},{"新日本橋","shin_nihombashi"},
    {"馬喰町","bakurocho"},{"錦糸町","kinshicho"},{"新小岩","shin_koiwa"},{"市川","ichikawa"},
    {"船橋","funabashi"},{"津田沼","tsudanuma"},{"稲毛","inage"},{"千葉","chiba"},
    {"東千葉","higashi_chiba","na_higashichiba"},{"都賀","tsuga","na_tsuga"},{"四街道","yotsukaido","na_yotsukaido"},{"物井","monoi","na_monoi"},
    {"佐倉","sakura"},{"酒々井","shisui","na_shisui"},{"成田","narita","ab_narita"},{"空港第２ビル","narita_terminal2","na_terminal2"},
    {"成田空港","narita_airport"}
};
// A connector joins two platforms, it does not authorize a stop.
inline constexpr Point local[]={
    {"両国"},{"錦糸町"},{"亀戸"},{"平井"},{"新小岩"},{"小岩"},{"市川"},{"本八幡"},{"下総中山"},
    {"西船橋"},{"船橋"},{"東船橋"},{"津田沼"},{"幕張本郷"},{"幕張"},{"新検見川"},{"稲毛"},{"西千葉"},{"千葉"}
};
inline constexpr int rapidAtLocal[]={0,22,0,0,23,0,24,0,0,0,25,0,26,0,0,0,27,0,28};
// Only the junction is shown. There is no selectable subway itinerary.
inline constexpr int tozaiJunction=9;
inline constexpr Point mainEast[]={
    through[32],{"南酒々井"},{"榎戸"},{"八街"},{"日向"},{"成東"},{"松尾"},{"横芝"},
    {"飯倉"},{"八日市場"},{"干潟"},{"旭"},{"飯岡"},{"倉橋"},{"猿田"},{"松岸"},{"銚子"}
};
inline constexpr Point naritaEast[]={
    through[34],{"久住"},{"滑河"},{"下総神崎"},{"大戸"},{"佐原","sawara"},{"香取","katori"},
    {"水郷"},{"小見川"},{"笹川"},{"下総橘"},{"下総豊里"},{"椎柴"},{"松岸"},{"銚子"}
};
inline constexpr Point abiko[]={
    through[34],{"下総松崎","ab_shimousamanzaki"},{"安食","ab_ajiki"},{"小林","ab_kobayashi"},{"木下","ab_kioroshi"},{"布佐","ab_fusa"},{"新木","ab_araki"},{"湖北","ab_kohoku"},{"東我孫子","ab_higashiabiko"},{"我孫子","ab_abiko"}
};
inline constexpr Point kashima[]={
    naritaEast[6],{"十二橋"},{"潮来"},{"延方"},{"鹿島神宮","kashima_jingu"}
};
inline constexpr Point boso[]={
    through[27],{"本千葉"},{"蘇我","soga"}
};
inline constexpr Point uchibo[]={
    boso[2],{"浜野"},{"八幡宿"},{"五井","goi"},{"姉ケ崎"},{"長浦"},{"袖ケ浦"},{"巌根"},
    {"木更津","kisarazu"},{"君津","kimitsu"},{"青堀"},{"大貫"},{"佐貫町"},{"上総湊"},{"竹岡"},
    {"浜金谷","hamakanaya"},{"保田"},{"安房勝山"},{"岩井"},{"富浦"},{"那古船形"},{"館山","tateyama"}
};
inline constexpr Point sotobo[]={
    boso[2],{"鎌取"},{"誉田"},{"土気"},{"大網","oami"},{"永田"},{"本納"},{"新茂原"},{"茂原"},
    {"八積"},{"上総一ノ宮","kazusa_ichinomiya"},{"東浪見"},{"太東"},{"長者町"},{"三門"},
    {"大原","ohara"},{"浪花"},{"御宿"},{"勝浦","katsuura"}
};
template<class T,size_t N> constexpr int sizeOf(const T(&)[N]){return int(N);}
static_assert(sizeOf(through)==37 && sizeOf(local)==19 && sizeOf(rapidAtLocal)==19);
static_assert(sizeOf(mainEast)==17 && sizeOf(naritaEast)==15 && sizeOf(abiko)==10);
template<class Calls> class Projection {
    const Calls& calls;
public:
    explicit Projection(const Calls& c):calls(c){}
    static bool matches(Point p,std::string_view id){
        return !id.empty() && (id==p.id || id==p.alternate);
    }
    int call(Point point) const {
        if(!*point.id)return -1;
        for(size_t k=0;k<calls.size();++k)
            if(matches(point,calls[k].nodeId))return int(k);
        return -1;
    }
    int throughCall(int number) const {
        return number>=1 && number<=sizeOf(through)?call(through[number-1]):-1;
    }
    template<size_t N> bool contains(const Point (&points)[N],std::string_view id) const {
        if(id.empty())return false;
        for(auto& p:points)if(matches(p,id))return true;
        return false;
    }
    bool supports() const {
        if(calls.empty())return false;
        for(auto& s:calls){
            auto& id=s.nodeId;
            if(!contains(through,id) && !contains(naritaEast,id) && !contains(kashima,id) &&
                !contains(uchibo,id) && !contains(sotobo,id) && !contains(abiko,id))return false;
        }
        return true;
    }
};
template<class Calls> Projection(const Calls&)->Projection<Calls>;
}
