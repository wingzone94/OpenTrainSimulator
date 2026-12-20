#pragma once
#include "AreaNetwork.h"
#include "BranchLines.h"
#include "Hapi.h"
#include <algorithm>
#include <initializer_list>
#include <string>

namespace ot::game::area {
// Each corridor is a single sheet. Calling points are read directly from
// the running service. A transfer label cannot authorize travel.
struct Region {
    enum Kind {East, Sagami, Fukui, Gotemba, Negishi, Uno};
    Kind kind=East;
    const char* title="横須賀線・総武快速線";
    const expansion::Corridor* corridor=nullptr;
    int count=0;
    explicit Region(const std::string& service) {
        if(sotetsu::active(service)){
            kind=Sagami;title="相鉄本線";count=sizeOf(sotetsu::Stops);
        }else if(hapi::active(service)){
            kind=Fukui;title="ハピラインふくい";count=sizeOf(hapi::Stops);
        }else if((corridor=expansion::serviceInfo(service))) {
            title=corridor->name;
            switch(corridor->route){
                case expansion::Route::Gotemba:kind=Gotemba;break;
                case expansion::Route::Negishi:kind=Negishi;break;
                case expansion::Route::Uno:kind=Uno;break;
                default:return; // Both Narita services use the eastern sheet.
            }
            count=corridor->count;
        }
    }
    Point stop(int i)const {
        if(i<0 || i>=count)return {""};
        if(corridor)return {corridor->stops[i].name,corridor->stops[i].id};
        const auto& s=kind==Fukui?hapi::Stops[i]:sotetsu::Stops[i];
        return {s.name,s.id};
    }
    template<class Calls> bool covers(const Calls& calls)const{
        if(!count || calls.empty())return false;
        for(const auto& entry:calls){
            int i=0;
            for(;i<count;++i)if(entry.nodeId==stop(i).id)break;
            if(i==count)return false;
        }
        return true;
    }
    // The main horizontal line is in geographical order. For the reversed
    // service only the call number changes; the map itself never flips.
    template<class Calls,class Line,class Label,class Caption>
    void draw(const Projection<Calls>& network,Line track,Label point,Caption caption)const {
        if(count<2)return;
        constexpr float baseline=301.f;
        auto x=[&](int i){return 63.f+1152.f*i/(count-1);};
        int lo=count,hi=-1;
        for(int i=0;i<count;++i)if(network.call(stop(i))>=0){lo=std::min(lo,i);hi=i;}
        for(int i=1;i<count;++i)track(x(i-1),baseline,x(i),baseline,lo<i && i<=hi,7.f);
        // Coordinates are relative to the 1280x720 design viewport. Draw an
        // elbow beside the vertical station label when the branch goes north.
        auto transfer=[&](int join,float first,float last,float level,const char* name,
                          std::initializer_list<const char*> stops) {
            const bool above=level<baseline;
            const float sign=above?-1.f:1.f;
            const float offset=join==count-1?-24.f:24.f;
            const float a=x(join),bend=a+(above?offset:0.f);
            const float start=above?baseline-23.f:baseline;
            if(above)track(a,baseline,bend,start,false,3.5f);
            const float direction=first>bend?1.f:-1.f;
            const float corner=std::min(14.f,std::abs(first-bend));
            track(bend,start,bend,level-corner*sign,false,3.5f);
            track(bend,level-corner*sign,bend+direction*corner,level,false,3.5f);
            if(std::abs(last-bend)>corner)track(bend+direction*corner,level,last,level,false,3.5f);
            const float delta=stops.size()>1?(last-first)/(stops.size()-1):0.f;
            int i=0;
            for(const char* s:stops){
                point(Point{s},first+delta*i,level,1.09f,!above);
                ++i;
            }
            caption(name,(first+last)*.5f,level-sign*23.f);
        };
        auto branch=[&](float start,float first,float last,float level,const char* label,
                        std::initializer_list<const char*> names){
            track(start,level,first,level,false,3.5f);
            track(first,level,last,level,false,3.5f);
            int i=0;
            for(const char* s:names)point(Point{s},first+(last-first)*i++/std::max(1,int(names.size())-1),level,1.04f,level>baseline);
            caption(label,(first+last)*.5f,level+(level<baseline?22.f:-22.f));
        };
        switch(kind){
        case Sagami:
            transfer(0,115,335,157,"東海道線",{"川崎","品川","新橋","東京"});
            transfer(7,626,816,157,"相鉄・東急新横浜線",{"羽沢横浜国大","新横浜","新綱島","日吉"});
            transfer(13,1020,1210,157,"小田急江ノ島線",{"鶴間","南林間","中央林間","相模大野"});
            transfer(9,564,93,431,"相鉄いずみ野線",{"南万騎が原","緑園都市","弥生台","いずみ野","いずみ中央","ゆめが丘","湘南台"});
            transfer(17,1128,781,431,"小田急小田原線",{"厚木","本厚木","愛甲石田","伊勢原","鶴巻温泉","東海大学前","秦野"});
            break;
        case Fukui:
            transfer(0,120,466,163,"北陸本線・琵琶湖線",{"新疋田","近江塩津","余呉","木ノ本","高月","長浜","米原"});
            transfer(11,834,1213,163,"越美北線",{"六条","足羽","越前東郷","一乗谷","美山","越前大野","九頭竜湖"});
            transfer(0,132,588,433,"小浜線",{"西敦賀","粟野","東美浜","美浜","気山","三方","上中","小浜","東舞鶴"});
            transfer(19,1140,765,433,"IRいしかわ鉄道線",{"加賀温泉","動橋","粟津","小松","能美根上","美川","松任","金沢"});
            break;
        case Gotemba:
            transfer(0,146,596,158,"東海道線",{"二宮","大磯","平塚","茅ケ崎","辻堂","藤沢","大船","戸塚","横浜"});
            transfer(18,1125,752,158,"東海道本線",{"片浜","原","東田子の浦","吉原","富士","富士川","清水","静岡"});
            transfer(4,399,887,357,"小田急小田原線　新松田で乗換",{"新松田","渋沢","秦野","東海大学前","鶴巻温泉","伊勢原","本厚木","海老名","相模大野","新宿"});
            // Both ends of the line connect to the Tokaido corridor.
            track(x(0),baseline,x(0),491,false,3.5f);
            track(x(18),baseline,x(18),491,false,3.5f);
            branch(x(0),149,1124,491,"東海道線・東海道本線",{"鴨宮","小田原","早川","根府川","真鶴","湯河原","熱海","函南","三島"});
            track(1124,491,x(18),491,false,3.5f);
            break;
        case Negishi:
            transfer(0,149,509,161,"横須賀線",{"北鎌倉","鎌倉","逗子","東逗子","田浦","横須賀","衣笠","久里浜"});
            transfer(11,1129,609,161,"京浜東北線　大宮方面",{"東神奈川","新子安","鶴見","川崎","蒲田","大森","大井町","品川","東京","上野","赤羽","南浦和","大宮"});
            transfer(0,135,372,439,"東海道線",{"藤沢","辻堂","茅ケ崎","平塚","小田原"});
            transfer(11,1121,493,439,"横浜線　東神奈川から",{"大口","菊名","新横浜","小机","鴨居","中山","十日市場","長津田","成瀬","町田","古淵","淵野辺","矢部","相模原","橋本","八王子"});
            break;
        case Uno:
            transfer(0,133,586,161,"山陽本線",{"北長瀬","庭瀬","中庄","倉敷","西阿知","新倉敷","金光","鴨方","笠岡","福山"});
            transfer(7,732,1210,161,"瀬戸大橋線",{"植松","木見","上の町","児島","坂出","鴨川","国分","端岡","鬼無","高松"});
            transfer(0,150,680,430,"山陽本線・赤穂線",{"西川原","高島","東岡山","大多羅","西大寺","邑久","長船","伊部","備前片上","日生","播州赤穂"});
            caption("宇野港　直島方面の船に接続",1061.f,378.f);
            break;
        default:break;
        }
        for(int i=0;i<count;++i)point(stop(i),x(i),baseline,1.48f,false);
    }
};
} // namespace ot::game::area
