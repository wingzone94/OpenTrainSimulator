#pragma once
#include "JobanLocal.h"
#include "AreaNetwork.h"
#include "BranchLines.h"
#include "Hapi.h"
#include <algorithm>
#include <initializer_list>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace ot::game::area {
// Each corridor is a single sheet. Calling points are read directly from
// the running service. A transfer label cannot authorize travel.
struct Region {
    enum Kind {East, Sagami, Fukui, Gotemba, Negishi, Uno, Shinetsu, Sotokyu, Trunk};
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
                case expansion::Route::Uno:case expansion::Route::UnoUp:
                    kind=Uno;corridor=expansion::get(expansion::Route::Uno);break;
                case expansion::Route::Takasaki:case expansion::Route::Usui:case expansion::Route::Shinano:
                case expansion::Route::Myoko:case expansion::Route::Shinetsu:case expansion::Route::AsamaUp:
                    kind=Shinetsu;corridor=expansion::get(expansion::Route::Shinetsu);
                    title="信越本線　上野から直江津";break;
                case expansion::Route::EbinaOgawa:case expansion::Route::ShonanOgawa:
                case expansion::Route::EbinaKawagoe:case expansion::Route::ShonanKawagoe:kind=Sotokyu;break;
                default:
                    if(expansion::tokaido(corridor->route) || expansion::local(corridor->route) ||
                       expansion::city(corridor->route) || expansion::pilot(corridor->route) ||
                       expansion::shonanTrialRoute(corridor->route)){kind=Trunk;break;}
                    return; // Both Narita services use the eastern sheet.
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
    void draw(const Projection<Calls>& network,Line line,Label label,Caption text)const {
        if(count<2)return;
        // Every line on a sheet must join the running line. Lines that merely
        // share a region are left out, tests/Routes/test_area.cpp follows them.
        const float drop=kind==Fukui?72.f:kind==Sagami?44.f:0.f;
        auto track=[&](float a,float b,float c,float d,bool active,float width){line(a,b+drop,c,d+drop,active,width);};
        auto point=[&](Point p,float a,float b,float z,bool below){label(p,a,b+drop,z,below);};
        auto caption=[&](const char* name,float a,float b){text(name,a,b+drop);};
        if(corridor && (corridor->route==expansion::Route::JobanDown || corridor->route==expansion::Route::JobanUp)){
            const bool up=corridor->route==expansion::Route::JobanUp;
            int ordinal=0;
            const auto drawOne=[&](Point p){
                const float x=54.f+ordinal*64.f;
                if(ordinal++)track(x-64.f,146,x,146,true,7.f);
                point(p,x,146,1.14f,true);
            };
            for(int i=0;i<count;++i){
                drawOne(stop(i));
                for(int n=0;n<9;++n){
                    const auto& station=joban::stations[up?8-n:n];
                    if(i==(up?count-2-station.after:station.after))drawOne({station.name});
                }
            }
            const float ayaseX=54.f+64.f*(up?13:5);
            track(ayaseX,146,ayaseX+32,118,false,4.f);
            point({"北綾瀬"},ayaseX+32,118,1.05f,false);
            caption("常磐線各駅停車",up?366:704,76);
            return;
        }
        if(kind==Shinetsu || kind==Sotokyu || kind==Trunk){
            // Balance the trunk rows (up to 82 stations). Fold at alternating
            // ends so a return line never cuts across a row of interchange dots.
            const bool fold=kind==Trunk;
            const int rows=std::min(3,(count+27)/28);
            const int Row=fold?(count+rows-1)/rows:24;
            const float pitch=fold?std::min(90.f,1110.f/(Row-1)):1214.4f/Row;
            const float left=fold?640.f-.5f*pitch*(Row-1):50.f;
            const auto reverseRow=[&](int i){return fold && (i/Row)%2!=0;};
            auto px=[&](int i){return left+pitch*(reverseRow(i)?Row-1-i%Row:i%Row);};
            auto py=[&](int i){
                if(!fold)return 140.f+122.f*(i/Row);
                return rows==1?278.f:rows==2?208.f+196.f*(i/Row):202.f+130.f*(i/Row);
            };
            int from=count,to=-1;
            for(int i=0;i<count;++i)if(network.call(stop(i))>=0){from=std::min(from,i);to=i;}
            for(int i=1;i<count;++i){
                const bool on=from<i && i<=to;
                if(i%Row){track(px(i-1),py(i-1),px(i),py(i),on,7.f);continue;}
                if(fold){
                    const float turn=px(i)+(reverseRow(i)?32.f:-32.f);
                    track(px(i-1),py(i-1),turn,py(i-1),on,7.f);
                    track(turn,py(i-1),turn,py(i),on,7.f);
                    track(turn,py(i),px(i),py(i),on,7.f);
                    continue;
                }
                const float edge=px(i-1)+27.f,side=px(i)-27.f,mid=py(i)-16.f;
                track(px(i-1),py(i-1),edge,py(i-1),on,7.f);track(edge,py(i-1),edge,mid,on,7.f);
                track(edge,mid,side,mid,on,7.f);track(side,mid,side,py(i),on,7.f);track(side,py(i),px(i),py(i),on,7.f);
            }
            if(kind==Trunk){
                // Main railways that leave on the way, one far station each.
                struct Exit{const char* at;const char* name;};
                const Exit exits[]={
                    {"大船","久里浜"},{"新宿","池袋"},{"大崎","大井町"},{"武蔵小杉",corridor->route==expansion::Route::FreightFujisawa?"羽沢横浜国大":"川崎"},{"藤沢",corridor->route==expansion::Route::FreightFujisawa?"小田原":nullptr},{"茅ケ崎",corridor->route==expansion::Route::SagamiLine?"小田原":"橋本"},{"国府津","御殿場"},{"小田原","箱根湯本"},{"熱海","伊東"},
                    {"富士","甲府"},{"金谷","千頭"},{"豊橋","飯田"},{"岡崎","新豊田"},{"名古屋","中津川"},{"岐阜","高山"},{"大垣","樽見"},
                    {"米原","敦賀"},{"草津","柘植"},{"山科",corridor->route==expansion::Route::KoseiLine?"草津":"近江今津"},{"京都","奈良"},{"大阪","京橋"},{"姫路","新見"},{"岡山","宇野"},{"倉敷","総社"},
                    {"福山","府中"},{"三原","忠海"},{"広島","呉"},{"岩国","錦町"},{"新山口","津和野"},{"下関","門司"},{"海老名","湘南台"},
                    {"橋本","八王子"},{"鶴見","横浜"},{"浜川崎","尻手"},
                    {"近江塩津","敦賀"},{"奈良","加茂"},{"王寺","高田"},{"久宝寺","放出"},{"天王寺","和歌山"},{"勝川","多治見"},{"枇杷島",corridor->route==expansion::Route::JohokuLine?"名古屋":"勝川"},
                    {"青梅","奥多摩"},{"青梅","立川"},{"大宮","高崎"},{"赤羽","池袋"},{"田端","駒込"},{"秋葉原","千葉"},{"東京","千葉"},{"品川","新横浜"},{"横浜","大船"},
                    {"東神奈川","横浜"},{"菊名","渋谷"},{"新横浜","名古屋"},{"町田","小田原"},{"立川","川崎"},{"国分寺","東村山"},{"拝島","高麗川"},{"八王子","高麗川"},
                    {"大月","河口湖"},{"甲府","富士"},{"小淵沢","小諸"},{"岡谷","辰野"},{"塩尻",corridor->route==expansion::Route::ChuoKiso?"松本":"木曽福島"},{"松本","信濃大町"},{"篠ノ井","軽井沢"},{"長野","飯山"},
                    {"金山","豊橋"},{"多治見","美濃太田"},{"恵那","明智"},{"三鷹","高尾"},{"中野","新宿"},{"西船橋","府中本町"},{"千葉","蘇我"},{"尻手","川崎"},
                    {"代々木上原","明治神宮前＜原宿＞"},{"代々木上原","下北沢"},{"下北沢","吉祥寺"},{"登戸","立川"},{"新百合ヶ丘","唐木田"},{"新百合ヶ丘","町田"},{"相模大野","藤沢"},{"相模大野","小田原"},{"新松田","御殿場"},{"小田原","箱根湯本"},
                    {"中央林間","渋谷"},{"大和","横浜"},{"湘南台","二俣川"},{"藤沢","鎌倉"},{"小田急多摩センター","橋本"},
                    {"北千住","草加"},{"綾瀬","北綾瀬"},{"金町","京成高砂"},{"松戸","京成津田沼"},{"新松戸","南浦和"},{"柏","大宮"},{"我孫子","成田"},{"取手","土浦"},{"日暮里","池袋"},{"茅ケ崎","橋本"},{"国府津","御殿場"}};
                // Reference destinations only. Use connecting stations on
                // the pilot corridors even when the destination is unplayable.
                static constexpr Exit pilotExits[]={
                    {"市川塩浜","西船橋"},{"蘇我","木更津"},{"大網","成東"},{"大網","勝浦"},
                    {"府中本町","立川"},{"西国分寺","新宿"},{"南浦和","大宮"},{"西船橋","千葉"},
                    {"国立","新宿"},{"西浦和","武蔵浦和"},{"亀山","津"},{"柘植","草津"},{"木津","京都"},
                    {"岐阜","名古屋"},{"美濃太田","多治見"},{"富山","金沢"},{"富山","高山"},
                    {"敦賀","小浜"},{"福井","九頭竜湖"},{"糸魚川","南小谷"},{"直江津","長野"},
                    {"六日町","越後湯沢"},{"十日町","飯山"},{"犀潟","直江津"},{"南小谷","糸魚川"},
                    {"南小谷","松本"},{"松本","塩尻"}
                };
                // Reserve each destination once across all rows, including
                // names that are already on the main line, in either direction.
                std::set<std::string_view> shown;
                for(int i=0;i<count;++i)shown.insert(stop(i).name);
                struct Spur{int index;const char* name;};
                std::vector<Spur> spurs;
                for(int first=0;first<count;first+=Row){
                    spurs.clear();
                    for(int i=first;i<std::min(first+Row,count);++i){
                        const std::string_view at=stop(i).name;
                        const auto add=[&](const Exit& e){
                            if(e.name && at==e.at && shown.insert(e.name).second)spurs.push_back({i,e.name});
                        };
                        for(const auto& e:exits)add(e);
                        if(expansion::pilot(corridor->route))for(const auto& e:pilotExits)add(e);
                    }
                    // A gap midway between columns leaves space for the
                    // vertical labels of the row above. Allocate monotonically
                    // so two branches off one station fan out without crossing.
                    const int n=int(spurs.size());
                    const float dir=reverseRow(first)?-1.f:1.f;
                    int next=1;
                    for(int j=0;j<n;++j){
                        const int i=spurs[j].index;
                        const int preferred=i-first+(j+1<n && spurs[j+1].index==i?0:1);
                        // A short future route might have more exits than
                        // gaps. Spread those across the row without dropping any.
                        float column;
                        if(n<Row){
                            const int gap=std::clamp(preferred,next,Row-n+j);
                            next=gap+1;
                            column=gap-.5f;
                        }else column=(Row-1)*(j+.5f)/n;
                        const float a=px(i),b=py(i);
                        const float endX=px(first)+dir*pitch*column;
                        track(a,b,endX,b-24.f,false,3.5f);
                        track(endX,b-24.f,endX,b-36.f,false,3.5f);
                        point(Point{spurs[j].name},endX,b-36.f,.96f,false);
                    }
                }
                for(int i=0;i<count;++i)point(stop(i),px(i),py(i),1.1f,true);
                // The line title is already printed in the fixed header.
                return;
            }
            if(kind==Sotokyu){
                // Lines that leave on the way, one stop each and joined here.
                const struct{const char* at;const char* name;} exits[]={{"西谷","横浜"},{"日吉","目黒"},{"和光市","新木場"},{"赤羽","上野"},{"大宮","高崎"}};
                for(const auto& e:exits)for(int i=0;i<count;++i)if(std::string(corridor->stops[i].name)==e.at){
                    const float a=px(i),b=py(i);
                    track(a,b,a,b-14.f,false,3.5f);track(a,b-14.f,a+12.f,b-27.f,false,3.5f);
                    point(Point{e.name},a+12.f,b-27.f,1.f,false);
                }
                for(int i=0;i<count;++i)point(stop(i),px(i),py(i),1.1f,true);
                caption(title,640.f,112.f);
                return;
            }
            // Connecting railways, one stop each, always joined to this line.
            const struct{int at;const char* name;} links[]={{5,"川越"},{15,"秩父"},{23,"水上"},{41,"別所温泉"},{69,"糸魚川"}};
            for(const auto& l:links){
                const float a=px(l.at),b=py(l.at);
                track(a,b,a,b-14.f,false,3.5f);track(a,b-14.f,a+12.f,b-27.f,false,3.5f);
                point(Point{l.name},a+12.f,b-27.f,1.f,false);
            }
            for(int i=0;i<count;++i)point(stop(i),px(i),py(i),1.1f,true);
            caption("高崎線　上野から高崎",560.f,112.f);caption("信越本線　高崎から（しなの鉄道線）",560.f,238.f);caption("信越本線（しなの鉄道線・えちごトキめき鉄道線）",640.f,360.f);
            return;
        }
        const float baseline=kind==Uno?347.f:kind==Fukui?224.f:kind==Sagami?337.f:kind==Gotemba?214.f:301.f;
        auto x=[&](int i){return kind==Fukui?45.f+34.f*i:63.f+1152.f*i/(count-1);};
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
            if(std::abs(first-bend)>corner)track(bend+direction*corner,level,first,level,false,3.5f);
            if(std::abs(last-bend)>corner)track(bend+direction*corner,level,last,level,false,3.5f);
            const float delta=stops.size()>1?(last-first)/(stops.size()-1):0.f;
            int i=0;
            for(const char* s:stops){
                point(Point{s},first+delta*i,level,1.09f,!above);
                ++i;
            }
            caption(name,(first+last)*.5f,level-sign*23.f);
        };
        switch(kind){
        case Sagami:{
            // Schematic continuations are not additional driving services.
            // West of Yokohama the two trunk routes split at Ofuna.
            auto bar=[&](float a,float b,float y,const char* title,std::initializer_list<const char*> values){
                track(a,y,b,y,false,3.4f);
                int i=0;for(auto v:values)point(Point{v},a+(b-a)*i++/(values.size()-1),y,1.01f,true);
                caption(title,(a+b)*.5f,y-20);
            };
            auto join=[&](float a,float b,float c,float d){track(a,b,c,d,false,3.1f);};
            // Two arms meet at Hazawa, continue to Hiyoshi or Osaki.
            const float split=x(7)+23;
            join(x(7),baseline,split,baseline-11);join(split,baseline-11,split,213);join(split,213,split-20,191);
            point(Point{"羽沢横浜国大"},split-20,191,.976f,true);
            join(split,191,594,191);
            bar(594,705,191,"新横浜線",{"新横浜","新綱島","日吉"});
            join(705,191,768,191);
            bar(768,1212,191,"東横線・副都心線・東上線",{"自由が丘","中目黒","渋谷","新宿三丁目","池袋","小竹向原","和光市","志木","川越市","森林公園","小川町"});
            join(705,191,723,170);join(723,170,723,92);join(723,92,758,92);
            bar(758,1058,92,"目黒線・南北線・埼玉スタジアム線",{"田園調布","大岡山","目黒","白金高輪","溜池山王","飯田橋","王子","赤羽岩淵","浦和美園"});
            join(480,191,split-20,191);join(split-20,191,split,191);
            bar(70,480,191,"相鉄・JR直通線・埼京線・川越線",{"川越","南古谷","大宮","武蔵浦和","赤羽","板橋","新宿","大崎","西大井","武蔵小杉"});
            join(63,baseline,35,baseline+30);join(35,baseline+30,35,392);
            join(35,392,62,392);
            bar(62,550,392,"横須賀線　横浜から",{"保土ケ谷","東戸塚","戸塚","大船","北鎌倉","鎌倉","逗子","東逗子","田浦","横須賀","衣笠","久里浜"});
            transfer(9,621,911,382,"相鉄いずみ野線",{"南万騎が原","緑園都市","弥生台","いずみ野","いずみ中央","ゆめが丘","湘南台"});
            break;
        }
        case Fukui:{
            // Tsuruga to Naoetsu, with one marker/name per interchange.
            // Only the twenty timetable markers at the end have a stop id.
            auto grey=[&](float a,float b,float c,float d){track(a,b,c,d,false,3.5f);};
            auto stopAt=[&](const char* s,float a,float b,bool below=true){point(Point{s},a,b,1.f,below);};
            auto row=[&](float a,float b,float y,std::initializer_list<const char*> list){
                grey(a,y,b,y);
                int i=0;
                for(auto s:list)stopAt(s,a+(b-a)*i++/(list.size()-1),y);
            };
            auto junction=[&](float a,float b,float c){
                if(a>700.f){grey(a,b,a,191);grey(a,213,a,c);}else grey(a,b,a,c);
                track(a-3,b,a+3,b,false,7.f);
            };
            // Stations shared with the conventional railway are connected
            // vertically. The two Takefu stations have different locations.
            grey(x(0),99,1230,99);
            for(float a:{x(0),x(12),x(16),724.f,751.f,805.f,979.f,1160.f})junction(a,99,baseline);
            stopAt("越前たけふ",300,99);stopAt("新高岡",926,99);
            stopAt("黒部宇奈月温泉",1085,99);
            stopAt("上越妙高",1200,99);stopAt("長野",1230,99);
            caption("北陸新幹線",214,77);
            caption("旧北陸本線　敦賀から直江津までの主な駅",665,77);
            grey(x(19),baseline,1230,baseline);
            row(724,859,baseline,{"加賀温泉","小松","松任","金沢","津幡","倶利伽羅"});
            row(883,979,baseline,{"石動","高岡","小杉","呉羽","富山"});
            stopAt("滑川",1003,baseline);stopAt("魚津",1027,baseline);
            stopAt("入善",1051,baseline);stopAt("泊",1075,baseline);
            stopAt("市振",1110,baseline);stopAt("糸魚川",1160,baseline);stopAt("直江津",1230,baseline);
            caption("ハピラインふくい線",207,202);caption("IRいしかわ鉄道線",770,202);
            caption("あいの風とやま鉄道線",963,202);caption("日本海ひすいライン",1163,202);
            // A short connector between rows separates the southern routes.
            grey(x(0),baseline,22,233);grey(22,233,22,330);grey(22,330,48,330);
            row(48,288,330,{"新疋田","近江塩津","余呉","木ノ本","高月","長浜","米原"});
            caption("北陸本線　米原まで",183,311);
            grey(979,baseline,967,231);grey(967,231,967,325);grey(967,325,950,330);
            row(854,950,330,{"猪谷","越中八尾","速星","西富山"});
            caption("高山本線",901,311);
            grey(979,baseline,992,231);grey(992,231,992,330);
            row(992,1117,330,{"電鉄富山","寺田","上市","新黒部","宇奈月温泉"});
            caption("富山地方鉄道本線",1057,311);
            grey(1160,baseline,1144,231);grey(1144,231,1144,330);
            row(1144,1234,330,{"姫川","根知","平岩","南小谷"});
            caption("大糸線",1194,311);
            break;
        }
        case Gotemba:{
            // The Tokaido line meets this one at both ends. Only the main
            // line has ids.
            auto grey=[&](float a,float b,float c,float d){track(a,b,c,d,false,3.3f);};
            auto row=[&](float a,float b,float y,float z,std::initializer_list<const char*> list){
                grey(a,y,b,y);
                int i=0;
                for(const char* name:list){
                    const float pos=a+(b-a)*i++/(list.size()-1);
                    if(*name)point(Point{name},pos,y,z,true);
                }
            };
            // The two unlabelled junctions lead to the stop markers above.
            constexpr float left=34.f,right=1246.f,step=(right-left)/37.f;
            for(int i:{0,18}){
                const float node=left+(i?23:13)*step;
                grey(x(i),baseline,x(i),366);
                grey(x(i),366,node,366);
                grey(node,366,node,396);
            }
            caption("東海道線　東京から静岡",624,366);
            row(left,right,396,1.08f,{"東京","新橋","品川","川崎","横浜","戸塚","大船","藤沢","辻堂","茅ケ崎","平塚","大磯","二宮","",
                "鴨宮","小田原","早川","根府川","真鶴","湯河原","熱海","函南","三島","","片浜","原","東田子の浦","吉原",
                "富士","富士川","新蒲原","蒲原","由比","興津","清水","草薙","東静岡","静岡"});
            break;
        }
        case Negishi:
            transfer(0,149,509,161,"横須賀線",{"北鎌倉","鎌倉","逗子","東逗子","田浦","横須賀","衣笠","久里浜"});
            transfer(11,1129,609,161,"京浜東北線　大宮方面",{"東神奈川","新子安","鶴見","川崎","蒲田","大森","大井町","品川","東京","上野","赤羽","南浦和","大宮"});
            transfer(0,135,372,439,"東海道線",{"藤沢","辻堂","茅ケ崎","平塚","小田原"});
            transfer(11,1121,493,439,"横浜線　東神奈川から",{"大口","菊名","新横浜","小机","鴨居","中山","十日市場","長津田","成瀬","町田","古淵","淵野辺","矢部","相模原","橋本","八王子"});
            break;
        case Uno:{
            // Major stations in western Japan. Only stop(i) below has an
            // address in the active service. Transfer points are labels.
            auto context=[&](float a,float b,float y,std::initializer_list<const char*> list){
                track(a,y,b,y,false,3.5f);
                int i=0;
                for(const char* name:list)
                    point(Point{name},a+(b-a)*i++/(list.size()-1),y,1.065f,true);
            };
            // Sanyo line towards Himeji, joined at Okayama.
            track(x(0),baseline,94,339,false,3.5f);
            track(94,339,94,171,false,3.5f);
            track(94,171,115,150,false,3.5f);
            track(115,150,145,150,false,3.5f);
            context(145,640,150,{"東岡山","瀬戸","和気","上郡","相生","姫路"});
            caption("山陽本線　姫路方面",392,128);
            transfer(0,110,600,420,"山陽本線　広島方面",{"倉敷","新倉敷","笠岡","福山","尾道","三原","西条","海田市","広島"});
            transfer(7,704,894,420,"瀬戸大橋線",{"植松","木見","上の町","児島"});
            break;
        }
        default:break;
        }
        for(int i=0;i<count;++i)point(stop(i),x(i),baseline,kind==Fukui?1.26f:1.48f,kind==Fukui);
    }
};
} // namespace ot::game::area
