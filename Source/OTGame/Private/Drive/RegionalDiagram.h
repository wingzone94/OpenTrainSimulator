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
        const float baseline=kind==Uno?347.f:kind==Fukui?224.f:kind==Sagami?337.f:kind==Gotemba?173.f:301.f;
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
            bar(768,1212,191,"東横線   /   副都心線   /   東上線",{"自由が丘","中目黒","渋谷","新宿三丁目","池袋","小竹向原","和光市","志木","川越市","森林公園","小川町"});
            join(705,191,723,170);join(723,170,723,92);join(723,92,758,92);
            bar(758,1058,92,"目黒線   /   南北線   /   埼玉スタジアム線",{"田園調布","大岡山","目黒","白金高輪","溜池山王","飯田橋","王子","赤羽岩淵","浦和美園"});
            bar(1112,1224,92,"三田線　白金高輪から",{"三田","大手町","巣鴨","西高島平"});
            join(480,191,split-20,191);join(split-20,191,split,191);
            bar(70,480,191,"相鉄・JR直通線   /   埼京線   /   川越線",{"川越","南古谷","大宮","武蔵浦和","赤羽","板橋","新宿","大崎","西大井","武蔵小杉"});
            join(70,191,45,165);join(45,165,45,92);join(45,92,76,92);
            bar(76,314,92,"川越線   /   八高線",{"西川越","的場","笠幡","高麗川","東飯能","箱根ケ崎","拝島","八王子"});
            bar(380,653,92,"秩父鉄道線",{"羽生","行田市","熊谷","ふかや花園","寄居","長瀞","皆野","秩父","御花畑","三峰口"});
            join(63,baseline,35,baseline+30);join(35,baseline+30,35,392);
            join(35,392,62,392);
            bar(62,550,392,"横須賀線　横浜から",{"保土ケ谷","東戸塚","戸塚","大船","北鎌倉","鎌倉","逗子","東逗子","田浦","横須賀","衣笠","久里浜"});
            transfer(9,621,911,382,"相鉄いずみ野線",{"南万騎が原","緑園都市","弥生台","いずみ野","いずみ中央","ゆめが丘","湘南台"});
            bar(978,1234,392,"八高線　高麗川から寄居経由",{"毛呂","越生","明覚","竹沢","折原","児玉","群馬藤岡","倉賀野","高崎"});
            bar(49,216,499,"東海道線　横浜まで",{"東京","新橋","品川","川崎"});
            bar(269,889,499,"東海道線　横浜・戸塚・大船から",{"藤沢","平塚","小田原","熱海","三島","沼津","静岡","浜松","豊橋","名古屋","岐阜","大垣"});
            caption("横須賀線　品川から横浜まで",1089,479);
            join(1013,499,1200,499);track(1010,499,1016,499,false,7.f);track(1099,499,1105,499,false,7.f);
            point(Point{"新川崎"},1200,499,1.01f,true);
            caption("西大井",1013,525);caption("武蔵小杉",1102,525);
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
            row(325,523,330,{"彦根","近江八幡","野洲","草津","大津","山科"});
            grey(288,330,325,330);grey(523,330,554,330);
            row(554,714,330,{"京都","高槻","新大阪","大阪","尼崎","三ノ宮","神戸"});
            grey(714,330,735,330);row(735,833,330,{"姫路","岡山","広島","新山口","下関"});
            caption("北陸本線",183,311);caption("東海道本線",454,311);caption("山陽本線",781,311);


            row(273,498,431,{"近江今津","近江舞子","堅田","大津京"});
            grey(498,431,540,431);grey(540,431,540,347);grey(540,347,523,330);
            caption("湖西線　近江塩津から",371,412);
            // Separate, named continuations at the real interchange avoid
            // drawing a spurious junction across the southern main line.
            row(585,821,431,{"西敦賀","美浜","三方","小浜","東舞鶴"});
            caption("小浜線　敦賀から",703,412);
            row(890,1204,431,{"六条","一乗谷","美山","越前大野","九頭竜湖"});
            caption("越美北線　越前花堂から",1047,414);
            grey(979,baseline,967,231);grey(967,231,967,325);grey(967,325,950,330);
            row(854,950,330,{"猪谷","越中八尾","速星","西富山"});
            caption("高山本線",901,311);
            grey(979,baseline,992,231);grey(992,231,992,330);
            row(992,1117,330,{"電鉄富山","寺田","上市","新黒部","宇奈月温泉"});
            caption("富山地方鉄道本線",1057,311);
            grey(1160,baseline,1144,231);grey(1144,231,1144,330);
            row(1144,1234,330,{"姫川","根知","平岩","南小谷"});
            caption("大糸線",1194,311);
            row(52,216,431,{"近江長岡","関ケ原","大垣"});
            caption("東海道本線　米原から",134,412);
            break;
        }
        case Gotemba:{
            // Independent rows keep the entire eastern timetable and its
            // named connections on one sheet. Only the main line has ids.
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
                grey(x(i),baseline,x(i),194);
                grey(x(i),194,node,194);
                grey(node,194,node,212);
            }
            caption("東海道線　東京から静岡",624,194);
            row(left,right,212,1.03f,{"東京","新橋","品川","川崎","横浜","戸塚","大船","藤沢","辻堂","茅ケ崎","平塚","大磯","二宮","",
                "鴨宮","小田原","早川","根府川","真鶴","湯河原","熱海","函南","三島","","片浜","原","東田子の浦","吉原",
                "富士","富士川","新蒲原","蒲原","由比","興津","清水","草薙","東静岡","静岡"});
            caption("小田急小田原線　松田と新松田は徒歩連絡",640,282);
            row(34,1246,300,.93f,{"新宿","南新宿","参宮橋","代々木八幡","代々木上原","東北沢","下北沢","世田谷代田",
                "梅ヶ丘","豪徳寺","経堂","千歳船橋","祖師ヶ谷大蔵","成城学園前","喜多見","狛江","和泉多摩川","登戸","向ヶ丘遊園",
                "生田","読売ランド前","百合ヶ丘","新百合ヶ丘","柿生","鶴川","玉川学園前","町田","相模大野","小田急相模原",
                "相武台前","座間","海老名","厚木","本厚木","愛甲石田","伊勢原","鶴巻温泉","東海大学前","秦野","渋沢",
                "新松田","開成","栢山","富水","螢田","足柄","小田原"});
            caption("小田急江ノ島線　相模大野から",217,393);
            row(34,433,409,.92f,{"東林間","中央林間","南林間","鶴間","大和","桜ヶ丘","高座渋谷","長後","湘南台","六会日大前",
                "善行","藤沢本町","藤沢","本鵠沼","鵠沼海岸","片瀬江ノ島"});
            caption("小田急多摩線　新百合ヶ丘から",573,393);
            row(478,671,409,.92f,{"五月台","栗平","黒川","はるひ野","小田急永山","多摩センター","唐木田"});
            caption("東京メトロ千代田線　代々木上原から",1000,393);
            row(722,1246,409,.92f,{"代々木公園","明治神宮前","表参道","乃木坂","赤坂","国会議事堂前","霞ケ関","日比谷",
                "二重橋前","大手町","新御茶ノ水","湯島","根津","千駄木","西日暮里","町屋","北千住","綾瀬","北綾瀬"});
            caption("伊東線　熱海から",81,491);
            row(27,119,507,.88f,{"来宮","伊豆多賀","網代","宇佐美","伊東"});
            caption("伊豆箱根鉄道駿豆線　三島から",258,491);
            row(147,379,507,.88f,{"三島広小路","三島田町","三島二日町","大場","伊豆仁田","原木","韮山","伊豆長岡","田京","大仁","牧之郷","修善寺"});
            caption("身延線　富士から",1113,491);
            row(410,1246,507,.88f,{"柚木","竪堀","入山瀬","富士根","源道寺","富士宮","西富士宮","沼久保","芝川","稲子","十島","井出",
                "寄畑","内船","甲斐大島","身延","塩之沢","波高島","下部温泉","甲斐常葉","市ノ瀬","久那土","甲斐岩間","落居",
                "鰍沢口","市川大門","市川本町","芦川","甲斐上野","東花輪","小井川","常永","国母","甲斐住吉","南甲府","善光寺","金手","甲府"});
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
            // Keep the two branches of Kyoto and Yamashina distinct.
            track(x(0),baseline,94,339,false,3.5f);
            track(94,339,94,230,false,3.5f);
            track(94,230,115,209,false,3.5f);
            track(115,209,145,209,false,3.5f);
            context(145,535,209,{"東岡山","瀬戸","和気","上郡","相生","姫路","加古川","明石","神戸"});
            track(535,209,584,209,false,3.5f);
            context(584,927,209,{"三ノ宮","芦屋","尼崎","大阪","新大阪","高槻","長岡京","京都"});
            track(927,209,984,209,false,3.5f);
            context(984,1225,209,{"山科","大津","草津","野洲","近江八幡","彦根","米原","関ケ原","大垣"});
            caption("山陽本線",331,187);caption("東海道本線",739,187);
            track(927,209,927,119,false,3.5f);track(927,119,904,96,false,3.5f);
            track(904,96,868,96,false,3.5f);
            context(68,868,96,{"幡生","長門市","益田","浜田","出雲市","松江","米子","倉吉","鳥取","城崎温泉","豊岡","福知山","綾部","園部","亀岡","嵯峨嵐山"});
            caption("山陰本線",458,74);
            track(984,209,984,119,false,3.5f);track(984,119,1007,96,false,3.5f);
            track(1007,96,1022,96,false,3.5f);
            context(1022,1218,96,{"大津京","堅田","近江舞子","近江今津","近江塩津"});
            caption("湖西線",1119,74);
            transfer(0,110,600,420,"山陽本線　広島方面",{"倉敷","新倉敷","笠岡","福山","尾道","三原","西条","海田市","広島","岩国","徳山","新山口","下関"});
            transfer(7,704,894,420,"瀬戸大橋線",{"植松","木見","上の町","児島"});
            break;
        }
        default:break;
        }
        if(kind==Uno || kind==Fukui){
            // Line extents, not a claim of a through run. The southern inset
            // is independent of the service markers in the main diagram.
            auto strip=[&](float a,float b,const char* title,std::initializer_list<const char*> list){
                constexpr float y=505.f;
                track(a,y,b,y,false,3.5f);
                int i=0;
                for(auto station:list)point(Point{station},a+(b-a)*i++/(list.size()-1),y,.885f,true);
                caption(title,a>950?1010.f:(a+b)*.5f,490);
            };
            strip(32,915,"関西本線　名古屋からJR難波まで",{
                "名古屋","八田","春田","蟹江","永和","弥富","長島","桑名","朝日","富田","富田浜","四日市","南四日市","河原田",
                "河曲","加佐登","井田川","亀山","関","加太","柘植","新堂","佐那具","伊賀上野","島ケ原","月ケ瀬口","大河原","笠置",
                "加茂","木津","平城山","奈良","郡山","大和小泉","法隆寺","王寺","三郷","河内堅上","高井田","柏原","志紀","八尾",
                "久宝寺","加美","平野","東部市場前","天王寺","新今宮","今宮","JR難波"});
            strip(957,1231,"紀勢本線　西日本区間",{"新宮","紀伊勝浦","串本","周参見","白浜","紀伊田辺","御坊","湯浅","海南","和歌山","和歌山市"});
        }
        for(int i=0;i<count;++i)point(stop(i),x(i),baseline,kind==Fukui?1.26f:1.48f,kind==Fukui);
    }
};
} // namespace ot::game::area
