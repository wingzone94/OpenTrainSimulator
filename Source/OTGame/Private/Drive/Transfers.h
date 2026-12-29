#pragma once
#include "StationNames.h"
#include <array>
#include <cstdint>
#include <cstddef>

namespace ot::game {
// The current interchange network is an optional aid even for heritage stock.
// This is not a dated timetable or a promise of a timed connection.
struct Change {
    const char* name;
    uint32_t rgb;
};
struct Interchange {
    std::array<Change,10> lines{};
    int count=0;
    constexpr void add(const char* name,uint32_t rgb) {
        for(int i=0;i<count;++i)if(std::string_view(lines[i].name)==name)return;
        if(count<int(lines.size()))lines[count++]={name,rgb};
    }
};
struct TransferRow {
    std::string_view call;
    std::array<Change,10> lines;
    int count;
};
#include "RegionalTransfers.inl"
// Sorted lookup by scheduled call ID (not displayed name, which can be
// duplicated on distinct routes). No runtime CSV or audio file is required.
inline constexpr Interchange regionalConnections(std::string_view call) {
    size_t first=0,last=sizeof(RegionalTransfers)/sizeof(RegionalTransfers[0]);
    while(first<last) {
        const size_t mid=first+(last-first)/2;
        if(RegionalTransfers[mid].call<call)first=mid+1;
        else last=mid;
    }
    if(first==sizeof(RegionalTransfers)/sizeof(RegionalTransfers[0]) ||
       RegionalTransfers[first].call!=call)return {};
    const auto& row=RegionalTransfers[first];
    return {row.lines,row.count};
}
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
inline constexpr Interchange connections(std::string_view call,std::string_view end,
                                          std::string_view service={}) {
    Interchange r;
    if (call=="kurihama") r.add("京急久里浜線",0xef5971);
    if (call=="zushi") {
        r.add("湘南新宿ライン",0xff7857);
        r.add("京急逗子線  逗子・葉山",0xf3536a);
    } else if (call=="kamakura") {
        r.add("湘南新宿ライン",0xff7857);
        r.add("江ノ島電鉄線",0x64cb93);
    } else if (call=="kita_kamakura") {
        r.add("湘南新宿ライン",0xff7857);
    } else if (call=="ofuna") {
        r.add("東海道線",0xff9a32);
        r.add("根岸線",0x46c9ff);
        r.add("湘南新宿ライン",0xff7857);
        r.add("湘南モノレール",0xff6265);
    } else if (call=="totsuka") {
        r.add("東海道線",0xff9a32);
        r.add("湘南新宿ライン",0xff7857);
        r.add("ブルーライン",0x5dc0ff);
    } else if (call=="higashi_totsuka") {
        r.add("湘南新宿ライン",0xff7857);
    } else if (call=="hodogaya") {
        r.add("湘南新宿ライン",0xff7857);
    } else if (call=="yokohama") {
        r.add("東海道線",0xff9a32);
        r.add("京浜東北・根岸線",0x46c9ff);
        r.add("湘南新宿ライン",0xff7857);
        r.add("京急本線",0xf3536a);
        r.add("東急東横線",0xff5270);
        r.add("みなとみらい線",0x63b9ff);
        r.add("相鉄線",0x6cb4ff);
        r.add("ブルーライン",0x5dc0ff);
    } else if (call=="shin_kawasaki") {
        r.add("湘南新宿ライン",0xff7857);
    } else if (call=="musashi_kosugi") {
        r.add("湘南新宿ライン",0xff7857);
        r.add("南武線",0xffcd4d);
        r.add("相鉄線直通",0x6cb4ff);
        r.add("東急東横線",0xff5270);
        r.add("東急目黒線",0x59c6ff);
    } else if (call=="nishi_oi") {
        r.add("湘南新宿ライン",0xff7857);
        r.add("相鉄線直通",0x6cb4ff);
    } else if (call=="shinagawa") {
        r.add("東海道線",0xff9a32);
        r.add("山手線",0x97d64d);
        r.add("京浜東北線",0x46c9ff);
        r.add("京急本線",0xf3536a);
        r.add("東海道新幹線",0x6bc3ff);
    } else if (call=="shimbashi") {
        r.add("東海道線",0xff9a32);
        r.add("山手線",0x97d64d);
        r.add("京浜東北線",0x46c9ff);
        r.add("銀座線",0xffb732);
        r.add("都営浅草線",0xfa6b89);
        r.add("ゆりかもめ",0x57ceff);
    } else if (call=="tokyo") {
        r.add("山手線",0x97d64d);
        r.add("京浜東北線",0x46c9ff);
        r.add("中央線快速",0xff7645);
        r.add("京葉線",0xff5388);
        r.add("東海道線",0xff9a32);
        r.add("上野東京ライン",0xff9a32);
        r.add("丸ノ内線",0xff5365);
        r.add("東海道新幹線",0x6bc3ff);
        r.add("東北・山形・秋田新幹線",0x73d8ab);
        r.add("上越・北陸新幹線",0x73d8ab);
    } else if (call=="chiba") {
        r.add("中央・総武線各駅停車",0xffcb32);
        if (end=="narita_airport" || end=="kashima_jingu") {
            r.add("内房線",0x59bfff);
            r.add("外房線",0xff686a);
        } else {
            r.add("総武本線・成田線",0x6aaaff);
            if (uchiboBound(end))r.add("外房線",0xff686a);
            else r.add("内房線",0x59bfff);
        }
        r.add("京成千葉線",0x66b7ff);
        r.add("千葉都市モノレール",0x7ed7ff);
    } else if (call=="sakura") {
        r.add("総武本線  銚子方面",0xffcf4f);
    } else if (call=="narita") {
        r.add("成田線  我孫子方面",0x8bd660);
        if (end=="narita_airport")r.add("成田線  佐原方面",0x8bd660);
        else r.add("成田線  空港方面",0x8bd660);
        r.add("京成本線  京成成田",0x66b7ff);
    } else if (call=="narita_airport") {
        r.add("京成本線",0x66b7ff);
        r.add("成田スカイアクセス線",0xff9d49);
    } else if (call=="sawara") r.add("成田線  銚子方面",0x8bd660);
    else if (call=="kashima_jingu") r.add("鹿島臨海鉄道  大洗鹿島線",0xf65e66);
    else if (call=="soga") {
        r.add("京葉線",0xff5388);
        if (uchiboBound(end))r.add("外房線",0xff686a);
        else r.add("内房線",0x59bfff);
    } else if (call=="kisarazu") r.add("久留里線",0x83cf96);
    else if (call=="ohara") r.add("いすみ鉄道  いすみ線",0xffda55);
    // Branch/through trains use the same station-specific variants as the
    // announcement subsystem, avoiding the lines this train already serves.
    const bool toJR=service.find("_ek_")!=service.npos || service.find("_yk_")!=service.npos;
    const bool toTokyu=service.find("_eo_")!=service.npos || service.find("_yo_")!=service.npos;
    if(call=="sk_hazawa") {
        if(toJR)r.add("相鉄新横浜線",0x6cb4ff);
        if(toTokyu)r.add("JR線直通",0x6aaaff);
        if(r.count)return r;
    }
    if(call=="sk_musashikosugi" || (call=="musashi_kosugi" && (toJR || toTokyu || service.find("_fj_")!=service.npos))) {
        r={};
        r.add("南武線",0xffcd4d);
        r.add("横須賀線",0x6aaaff);
        r.add("湘南新宿ライン",0xff7857);
        if(!toJR)r.add("相鉄線直通",0x6cb4ff);
        if(!toTokyu)r.add("東急東横線",0xff5270);
        r.add("東急目黒線",0x59c6ff);
        return r;
    }
    if(call=="sk_nishioi" || call=="fj_nishioi") {
        r.add("横須賀線",0x6aaaff);
        r.add("湘南新宿ライン",0xff7857);
    }
    if(call=="bakurocho"){r.add("都営浅草線",0xfa6b89);r.add("都営新宿線",0x73bf75);}
    if(call=="shin_nihombashi")r.add("銀座線（三越前）",0xffb732),r.add("半蔵門線（三越前）",0xae87ed);
    if(call=="na_terminal2"){r.add("京成本線",0x66b7ff);r.add("成田スカイアクセス線",0xff9d49);}
    if(r.count)return r;
    r=regionalConnections(call);
    auto remove=[&](std::string_view name) constexpr {
        for(int i=0;i<r.count;++i)if(r.lines[i].name==name) {
            for(int j=i+1;j<r.count;++j)r.lines[j-1]=r.lines[j];
            r.lines[--r.count]={};--i;
        }
    };
    if(call=="so_yokohama") {
        remove("相鉄線");r.add("東海道線",0xff9a32);r.add("横須賀線",0x6aaaff);
        r.add("みなとみらい線",0x63b9ff);r.add("ブルーライン",0x5dc0ff);
    }
    if(call=="sk_akabane" && toJR) {
        remove("埼京線");r.add("高崎線",0xff9a32);r.add("宇都宮線",0xff9a32);
    }
    if(call=="un_okayama") {
        remove("瀬戸大橋線");r.add("山陽本線",0xff9a32);
    }
    if(call=="tm_shinagawa")r.add("横須賀線",0x6aaaff);
    if(call=="sk_shinyokohama")r.add("ブルーライン",0x5dc0ff);
    if(call=="sk_nishiya" && (toJR || toTokyu)) {
        remove("相鉄新横浜線");r.add("相鉄本線 横浜方面",0x6cb4ff);
    }
    return r;
}
} // namespace ot::game
