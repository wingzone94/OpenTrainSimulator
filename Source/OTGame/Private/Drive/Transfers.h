#pragma once
#include "StationNames.h"
#include <array>
#include <cstdint>

namespace ot::game {
// The current interchange network is an optional aid even for heritage stock.
// This is not a dated timetable or a promise of a timed connection.
struct Change {
    const char* name;
    uint32_t rgb;
};
struct Interchange {
    std::array<Change,16> lines{};
    int count=0;
    constexpr void add(const char* name,uint32_t rgb) {
        for(int i=0;i<count;++i)if(std::string_view(lines[i].name)==name)return;
        if(count<int(lines.size()))lines[count++]={name,rgb};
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
    const int total=count<=4?1:count<=10?2:(count+4)/5;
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
struct TransferRecord {const char* station;const char* name;uint32_t rgb;};
#include "TransferTable.inl"
inline constexpr TransferRecord pilotTransfers[]={
#include "PilotTransfers.inl"
#include "KeiyoMusashinoTransfers.inl"
};
inline constexpr Interchange connections(std::string_view call,std::string_view end,std::string_view service={}) {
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
    if(call=="sk_hazawa") {
        if(service.find("_ek_")!=std::string_view::npos || service.find("_yk_")!=std::string_view::npos)
            r.add("相鉄新横浜線",0x6cb4ff);
        else if(service.find("_eo_")!=std::string_view::npos || service.find("_yo_")!=std::string_view::npos)
            r.add("JR線直通",0x41bf8d);
    }
    if(call.substr(0,4)=="rc4_")for(const auto& item:pilotTransfers)if(call==item.station){
        if(service.substr(0,8)=="svc_b3_z" && service.size()>=10 && service[9]=='_'){
            const char k=service[8];
            // At shared stops show the other service. The Dream switches
            // direction relative to the JM pair, not its passenger identity.
            if(k>='0' && k<='5' && std::string_view(item.name)=="京葉線")continue;
            if(((k>='6' && k<='9') || k=='c' || k=='d') && std::string_view(item.name)=="武蔵野線")continue;
            // At the two traction breaks omit the section already served.
            if(call=="rc4_ze_908"){
                if((k=='e' || k=='f' || k=='k' || k=='l') && std::string_view(item.name)=="関西本線・名古屋方面")continue;
                if((k=='g' || k=='h') && std::string_view(item.name)=="関西本線・加茂方面")continue;
            }
            if(call=="rc4_zg_1285"){
                if((k=='g' || k=='h') && std::string_view(item.name)=="関西本線・亀山方面")continue;
                if((k=='i' || k=='j' || (k>='o' && k<='r')) && std::string_view(item.name)=="大和路線（関西本線）")continue;
            }
        }
        if(call=="rc4_q6_915" && service.substr(0,8)=="svc_b3_q"){
            // Minami-Otari is the change of traction. Show only the
            // connecting service, not the line already being ridden.
            const bool west=service.substr(7,2)=="q8" || service.substr(7,2)=="q9";
            if(std::string_view(item.name)!=(west?"大糸線・松本方面":"大糸線・糸魚川方面"))continue;
        }
        r.add(item.name,item.rgb);
    }
    if(!r.count)for(const auto& item:regionalTransfers)if(call==item.station)r.add(item.name,item.rgb);
    if((call=="musashi_kosugi" || call=="sk_musashikosugi") && (service.find("_ek_")!=std::string_view::npos || service.find("_yk_")!=std::string_view::npos)) {
        r={};
        r.add("横須賀線",0x6aaaff);r.add("南武線",0xffcd4d);r.add("湘南新宿ライン",0xff7857);
        r.add("東急東横線",0xff5270);r.add("東急目黒線",0x59c6ff);
    }
    if(call=="sk_musashikosugi" && (service.find("_eo_")!=std::string_view::npos || service.find("_yo_")!=std::string_view::npos)) {
        r={};r.add("南武線",0xffcd4d);r.add("横須賀線",0x6aaaff);r.add("湘南新宿ライン",0xff7857);
        r.add("東急目黒線",0x59c6ff);r.add("相鉄線直通（JR方面）",0x6cb4ff);
    }
    if(call=="sk_nishioi" && (service.find("_ek_")!=std::string_view::npos || service.find("_yk_")!=std::string_view::npos)) {
        r={};r.add("横須賀線",0x6aaaff);r.add("湘南新宿ライン",0xff7857);
    }
    return r;
}
} // namespace ot::game
