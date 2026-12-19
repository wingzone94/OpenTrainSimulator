#pragma once
#include "StationNumbers.h"
#include <array>
#include <cstdint>

namespace ot::game {
// The current interchange network is an optional aid even for heritage stock.
// This is not a dated timetable or a promise of a timed connection.
// See docs/StationNumbers.md for the source of each code.
struct Change {
    const char* code;
    const char* name;
    uint32_t rgb;
};
struct Interchange {
    std::array<Change,10> lines{};
    int count=0;
    constexpr void add(const char* code,const char* name,uint32_t rgb) {
        lines[count++]={code,name,rgb};
    }
};
inline constexpr bool connectsSoon(bool bundled,bool running,double remaining) {
    return bundled && running && remaining>=0. && remaining<=400.;
}
struct TransferPage {
    int number,total,first,limit,capacity;
};
// Keep the lower edge, height and header fixed when the second page has
// fewer rows. Use 60 Hz simulation time, never wall time or render frames.
inline constexpr TransferPage transferPage(int count,uint64_t elapsedTicks) {
    const int total=count>4?2:1;
    const int rows=(count+total-1)/total;
    const int page=int((elapsedTicks/240)%total);
    const int limit=(page+1)*rows;
    return {page+1,total,page*rows,limit<count?limit:count,rows};
}
struct TransferClock {
    uint64_t session=0,generation=0,call=0,started=0;
    bool active=false;
    uint64_t elapsed(uint64_t trip,uint64_t revision,uint64_t stop,uint64_t tick) {
        if (!active || session!=trip || generation!=revision || call!=stop || tick<started) {
            session=trip;generation=revision;call=stop;started=tick;active=true;
        }
        return tick-started;
    }
};
// Input is a *scheduled call* ID, never a RouteGuide proximity point.
inline constexpr Interchange connections(std::string_view call,std::string_view end) {
    Interchange r;
    if (call=="kurihama") r.add("KK67","京急久里浜線",0xef5971);
    if (call=="zushi") {
        r.add("JS06","湘南新宿ライン",0xff7857);
        r.add("KK53","京急逗子線  逗子・葉山",0xf3536a);
    } else if (call=="kamakura") {
        r.add("JS07","湘南新宿ライン",0xff7857);
        r.add("EN15","江ノ島電鉄線",0x64cb93);
    } else if (call=="kita_kamakura") {
        r.add("JS08","湘南新宿ライン",0xff7857);
    } else if (call=="ofuna") {
        r.add("JT07","東海道線",0xff9a32);
        r.add("JK01","根岸線",0x46c9ff);
        r.add("JS09","湘南新宿ライン",0xff7857);
        r.add("SMR1","湘南モノレール",0xff6265);
    } else if (call=="totsuka") {
        r.add("JT06","東海道線",0xff9a32);
        r.add("JS10","湘南新宿ライン",0xff7857);
        r.add("B06","ブルーライン",0x5dc0ff);
    } else if (call=="higashi_totsuka") {
        r.add("JS11","湘南新宿ライン",0xff7857);
    } else if (call=="hodogaya") {
        r.add("JS12","湘南新宿ライン",0xff7857);
    } else if (call=="yokohama") {
        r.add("JT05","東海道線",0xff9a32);
        r.add("JK12","京浜東北・根岸線",0x46c9ff);
        r.add("JS13","湘南新宿ライン",0xff7857);
        r.add("KK37","京急本線",0xf3536a);
        r.add("TY21","東急東横線",0xff5270);
        r.add("MM01","みなとみらい線",0x63b9ff);
        r.add("SO01","相鉄線",0x6cb4ff);
        r.add("B20","ブルーライン",0x5dc0ff);
    } else if (call=="shin_kawasaki") {
        r.add("JS14","湘南新宿ライン",0xff7857);
    } else if (call=="musashi_kosugi") {
        r.add("JS15","湘南新宿ライン",0xff7857);
        r.add("JN07","南武線",0xffcd4d);
        r.add("","相鉄線直通",0x6cb4ff);
        r.add("TY11","東急東横線",0xff5270);
        r.add("MG11","東急目黒線",0x59c6ff);
    } else if (call=="nishi_oi") {
        r.add("JS16","湘南新宿ライン",0xff7857);
        r.add("","相鉄線直通",0x6cb4ff);
    } else if (call=="shinagawa") {
        r.add("JT03","東海道線",0xff9a32);
        r.add("JY25","山手線",0x97d64d);
        r.add("JK20","京浜東北線",0x46c9ff);
        r.add("KK01","京急本線",0xf3536a);
        r.add("","東海道新幹線",0x6bc3ff);
    } else if (call=="shimbashi") {
        r.add("JT02","東海道線",0xff9a32);
        r.add("JY29","山手線",0x97d64d);
        r.add("JK24","京浜東北線",0x46c9ff);
        r.add("G08","銀座線",0xffb732);
        r.add("A10","都営浅草線",0xfa6b89);
        r.add("U01","ゆりかもめ",0x57ceff);
    } else if (call=="tokyo") {
        r.add("JY01","山手線",0x97d64d);
        r.add("JK26","京浜東北線",0x46c9ff);
        r.add("JC01","中央線快速",0xff7645);
        r.add("JE01","京葉線",0xff5388);
        r.add("JT01","東海道線",0xff9a32);
        r.add("JU01","上野東京ライン",0xff9a32);
        r.add("M17","丸ノ内線",0xff5365);
        r.add("","東海道新幹線",0x6bc3ff);
        r.add("","東北・山形・秋田新幹線",0x73d8ab);
        r.add("","上越・北陸新幹線",0x73d8ab);
    } else if (call=="chiba") {
        r.add("JB39","中央・総武線各駅停車",0xffcb32);
        if (end=="narita_airport" || end=="kashima_jingu") {
            r.add("","内房線",0x59bfff);
            r.add("","外房線",0xff686a);
        } else {
            r.add("JO28","総武本線・成田線",0x6aaaff);
            if (uchiboBound(end))r.add("","外房線",0xff686a);
            else r.add("","内房線",0x59bfff);
        }
        r.add("KS59","京成千葉線",0x66b7ff);
        r.add("CM03","千葉都市モノレール",0x7ed7ff);
    } else if (call=="sakura") {
        r.add("JO33","総武本線  銚子方面",0xffcf4f);
    } else if (call=="narita") {
        r.add("JO35","成田線  我孫子方面",0x8bd660);
        if (end=="narita_airport")r.add("JO35","成田線  佐原方面",0x8bd660);
        else r.add("JO35","成田線  空港方面",0x8bd660);
        r.add("KS40","京成本線  京成成田",0x66b7ff);
    } else if (call=="narita_airport") {
        r.add("KS42","京成本線",0x66b7ff);
        r.add("KS42","成田スカイアクセス線",0xff9d49);
    } else if (call=="sawara") r.add("","成田線  銚子方面",0x8bd660);
    else if (call=="kashima_jingu") r.add("","鹿島臨海鉄道  大洗鹿島線",0xf65e66);
    else if (call=="soga") {
        r.add("JE18","京葉線",0xff5388);
        if (uchiboBound(end))r.add("","外房線",0xff686a);
        else r.add("","内房線",0x59bfff);
    } else if (call=="kisarazu") r.add("","久留里線",0x83cf96);
    else if (call=="ohara") r.add("","いすみ鉄道  いすみ線",0xffda55);
    return r;
}
} // namespace ot::game
