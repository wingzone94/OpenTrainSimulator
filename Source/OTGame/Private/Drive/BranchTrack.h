#pragma once
#include "JobanLocal.h"
#include "ChuoTokyo.h"
#include "KeiyoLevel.h"
#include "MusashinoSites.h"
#include "HokuhokuLoops.h"
#include "RegionalBoardNames.h"
#include "ChuoLocalSites.h"
#include "Industrial.h"
#include "BranchLines.h"
#include "ShonanScene.h"
#include "StationNames.h"
#include "SotetsuSites.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace ot::rail {
using BranchRoute=game::expansion::Route;
#include "BranchBoardSlots.inl"
struct BranchTrack{
    const game::expansion::Corridor* info=nullptr;
    int inherited=0;
    void reset(const data::ResolvedPath& p){
        info=game::expansion::pathInfo(p.id);
        inherited=info && info->offset()?int(p.totalLengthM)-info->length():0;
    }
    bool active()const{return info!=nullptr;}
    bool at(double m)const{return info && (!inherited || m>=inherited-500.);}
    BranchRoute kind()const{return info?info->route:BranchRoute::None;}
    ChuoTokyo chuoTokyo()const{return ChuoTokyo(kind(),info?info->length():0.);}
    double local(double m)const{return m-inherited;}
    double mark(int i)const{return inherited+info->stops[i].m;}
    static constexpr int NoStationPanel=-10000;
    int board(int i)const {
        if(game::expansion::pilot(kind()) || game::expansion::shonanTrialRoute(kind())){
            // Only borrow name panels for a matching station. Unavailable
            // names use the runtime text signs rather than another stop.
            const auto name=std::string_view(info->stops[i].name);
            if(name=="三郷")return NoStationPanel; // Misato and Sango share the same kanji
            const int primary=game::platformSlot(game::stationIndex(name));
            if(primary>=0)return -1-primary;
            for(const auto& c:game::expansion::Corridors){
                if(game::expansion::shonanTrialRoute(c.route))continue;
                for(int n=0;n<c.count;++n)if(name==c.stops[n].name){
                    BranchTrack source;source.info=&c;
                    return source.board(n);
                }
            }
            return NoStationPanel;
        }
        switch(kind()){
            case BranchRoute::Gotemba:return Board_gt[i];
            case BranchRoute::Negishi:return Board_ng[i];
            case BranchRoute::Uno:return Board_un[i];
            case BranchRoute::UnoUp:return Board_un[info->count-1-i];
            case BranchRoute::Abiko:return Board_ab[i];
            case BranchRoute::Airport:return Board_na[i];
            case BranchRoute::EbinaOgawa:return game::expansion::Board_eo[i];
            case BranchRoute::ShonanOgawa:return game::expansion::Board_yo[i];
            case BranchRoute::EbinaKawagoe:return game::expansion::Board_ek[i];
            case BranchRoute::ShonanKawagoe:return game::expansion::Board_yk[i];
            // Sheet after the Tokaido and San'yo boards.
            case BranchRoute::SagamiLine:return 544+i;
            case BranchRoute::TsurumiMain:return 562+i;
            case BranchRoute::TsurumiSea:return i<5?562+i:572+i-5;
            case BranchRoute::KoseiLine:return 576+i;
            case BranchRoute::YamatojiLine:return 598+i;
            case BranchRoute::JohokuLine:return 617+i;
            case BranchRoute::FreightFujisawa:return game::expansion::Board_fj[i];
            default:if(info && game::expansion::city(kind())){
                    if(game::expansion::through(kind()))return game::expansion::ThroughBoards[game::expansion::cityIndex(kind())-game::expansion::cityIndex(BranchRoute::TokyoOtsuki)][i];
                    const auto& part=game::expansion::cityPart(kind());
                    const int station=part.turned?info->count-1-i:i;
                    if(std::string_view(part.chain)=="kt" && station>=game::expansion::LateStation)
                        return game::expansion::LateBoard+station-game::expansion::LateStation;
                    return part.board+station;
                }
                if(info && game::expansion::tokaido(kind()))return 256+game::expansion::chain(kind()).station+i;
                return info && game::expansion::shinetsuLine(kind())?64+game::expansion::uenoStation(kind(),i):-1;
        }
    }
    int cars()const{
        if(game::expansion::pilot(kind()))return 10;
        switch(kind()){
            case BranchRoute::Gotemba:return 8;
            case BranchRoute::Negishi:case BranchRoute::Abiko:return 10;
            case BranchRoute::Uno:case BranchRoute::UnoUp:return 6;
            case BranchRoute::Usui:case BranchRoute::Shinetsu:case BranchRoute::AsamaUp:return 10;
            case BranchRoute::SagamiLine:return 4;
            case BranchRoute::TsurumiMain:case BranchRoute::TsurumiSea:return 3;
            case BranchRoute::KoseiLine:return 12;
            case BranchRoute::YamatojiLine:return 8;
            case BranchRoute::JohokuLine:return 4;
            case BranchRoute::FreightFujisawa:return 10;
            case BranchRoute::Shinano:return 8;
            case BranchRoute::KeihinTohoku:case BranchRoute::KeihinRefresh:case BranchRoute::KeihinNorth:case BranchRoute::ChuoLocal:
            case BranchRoute::TozaiThrough:case BranchRoute::ToyoThrough:case BranchRoute::OmeLine:
            case BranchRoute::ChuoEast:case BranchRoute::ChuoKofu:case BranchRoute::ShinonoiLine:case BranchRoute::ChuoWest:return 10;
            case BranchRoute::YamanoteOuter:case BranchRoute::YamanoteInner:case BranchRoute::YamanoteRefresh:return 11;
            case BranchRoute::MeguroDown:case BranchRoute::MeguroUp:
            case BranchRoute::YokohamaLine:case BranchRoute::ChuoKiso:return 8;
            case BranchRoute::TokyoOtsuki:case BranchRoute::OtsukiTokyo:case BranchRoute::ChuoRapid:case BranchRoute::ChuoExpress:case BranchRoute::OgakiUp:return 12;
            case BranchRoute::OkutamaLine:case BranchRoute::SagamiHachioji:return 4;
            case BranchRoute::NambuBranch:return 3;
            case BranchRoute::Myoko:return 6;
            case BranchRoute::TorideOdawara:case BranchRoute::OdawaraToride:case BranchRoute::TorideTama:case BranchRoute::TamaToride:
            case BranchRoute::ShinjukuFujisawa:case BranchRoute::FujisawaShinjuku:
            case BranchRoute::ShinjukuSea:case BranchRoute::SeaShinjuku:case BranchRoute::ShinjukuTama:case BranchRoute::TamaShinjuku:
            case BranchRoute::OdakyuDown:case BranchRoute::OdakyuUp:case BranchRoute::EnoshimaDown:case BranchRoute::EnoshimaUp:
            case BranchRoute::EnoshimaSea:case BranchRoute::EnoshimaBack:case BranchRoute::TamaDown:case BranchRoute::TamaUp:
            case BranchRoute::ChiyodaJoban:case BranchRoute::JobanChiyoda:case BranchRoute::ToyokoDown:case BranchRoute::ToyokoUp:
            case BranchRoute::ToyokoOldDown:case BranchRoute::ToyokoOldUp:
            case BranchRoute::EbinaOgawa:case BranchRoute::ShonanOgawa:
            case BranchRoute::EbinaKawagoe:case BranchRoute::ShonanKawagoe:return 10;
            case BranchRoute::TokaidoShizuoka:return 12;
            case BranchRoute::TokaidoNagoya:case BranchRoute::TokaidoKansai:return 12;
            case BranchRoute::SanyoHimeji:case BranchRoute::SanyoOkayama:case BranchRoute::SanyoHiroshima:return 10;
            default:return 15;
        }
    }
    int nearest(double m)const{
        if(!info)return -1;
        const double here=local(m)+10.*cars();
        int i=0;
        while(i+1<info->count && here>.5*(info->stops[i].m+info->stops[i+1].m))++i;
        return i;
    }
    // Driver's right is positive. IslandSide has two roads around the near
    // platform, then a third next to an outside platform. A fenced twin has
    // staggered single faces, never an opening on both sides of track 2.
    enum Shape{SingleLeft,SingleRight,Island,Opposed,TwoIslands,SideIsland,
               IslandSide,FencedTwin,FourRoads,ThreeIslands,
               // Yokokawa and Karuizawa until 1997: island, a middle road, side platform.
               IslandLoopSide,SideLoopIsland,
               // One island on the four-track line: the other pair runs past it.
               QuadIsland,
               // The same fenced twin seen from the down line, Musashi-Kosugi.
               FencedTwinDown,SeparatedDecks,
               PilotSideTwoIslands,PilotTwoIslandsSide,PilotSideIslandSide,OpposedWithBypass,BarePair,HondaUp,HondaDown,KasaiFast,KasaiLocal,SogaThrough,SogaTurn,
               InnerPair,InnerToOuter,OuterToInner,TurnFromSecond,KunitachiUp,
               YonoNorth,YonoSouth,ShintoshinNorth,ShintoshinSouth,HachiojiReturn,
               KamoArrival,KamoDeparture};
    bool keiyoTokyo()const{
        return (kind()>=BranchRoute::PilotZ0 && kind()<=BranchRoute::PilotZ5) ||
            kind()==BranchRoute::PilotZ8 || kind()==BranchRoute::PilotZ9;
    }
    bool keiyoInbound()const{return keiyoTokyo() && (int(kind())-int(BranchRoute::PilotZ0))%2!=0;}
    double keiyoBuffer()const{return keiyoInbound()?info->length()+15.:-215.;}
    bool chuoAdjacent(int i)const{
        return info && i>=0 && i<info->count && game::chuo::localOnly(info->stops[i].id) &&
            (kind()==BranchRoute::ChuoExpress || info->stops[i].arrive<0);
    }
    Shape pattern(int i)const{
        if(chuoAdjacent(i))return BarePair;
        if(jrKosugi(i))return jrKosugiDown()?FencedTwinDown:FencedTwin;
        // Yutenji gained a shared centre bypass in 2017. Leave the
        // historical Sakuragicho alignment (qs_yutenji) at two tracks.
        if(yutenji(i))return OpposedWithBypass;
        if(game::expansion::pilot(kind())){
            const auto name=std::string_view(info->stops[i].name);
            // generate.py emits each corridor followed by its reverse.
            // A junction's platforms belong to the site, not the outgoing leg.
            const bool back=(int(kind())-int(BranchRoute::PilotZ0))%2!=0;
            if(kind()<=BranchRoute::PilotZD){
                // The two inner roads are the mains at Shin-Urayasu. The
                // local from Soga uses the outer loop (736Y reference).
                if(name=="新浦安"){
                    if(kind()==BranchRoute::PilotZ4)return InnerToOuter;
                    if(kind()==BranchRoute::PilotZ5)return OuterToInner;
                    return InnerPair;
                }
                if(name=="海浜幕張"){
                    if(kind()==BranchRoute::PilotZC)return InnerToOuter;
                    if(kind()==BranchRoute::PilotZD)return TurnFromSecond;
                }
                if(name=="東京" || name=="南船橋" || name=="海浜幕張" || name=="西船橋")return FourRoads;
                if(name=="八丁堀" || name=="越中島" || name=="潮見" || name=="新木場" ||
                   name=="舞浜" || name=="二俣新町")return Island;
                if(name=="葛西臨海公園")return info->stops[i].arrive<0?KasaiFast:KasaiLocal;
                if(name=="新習志野")return PilotSideIslandSide;
                if(name=="千葉みなと")return back?SideIsland:IslandSide;
                if(name=="蘇我")return kind()<=BranchRoute::PilotZ3?SogaThrough:SogaTurn;
                if(name=="誉田")return back?HondaUp:HondaDown;
                if(name=="上総一ノ宮" || name=="大原" || name=="勝浦")
                    return back?IslandSide:SideIsland;
                if(name=="浪花")return Island;
                if(name=="北府中" || name=="北朝霞" || name=="東川口" || name=="船橋法典" || name=="日野")return Island;
                if(name=="西国分寺" || name=="新秋津" || name=="東浦和" || name=="南流山" || name=="市川大野")
                    return OpposedWithBypass;
                // The Dream has the opposite ordering to the standalone JM routes.
                if(name=="吉川美南")return musashino::inbound(kind())?IslandSide:SideIsland;
                if(name=="西浦和")return info->stops[i].arrive<0?KasaiFast:KasaiLocal;
                if(name=="府中本町")return KasaiLocal; // JM passenger island and two freight roads
                if(name=="国立")return back?SideIsland:KunitachiUp;
                if(name=="立川")return FourRoads; // Chuo 3-6 only
                if(name=="豊田")return back?InnerToOuter:OuterToInner;
                if(name=="八王子")return back?HachiojiReturn:SogaTurn;
                if(name=="与野")return back?YonoSouth:YonoNorth;
                if(name=="さいたま新都心")return back?ShintoshinSouth:ShintoshinNorth;
                if(name=="大宮")return back?IslandSide:SideIsland; // selected faces of 3 and 11
            }
            if(kind()>=BranchRoute::PilotZE && kind()<=BranchRoute::PilotZR){
                // Every station on the mountain section has a crossing
                // loop. Do not infer a single platform from the open line.
                if(name=="関" || name=="加太" || name=="佐那具" || name=="島ヶ原" ||
                   name=="月ヶ瀬口" || name=="大河原")return Opposed;
                if(name=="新堂" || name=="笠置" || name=="長島")return Island;
                if(name=="柘植" || name=="伊賀上野" || name=="八田" || name=="弥富" ||
                   name=="柏原")return back?IslandSide:SideIsland;
                if(name=="加佐登")return back?SideIsland:IslandSide;
                if(name=="蟹江")return OpposedWithBypass;
                if(name=="木津")return InnerPair;
                if(name=="奈良")return back?PilotTwoIslandsSide:PilotSideTwoIslands;
                if(name=="王寺")return back?PilotSideTwoIslands:PilotTwoIslandsSide;
                if(name=="久宝寺" || name=="新今宮" || name=="JR難波")return FourRoads;
                if(name=="加茂"){
                    if(kind()==BranchRoute::PilotZG)return KamoArrival;
                    if(kind()==BranchRoute::PilotZH)return KamoDeparture;
                    return TwoIslands;
                }
                if(name!="亀山" && name!="名古屋")return Opposed;
            }
            const bool coast=game::expansion::coastRoute(kind());
            const bool joined=kind()==BranchRoute::PilotQ4 || kind()==BranchRoute::PilotQ5;
            if(coast || joined){
                // The former Hakutaka comes into Naoetsu from the east.
                // Project the through roads, excluding cut-in terminating
                // bays (e.g. Etsumi-Hoku at Fukui and Nanao at Kanazawa).
                const bool west=joined?!back:back;
                if(name=="米原" || name=="敦賀" || name=="金沢" || name=="高岡" || name=="直江津")return ThreeIslands;
                if(name=="近江塩津" || name=="福井" || name=="加賀温泉" || name=="富山")return FourRoads;
                if(name=="武生" || name=="鯖江" || name=="小松" || name=="糸魚川" || name=="長浜")
                    return west?IslandSide:SideIsland;
                if(name=="泊" || name=="魚津" || name=="大聖寺" || name=="芦原温泉")
                    return west?SideIsland:IslandSide;
                if(name=="しきぶ")return Opposed;
            }
            if(game::expansion::hokuhoku(kind())){
                if(name=="くびき")return Opposed;
                if(name=="直江津")return ThreeIslands;
                if(name=="越後湯沢")return back?PilotSideTwoIslands:PilotTwoIslandsSide;
            }
            if(game::expansion::oito(kind())){
                if(name=="北松本" || name=="島内" || name=="一日市場" || name=="豊科" ||
                   name=="穂高" || name=="有明" || name=="安曇追分" || name=="信濃松川")return Island;
                if(name=="信濃常盤" || name=="簗場")return Opposed;
                if(name=="信濃大町" || name=="白馬")return back?IslandSide:SideIsland;
            }
            if(name=="東所沢")return FourRoads;
            if(name=="新小平" || name=="まつだい" || name=="虫川大杉" ||
               name=="根知" || name=="東金")return Opposed;
            if(name=="西浦和" || name=="十日町" || name=="求名")return Island;
            if(name=="加茂")return TwoIslands;
            if(name=="犀潟" || name=="高山" || name=="南小谷")return back?IslandSide:SideIsland;
            if(name=="亀山" || name=="六日町")return back?PilotTwoIslandsSide:PilotSideTwoIslands;
            if(name=="岐阜")return ThreeIslands;
            if(name=="大網")return PilotSideIslandSide;
            const double m=info->stops[i].m;
            const bool single=info->single(m);
            if(i>0 && i+1<info->count && single!=info->single(m-1.))return Opposed;
            // A single, unpaired slab stays on the same physical side on
            // the return run. Its absolute side still needs a site survey.
            if(single)return back?SingleRight:SingleLeft;
            return i==0 || i==info->count-1?Island:Opposed;
        }
        if(game::expansion::shonanTrialRoute(kind())){
            const auto name=std::string_view(info->stops[i].name);
            if(i==0 || i+1==info->count || name=="大宮" || name=="新宿" || name=="横浜" || name=="大船")return TwoIslands;
            if(name=="恵比寿" || name=="渋谷" || name=="大崎")return Island;
            return shonan_scene::seed(name)%3?Island:Opposed;
        }
        static constexpr Shape gt[]={
            Island,Island,Opposed,SingleLeft,IslandSide,SingleLeft,Island,Opposed,Island,Island,
            SideIsland,SingleRight,Island,FencedTwin,Island,SingleRight,Island,SingleRight,Island};
        static constexpr Shape ng[]={
            Island,Island,Island,Island,Opposed,Island,Island,Opposed,Opposed,Opposed,TwoIslands,Island};
        static constexpr Shape un[]={
            Island,Opposed,Opposed,Opposed,SingleRight,Opposed,Opposed,TwoIslands,
            Opposed,Opposed,Opposed,SingleRight,Opposed,Opposed,Island};
        static constexpr Shape ab[]={
            Island,FencedTwin,Island,Island,Opposed,Opposed,Opposed,Opposed,Opposed,Island};
        static constexpr Shape na[]={
            FourRoads,Island,Island,SideIsland,Opposed,FourRoads,Opposed,FourRoads,SingleLeft,Island};
        // Ueno - Naoetsu. Layouts are simplified and partly inferred; long
        // yards beside the running lines are not platforms of this service.
        static constexpr Shape se[]={
            FourRoads,Island,FourRoads,FourRoads,Island,FourRoads,Island,Island,Opposed,SideIsland,
            SideIsland,SideIsland,Island,SideIsland,Opposed,FourRoads,FourRoads,SideIsland,SideIsland,SideIsland,
            SideIsland,SideIsland,Island,FourRoads,Opposed,SideIsland,SideIsland,SideIsland,Island,Opposed,
            IslandLoopSide,IslandLoopSide,Opposed,SideIsland,SideIsland,Opposed,SideIsland,Opposed,SideIsland,SideIsland,
            Opposed,SideIsland,SideIsland,Opposed,SideIsland,SideIsland,Opposed,SideIsland,Opposed,SideIsland,
            Island,SideIsland,Opposed,FourRoads,Island,Opposed,SideIsland,Opposed,Opposed,SideIsland,
            SideIsland,Island,Island,SideIsland,Island,Opposed,SingleRight,SideIsland,Island,FourRoads};
        static_assert(std::size(se)==std::size(game::expansion::ShinetsuStops),"Shin'etsu stop order changed");
        static_assert(std::size(gt)==std::size(game::expansion::GotembaStops) &&
                      std::size(ng)==std::size(game::expansion::NegishiStops) &&
                      std::size(un)==std::size(game::expansion::UnoStops) &&
                      std::size(ab)==std::size(game::expansion::AbikoStops) &&
                      std::size(na)==std::size(game::expansion::AirportStops),"Station stop order changed");
        namespace ex=game::expansion;
        static_assert(std::size(ex::Shape_eo)==std::size(ex::EbinaOgawaStops)+1 && std::size(ex::Shape_yo)==std::size(ex::ShonanOgawaStops)+1 &&
                      std::size(ex::Shape_ek)==std::size(ex::EbinaKawagoeStops)+1 && std::size(ex::Shape_yk)==std::size(ex::ShonanKawagoeStops)+1,"Through line stop order changed");
        if(info && ex::sotokyu(kind())){
            const char* row=kind()==BranchRoute::EbinaOgawa?ex::Shape_eo:kind()==BranchRoute::ShonanOgawa?ex::Shape_yo:
                            kind()==BranchRoute::EbinaKawagoe?ex::Shape_ek:ex::Shape_yk;
            return row[i]=='F'?FourRoads:row[i]=='O'?Opposed:row[i]=='T'?TwoIslands:Island;
        }
        if(info && ex::local(kind())){
            const char* row=kind()==BranchRoute::SagamiLine?ex::Shape_sm:kind()==BranchRoute::TsurumiMain?ex::Shape_tr:
                            kind()==BranchRoute::KoseiLine?ex::Shape_ks:kind()==BranchRoute::YamatojiLine?ex::Shape_ym:
                            kind()==BranchRoute::JohokuLine?ex::Shape_jh:kind()==BranchRoute::FreightFujisawa?ex::Shape_fj:ex::Shape_tu;
            return row[i]=='I'?Island:row[i]=='O'?Opposed:row[i]=='F'?FourRoads:row[i]=='R'?SingleRight:SingleLeft;
        }
        if(info && ex::city(kind())){
            const auto& part=ex::cityPart(kind());
            const std::string_view id=info->stops[i].id;
            if(id=="tq_shibuya" || id=="tq_nakameguro")return FourRoads;
            // Use the same active face as Alignment::rightAtStop at
            // Fujisawa. The terminal throat itself is drawn by BuildBranch.
            if(id=="oe_fujisawa" || id=="of_fujisawa"){
                if(kind()==BranchRoute::EnoshimaSea || kind()==BranchRoute::EnoshimaDown ||
                   kind()==BranchRoute::ShinjukuFujisawa)return IslandSide;
                if(kind()==BranchRoute::SeaShinjuku || kind()==BranchRoute::ShinjukuSea ||
                   kind()==BranchRoute::EnoshimaUp || kind()==BranchRoute::EnoshimaBack ||
                   kind()==BranchRoute::FujisawaShinjuku)return SideIsland;
            }
            const char form=part.shapes[i];
            // The table names shapes along the chain; a turned run sees them mirrored.
            const bool turned=part.turned;
            return form=='D'?SeparatedDecks:form=='Z'?IslandSide:form=='F'?FourRoads:form=='O' || form=='Q'?Opposed:form=='T'?TwoIslands:form=='S'?(turned?IslandSide:SideIsland):
                   form=='L'?(turned?SingleRight:SingleLeft):form=='R'?(turned?SingleLeft:SingleRight):Island;
        }
        if(info && ex::tokaido(kind())){
            const char form=ex::TokaidoShape[ex::chain(kind()).station+i];
            if(form=='I' && quad(mark(i))>0.)return QuadIsland;
            // Totsuka: islands outside our pair, shared with the Yokosuka Line.
            if(kind()==BranchRoute::TokaidoEast && std::string_view(info->stops[i].id)=="tm_totsuka")return Opposed;
            return form=='F'?FourRoads:form=='O'?Opposed:form=='T'?TwoIslands:form=='S'?SideIsland:Island;
        }
        switch(kind()){
            case BranchRoute::Gotemba:return gt[i];
            case BranchRoute::Negishi:return ng[i];
            case BranchRoute::Uno:return un[i];
            case BranchRoute::UnoUp:{
                // Left-hand running: islands and loops stay right of the driver.
                const Shape other=un[info->count-1-i];
                return other==SingleRight?SingleLeft:other==SingleLeft?SingleRight:other;
            }
            case BranchRoute::AsamaUp:{
                const Shape other=se[game::expansion::uenoStation(kind(),i)];
                return other==SingleRight?SingleLeft:other==SingleLeft?SingleRight:
                       other==SideIsland?IslandSide:other==IslandSide?SideIsland:
                       other==IslandLoopSide?SideLoopIsland:other;
            }
            case BranchRoute::Abiko:return ab[i];
            case BranchRoute::Airport:return na[i];
            default:return info && game::expansion::shinetsu(kind())?se[game::expansion::chain(kind()).station+i]:SingleLeft;
        }
    }
    // Another railway beside ours. Lanes count outwards from our own pair; the
    // places at a station leave room for the platforms of that railway.
    // Signed distance from the north end of the Negishi platform at Ofuna.
    bool negishiEnd()const{return kind()==BranchRoute::Negishi || game::expansion::keihin(kind());}
    bool toOfuna()const{return kind()==BranchRoute::KeihinTohoku || kind()==BranchRoute::KeihinRefresh;}
    double ofunaM(double m)const{return toOfuna()?81200.-local(m):local(m);}
    bool mmStation(int i)const{
        if(!info || i<0 || i>=info->count)return false;
        return (kind()==BranchRoute::ToyokoUp && mark(i)<=5000.) ||
               (kind()==BranchRoute::ToyokoDown && mark(i)>=23300.);
    }
    static constexpr int Lanes=8;
    struct Beside {double lane[2][Lanes]={},slab[2][4]={};int slabs[2]={};};
    Beside beside(int i,const sagami::Plan& own)const{
        Beside b;
        namespace ex=game::expansion;
        for(int s=0;s<2;++s){
            const double sign=s?1.:-1.;
            double track=0.,edge=-1e9;
            for(int r=0;r<own.roads;++r)track=r?std::max(track,sign*own.tracks[r]):sign*own.tracks[r];
            for(int h=0;h<own.platforms;++h)edge=std::max(edge,sign*own.slabs[h]);
            // No second set of platforms alongside an early all-stops run.
            const auto terminal=chuoTokyo();
            const bool tokyoLower=terminal.active && terminal.marker==mark(i) && bool(s)!=terminal.inbound;
            const char form=tokyoLower?'f':info && game::chuo::localOnly(info->stops[i].id) && !chuoAdjacent(i)?'.':
                info && ex::shonanTrialRoute(kind())?
                (lane(mark(i),s!=0,1)>.99?'i':'.'):info && ex::laned(kind())?ex::CityLaneStops[ex::laneIndex(kind())][s][i]:'.';
            const bool shut=edge>track; // our outer platform; its back serves the next track
            double at=shut?edge+4.84:track+4.;
            if(tokyoLower)at+=3.; // separate deck edges and catenary
            const auto put=[&](int k,double y){b.lane[s][k]=sign*y;};
            const auto deck=[&](double y){b.slab[s][b.slabs[s]++]=sign*y;};
            int k=0;
            if(negishiEnd() && ofunaM(mark(i))==0. && bool(s)==toOfuna()){
                for(int pair=0;pair<4;++pair){
                    put(k++,at);deck(at+4.84);put(k++,at+9.68);at+=13.68;
                }
                continue;
            }
            // On the inner pair, lane 0 is the far face of this same
            // island. Additional Ueno / Tokaido tracks begin beyond it.
            if((kind()==BranchRoute::KeihinRefresh || kind()==BranchRoute::YamanoteOuter ||
                kind()==BranchRoute::YamanoteInner) && ex::cityPart(kind()).shapes[i]=='Q'){
                put(k++,at);
                at+=4.;
            }
            if(form=='j'){
                // Nishi-Funabashi. JR 2 and 3 share the middle road.
                // Both rapid bypasses lie between JR local and Metro.
                put(0,at);put(1,at+4.);at+=8.;
                put(2,at);deck(at+4.84);put(3,at+9.68);
                deck(at+14.52);put(4,at+19.36);at+=23.36;k=5;
            }else if(form=='o'){
                // The back of the local platform must clear the rapid road.
                const double nearSlab=shut?edge+6.2:track+(chuoAdjacent(i)?8.84:4.84);
                deck(nearSlab);
                at=nearSlab+4.84;
                put(0,at);put(1,at+4.);deck(at+8.84);
                at+=13.68;k=2;
            }else for(int pair=0;pair<(form=='f'?2:form=='i'?1:0);++pair){
                put(k++,at);deck(at+4.84);put(k++,at+9.68);at+=13.68;
            }
            for(;k<Lanes;++k,at+=4.)put(k,at);
        }
        return b;
    }
    bool jobanRapid()const{return kind()==BranchRoute::JobanDown || kind()==BranchRoute::JobanUp;}
    double jobanM(double m)const{return kind()==BranchRoute::JobanUp?39600.-local(m):local(m);}
    // Centres on the rapid axis, approx. 100 m behind the 10-car down signal.
    // Ayase, Kameari, Kanamachi, Kita-Matsudo, Mabashi, Shin-Matsudo,
    // Kita-Kogane, Minami-Kashiwa and Kita-Kashiwa.

    double localSpread(double x)const{
        for(const auto& stationRef:game::joban::stations)if(std::abs(x-stationRef.centre)<330.)
            return ramp(330.-std::abs(x-stationRef.centre),205.);
        return 0.;
    }
    // How far a lane has parted from our own track, 0 none, 1 in place.
    double lane(double m,bool rightSide,int k)const{
        // Through charts clip lane ranges at the journey boundary. Tokyo's
        // Yamanote and Keihin-Tohoku roads continue past the Chuo buffers.
        const auto terminal=chuoTokyo();
        if(terminal.separate(m))return rightSide!=terminal.inbound && k<4?1.:0.;
        if(jobanRapid() && jobanM(m)>=7250. && jobanM(m)<7730.)return 0.;
        if(jobanRapid() && jobanM(m)>=7730. && jobanM(m)<8150.)
            return rightSide==(kind()==BranchRoute::JobanUp) && k<2?1.:0.;
        if(negishiEnd() && rightSide==toOfuna() && ofunaM(m)<700.)
            return ramp(700.-ofunaM(m),220.);
        // Parallel Yamanote pair, on the left going toward Shinjuku.
        // Keep this independent of the city table, whose indices belong to other paths.
        if(info && game::expansion::shonanTrialRoute(kind())){
            const bool north=shonan_scene::reverse(kind());
            if(k>=2 || rightSide==north)return 0.;
            const bool west=kind()==BranchRoute::ShonanTakasakiOdawara || kind()==BranchRoute::ShonanOdawaraTakasaki;
            const double x=(north?info->length()-local(m):local(m))-(west?74700.:82500.);
            return std::min(ramp(x-21600.,460.),ramp(37100.-x,460.));
        }
        if(!info || !game::expansion::laned(kind()))return 0.;
        const double x=local(m);
        double open=0.;
        for(const auto& l:game::expansion::CityLanes)
            if(l.part==game::expansion::laneIndex(kind()) && (l.side>0)==rightSide && k>=l.first && k<l.first+l.count)
                open=std::max(open,std::min(ramp(x-l.from,220.),ramp(l.to-x,220.)));
        return open;
    }
    double neighbour(double m,bool rightSide,int k)const{
        const double open=lane(m,rightSide,k);
        const double own=rightSide?opposite(m):0.;
        if(open<=0.)return own;
        if(jobanRapid() && jobanM(m)>=7250. && jobanM(m)<16500.){
            // The Chiyoda pair rises from its own portal. No turnout on the rapid tracks.
            const double x=jobanM(m);
            const double offset=5.5+10.*ramp(7900.-x,490.)+k*(4.+5.68*localSpread(x));
            return own+(rightSide?offset:-offset);
        }
        if(jobanRapid() && k==1 && jobanM(m)>18200. && localSpread(jobanM(m))>0.)
            return own+(rightSide?1.:-1.)*(8.+5.68*localSpread(jobanM(m)));
        const int i=nearest(m);
        const double f=negishiEnd() && ofunaM(mark(i))==0.?ramp(380.-ofunaM(m),250.):extension(m,i),common=rightSide?base(m)+4.+4.*k:-4.-4.*k;
        const double here=f>0.?beside(i,platform(pattern(i),i)).lane[rightSide?1:0][k]:common;
        const auto terminal=chuoTokyo();
        if(terminal.separate(m)){
            const double gap=4.*(1+k)+3.*terminal.fraction(m)+5.68*((k+1)/2)*f;
            return own+(rightSide?gap:-gap);
        }
        const double target=common+(here-common)*f;
        if(k>0 && open<1. && (game::expansion::keihin(kind()) || kind()==BranchRoute::YamanoteOuter ||
                             kind()==BranchRoute::YamanoteInner || kind()==BranchRoute::YamanoteRefresh)){
            // The Joban fan at Ueno and the ends of shared running at
            // Tamachi must not sweep through intact lanes towards the cab.
            const auto& part=game::expansion::cityPart(kind());
            const double along=part.turned?part.length-local(m):local(m);
            const double chainM=along+(game::expansion::keihin(kind())?0.:4600.);
            if(chainM>=24250. && chainM<=35720.){
                for(int inner=k-1;inner>=0;--inner)if(lane(m,rightSide,inner)>=1.){
                    const double anchor=neighbour(m,rightSide,inner);
                    return anchor+(target-anchor)*open;
                }
            }
        }
        return own+(target-own)*open;
    }
    // The Tokyu station has two shared islands between the outer
    // non-platform roads. The Sakuragicho-era station predates this layout.
    bool currentToyoko()const{
        return kind()==BranchRoute::ToyokoDown || kind()==BranchRoute::ToyokoUp ||
               kind()==BranchRoute::EbinaOgawa || kind()==BranchRoute::ShonanOgawa;
    }
    bool yutenji(int i)const{
        if(!currentToyoko() || i<0 || i>=info->count)return false;
        const std::string_view id=info->stops[i].id;
        return id=="tq_yutenji" || id=="sk_yutenji";
    }
    bool motosumiyoshi(int i)const{
        if((!currentToyoko() && !game::expansion::meguro(kind())) || i<0 || i>=info->count)return false;
        const std::string_view id=info->stops[i].id;
        return id=="tq_motosumiyoshi" || id=="sk_motosumiyoshi" || id=="mg_motosumiyoshi";
    }
    bool toyokoBypass(int i)const{
        return motosumiyoshi(i) && !game::expansion::meguro(kind()) && info->stops[i].arrive<0;
    }
    bool outsideLoops(int i)const{
        if(!info || i<0 || i>=info->count || (kind()!=BranchRoute::TozaiThrough && kind()!=BranchRoute::ToyoThrough))return false;
        const std::string_view id=info->stops[i].id;
        return id=="tz_kasai" || id=="ty_kasai" || id=="tz_barakinakayama" || id=="ty_barakinakayama";
    }
    sagami::Plan station(int i)const{
        auto p=platform(pattern(i),i);
        if(info && std::string_view(info->stops[i].id)=="rc4_z0_270"){
            // Inward-facing side platforms on different levels, both right-hand.
            p.right=true;p.platforms=2;p.roads=2;p.other=1;p.faces=p.ownFaces=2;
            p.tracks[1]=16.;p.slabs[0]=4.84;p.slabs[1]=16.-4.84;
            p.edges[0]=1.97;p.edges[1]=16.-1.97;
            return p;
        }
        if(motosumiyoshi(i)){
            // Slots 0..3 are the four through roads. Slots 4 and 5 split
            // from the Toyoko pair, never from the central Meguro pair.
            const bool meguro=game::expansion::meguro(kind());
            const bool fast=toyokoBypass(i);
            p.ownFaces=p.faces;
            if(meguro){
                // The neighbouring Toyoko roads are drawn by the usual
                // lane loop. Record their faces here exactly once.
                p.tracks[2]=-9.68;p.tracks[3]=13.68;
                p.edges[p.faces++]=p.tracks[2]+1.97;
                p.edges[p.faces++]=p.tracks[3]-1.97;
            }else if(fast){
                // The cab and opposing train are on the two outside roads.
                for(int j=1;j<=2;++j)p.tracks[j]+=4.;
                p.tracks[3]+=8.;
                for(int j=0;j<p.platforms;++j)p.slabs[j]+=4.;
                for(int j=0;j<p.faces;++j)p.edges[j]+=4.;
            }
            const double offset=fast?4.:-4.;
            p.tracks[4]=p.tracks[meguro?2:0]+offset;
            p.tracks[5]=p.tracks[3]-offset;
            p.roads=6;
            return p;
        }
        if(kind()==BranchRoute::NambuBranch && i==3){
            // The shared freight pair has a 4.32 m centre spacing.
            p.tracks[1]=industrial::returnRoad(mark(i));
            p.slabs[1]=p.tracks[1]+4.84;
            p.edges[1]=p.tracks[1]+1.97;
        }
        if(kind()==BranchRoute::NambuBranch && i==2){
            // Facing Hama-Kawasaki: north bypass, passenger platform 2,
            // freight up without a platform and the shared down platform 1.
            p.roads=4;p.platforms=2;p.other=1;p.faces=2;p.right=true;
            p.tracks[1]=industrial::freightDown(2000.);
            p.tracks[2]=industrial::freightUp(2000.);
            p.tracks[3]=industrial::bypass(2000.);
            p.slabs[0]=4.84;p.slabs[1]=p.tracks[1]+4.84;
            p.edges[0]=1.97;p.edges[1]=p.tracks[1]+1.97;
        }
        if(outsideLoops(i)){
            // Express trains use the central pair. Only local roads have a platform face.
            const bool fast=info->stops[i].arrive<0;
            p.roads=4;p.other=fast?1:3;
            p.tracks[1]=4.;p.tracks[2]=fast?-4.:8.;p.tracks[3]=fast?8.:12.;
            p.slabs[0]=fast?-8.84:-4.84;p.slabs[1]=fast?12.84:16.84;
            p.edges[0]=p.slabs[0]+2.87;p.edges[1]=p.slabs[1]-2.87;
        }
        p.ownFaces=p.faces;
        if(!info || (!game::expansion::laned(kind()) && !game::expansion::shonanTrialRoute(kind()) && !(negishiEnd() && ofunaM(mark(i))==0.)))return p;
        const auto b=beside(i,p);
        for(int s=0;s<2;++s){
            for(int k=0;k<Lanes;++k)if(lane(mark(i),s,k)>.99 && p.roads<int(std::size(p.tracks)))p.tracks[p.roads++]=b.lane[s][k];
            for(int h=0;h<b.slabs[s];++h){
                bool used=false; // a platform only where its tracks have arrived
                for(int r=0;r<p.roads;++r)used=used || std::abs(b.slab[s][h]-p.tracks[r])<4.841;
                if(used)p.slabs[p.platforms++]=b.slab[s][h];
            }
        }
        for(int a=0;a<p.platforms;++a)for(int r=0;r<p.roads;++r){
            const double delta=p.slabs[a]-p.tracks[r];
            const double y=p.tracks[r]+(delta>0?1.97:-1.97);
            bool known=false;
            for(int e=0;e<p.faces;++e)known=known || std::abs(p.edges[e]-y)<.01;
            if(std::abs(delta)<4.841 && !known && p.faces<int(std::size(p.edges)))p.edges[p.faces++]=y;
        }
        return p;
    }
    static sagami::Plan platform(Shape shape,int i){
        sagami::Plan p{};
        p.index=i;p.roads=2;p.platforms=1;p.other=1;
        switch(shape){
        case SingleRight:case SingleLeft:
            p.right=shape==SingleRight;p.other=0;p.roads=1;p.slabs[0]=p.right?4.84:-4.84;break;
        // Roads 0..other are bounded by the driving and opposing roads.
        // Append outside roads after those two, preserving their signed offsets.
        case HondaUp:case HondaDown:
            // Road 2 between the down main (island 1/2) and up main (side 3).
            p.roads=3;p.platforms=2;p.right=shape==HondaUp;
            p.tracks[1]=p.right?9.68:4.;p.tracks[2]=p.right?-4.:-9.68;
            p.slabs[0]=p.right?4.84:-4.84;p.slabs[1]=p.right?-8.84:8.84;break;
        case KasaiFast:
            p.tracks[1]=4.;p.tracks[2]=13.68;p.tracks[3]=17.68;
            p.roads=4;p.other=3;p.slabs[0]=8.84;break;
        case KasaiLocal:
            p.tracks[1]=9.68;p.tracks[2]=-4.;p.tracks[3]=13.68;
            p.roads=4;p.slabs[0]=4.84;p.right=true;break;
        case SogaThrough:
            // Outside Boso platforms 5/2 flank the terminating Keiyo pair.
            p.tracks[1]=4.;p.tracks[2]=13.68;p.tracks[3]=17.68;
            p.tracks[4]=-9.68;p.tracks[5]=27.36;
            p.roads=6;p.other=3;p.platforms=3;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;p.slabs[2]=22.52;break;
        case SogaTurn:
            p.tracks[1]=9.68;p.tracks[2]=-4.;p.tracks[3]=-13.68;
            p.tracks[4]=13.68;p.tracks[5]=23.36;
            p.roads=6;p.platforms=3;p.right=true;
            p.slabs[0]=4.84;p.slabs[1]=-8.84;p.slabs[2]=18.52;break;
        case BarePair:
            p.tracks[1]=4.;p.platforms=0;break;
        case OpposedWithBypass:
            p.roads=3;p.other=2;p.tracks[1]=4.;p.tracks[2]=8.;
            p.platforms=2;p.slabs[0]=-4.84;p.slabs[1]=12.84;break;
        case Opposed:
            p.tracks[1]=4.;p.platforms=2;p.slabs[0]=-4.84;p.slabs[1]=8.84;break;
        case Island:
            p.tracks[1]=9.68;p.slabs[0]=4.84;p.right=true;break;
        case ThreeIslands:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=23.36;p.tracks[4]=27.36;p.tracks[5]=37.04;
            p.roads=6;p.other=5;p.slabs[0]=4.84;p.slabs[1]=18.52;p.slabs[2]=32.2;
            p.platforms=3;p.right=true;break;
        case PilotSideTwoIslands:case PilotSideIslandSide:
            // Outside platform, island, then a second island or outer face.
            p.tracks[1]=4.;p.tracks[2]=13.68;p.tracks[3]=17.68;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;p.slabs[2]=22.52;
            p.platforms=3;p.roads=shape==PilotSideIslandSide?4:5;p.other=p.roads-1;
            if(p.roads==5)p.tracks[4]=27.36;
            break;
        case PilotTwoIslandsSide:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=23.36;p.tracks[4]=27.36;
            p.slabs[0]=4.84;p.slabs[1]=18.52;p.slabs[2]=32.2;
            p.platforms=3;p.roads=5;p.other=4;p.right=true;break;
        case FourRoads:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=23.36;
            p.roads=4;p.other=3;p.slabs[0]=4.84;p.slabs[1]=18.52;p.platforms=2;p.right=true;break;
        // Same two islands and four roads viewed from each assigned track.
        // The first two variants approach from an inner road (left platform).
        case InnerPair:
            p.roads=4;p.platforms=2;p.tracks[1]=4.;p.tracks[2]=-9.68;p.tracks[3]=13.68;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;break;
        case InnerToOuter:
            p.roads=4;p.other=2;p.platforms=2;p.tracks[1]=4.;p.tracks[2]=13.68;p.tracks[3]=-9.68;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;break;
        case OuterToInner:
            p.roads=4;p.other=2;p.platforms=2;p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=23.36;
            p.slabs[0]=4.84;p.slabs[1]=18.52;p.right=true;break;
        case TurnFromSecond: // Kaihin-Makuhari 2, now facing Nishi-Funabashi
            p.roads=4;p.platforms=2;p.tracks[1]=9.68;p.tracks[2]=-4.;p.tracks[3]=-13.68;
            p.slabs[0]=4.84;p.slabs[1]=-8.84;p.right=true;break;
        case KunitachiUp: // Omiya service uses the island's track 2, not 3
            p.roads=3;p.platforms=2;p.tracks[1]=4.;p.tracks[2]=-9.68;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;break;
        case KamoArrival:case KamoDeparture:
            // The diesel terminates between both islands. Use the same
            // physical transfer face after reversing the cab.
            p.roads=3;p.platforms=2;p.tracks[1]=9.68;p.tracks[2]=-9.68;
            p.slabs[0]=4.84;p.slabs[1]=-4.84;p.right=shape==KamoArrival;break;
        case HachiojiReturn: // track 3, facing west on arrival
            p.roads=6;p.other=2;p.platforms=3;
            p.tracks[1]=4.;p.tracks[2]=13.68;p.tracks[3]=-9.68;p.tracks[4]=-13.68;p.tracks[5]=-23.36;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;p.slabs[2]=-18.52;break;
        case YonoNorth:case YonoSouth:case ShintoshinNorth:case ShintoshinSouth:{
            const bool south=shape==YonoSouth || shape==ShintoshinSouth;
            const bool yono=shape==YonoNorth || shape==YonoSouth;
            p.roads=8;p.platforms=yono?1:2;
            for(int r=2;r<p.roads;++r)p.tracks[r]=musashino::parallel(south,yono?musashino::Yono:musashino::Shintoshin,r);
            p.tracks[1]=4.;
            p.slabs[0]=.5*(p.tracks[6]+p.tracks[7]);
            if(!yono)p.slabs[1]=.5*(p.tracks[4]+p.tracks[5]);
            break;
        }
        case QuadIsland:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=17.68;
            p.roads=4;p.other=3;p.slabs[0]=4.84;p.right=true;break;
        case SeparatedDecks:
            // Minami-sunamachi after the May 2024 switch. No live centre road.
            p.tracks[1]=19.36;p.slabs[0]=4.84;p.slabs[1]=14.52;
            p.platforms=2;p.right=true;break;
        case FencedTwin:
            p.tracks[1]=10.34;p.slabs[0]=4.84;p.slabs[1]=15.18;
            p.platforms=2;p.right=true;break;
        case FencedTwinDown:
            p.tracks[1]=10.34;p.slabs[0]=-4.84;p.slabs[1]=5.5;p.platforms=2;break;
        case IslandSide:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.roads=3;p.other=2;
            p.slabs[0]=4.84;p.slabs[1]=18.52;p.platforms=2;p.right=true;break;
        case TwoIslands:
            p.tracks[1]=9.68;p.tracks[2]=19.36;p.roads=3;p.other=2;
            p.slabs[0]=4.84;p.slabs[1]=14.52;p.platforms=2;p.right=true;break;
        case IslandLoopSide:
            p.tracks[1]=9.68;p.tracks[2]=13.68;p.tracks[3]=17.68;p.roads=4;p.other=3;
            p.slabs[0]=4.84;p.slabs[1]=22.52;p.platforms=2;p.right=true;break;
        case SideLoopIsland:
            p.tracks[1]=4.;p.tracks[2]=8.;p.tracks[3]=17.68;p.roads=4;p.other=3;
            p.slabs[0]=-4.84;p.slabs[1]=12.84;p.platforms=2;break;
        case SideIsland:
            p.tracks[1]=4.;p.tracks[2]=13.68;p.roads=3;p.other=2;
            p.slabs[0]=-4.84;p.slabs[1]=8.84;p.platforms=2;break;
        }
        for(int a=0;a<p.platforms;++a)for(int r=0;r<p.roads;++r){
            const double delta=p.slabs[a]-p.tracks[r];
            if(std::abs(delta)<4.841)p.edges[p.faces++]=p.tracks[r]+(delta>0?1.97:-1.97);
        }
        return p;
    }
    bool hibiyaPlatforms(int i)const{
        if(!info || i<0 || i>=info->count)return false;
        const std::string_view id=info->stops[i].id;
        return (id=="sk_nakameguro" || id=="tq_nakameguro") && pattern(i)==FourRoads;
    }
    bool sagamiOrigin()const{
        return kind()==BranchRoute::SagamiLine || kind()==BranchRoute::SagamiHachioji;
    }
    bool jrKosugi(int i)const{
        if(!info || i<0 || i>=info->count)return false;
        // The Tokyu station shares the sk_ identifier on Ogawa services.
        const std::string_view id=info->stops[i].id;
        if(game::expansion::shonanTrialRoute(kind()))return id=="ssl_musashikosugi";
        return id=="sk_musashikosugi" && (game::expansion::sotokyuJr(kind()) || game::expansion::freight(kind()));
    }
    bool jrKosugiDown()const{
        return game::expansion::freight(kind()) ||
               (game::expansion::shonanTrialRoute(kind()) && !shonan_scene::reverse(kind()));
    }
    double extension(double m,int i)const{
        // Keep the three selected Omiya platform roads beyond the stopping
        // marker. The chart reverses there, the through tracks do not end.
        if(musashino::viaOmiya(kind()) && musashino::forward(kind(),info->length(),local(mark(i)))==info->length())
            return omiyaFan(m);
        if(musashino::viaOmiya(kind()) && musashino::passing(musashino::forward(kind(),info->length(),local(m))) &&
           musashino::passing(musashino::forward(kind(),info->length(),local(mark(i)))))return 1.;
        const double d=m-mark(i);
        const int platformCars=jrKosugi(i)?15:cars();
        const double past=std::max(d-26.,-d-20.*platformCars-26.);
        // Blend to the common running roads at the nearest-station
        // boundary, even where 173 m of throat will not fit.
        const int neighbour=d>0.?i+1:i-1;
        // The widest pilot station has a 37 m outer road. Keep its approach
        // gradual while still clearing the neighbouring station's throat.
        const double throat=game::expansion::pilot(kind())?265.:173.;
        const double available=neighbour<0 || neighbour>=info->count?throat:
            std::clamp(std::abs(mark(neighbour)-mark(i))*.5-10.*platformCars-26.,1.,throat);
        const double t=std::clamp(1.-past/available,0.,1.);
        return t*t*(3.-2.*t);
    }
    // Nishi-Funabashi: the Musashino and Keiyo lines cross above the front of
    // our platforms, 10 m behind the stopping mark. Negative elsewhere.
    double crossHall()const{
        if(!info || !game::expansion::city(kind()))return -1.;
        for(int i=0;i<info->count;++i){
            const std::string_view id=info->stops[i].id;
            if(id.size()>3 && id.substr(3)=="nishifunabashi")return mark(i)-10.;
        }
        return -1.;
    }
    // Nihongi, trains towards Naoetsu. The platform roads end ahead of the
    // buffers; the running line passes on the right, and a siding under a snow
    // shed lies across it on the Nagano side. Layout after OpenStreetMap (ODbL),
    // distances rounded, all on one level.
    static constexpr double RefugeBack=430.,RefugeEnd=590.,Diamond=380.,Rejoin=330.,StubEnd=24.;
    double refugeStop()const{
        if(kind()!=BranchRoute::Myoko)return -1.;
        for(int i=0;i<info->count;++i)if(std::string_view(info->stops[i].id)=="se_nihongi")return mark(i);
        return -1.;
    }
    bool nearRefuge(double m)const{
        const double s=refugeStop();
        return s>0. && m>s-RefugeEnd-30. && m<s+Rejoin;
    }
    double bypass(double m)const{ // running line, right of the platform road
        const double x=m-refugeStop();
        return 22.*ramp(x+Diamond,190.)*ramp(Rejoin-x,220.);
    }
    double refuge(double m)const{return 5.6*ramp(refugeStop()-Diamond-m,95.);}
    // Where our own train is, 0 before it leaves the platform, 1 backing, 2 on.
    double ownRoad(double m,int phase)const{
        if(!phase || !nearRefuge(m))return 0.;
        return m<refugeStop()-Diamond?refuge(m):phase==2?bypass(m):0.;
    }
    static double ramp(double x,double d){
        const double t=std::clamp(x/d,0.,1.);
        return t*t*(3.-2.*t);
    }
    // Toyoko and Meguro lines side by side from Hiyoshi to Den-en-chofu. This
    // train keeps to the outer road; oncoming Toyoko trains use the far one.
    double quad(double m)const{
        // Four tracks from Kusatsu to Nishi-Akashi: fast trains keep outside.
        if(kind()==BranchRoute::TokaidoKansai)return ramp(local(m)-45700.,300.)*ramp(166400.-local(m),300.);
        if(game::expansion::city(kind())){
            for(const auto& q:game::expansion::CityQuads)if(q.part==game::expansion::cityIndex(kind()))
                return ramp(local(m)-q.from,300.)*ramp(q.to-local(m),300.);
            return 0.;
        }
        const double a=kind()==BranchRoute::EbinaOgawa?29800.:kind()==BranchRoute::ShonanOgawa?27000.:-1.;
        if(a<0.)return 0.;
        const double x=local(m)-a;
        return ramp(x,300.)*ramp(5500.-x,250.);
    }
    double base(double m)const{
        if(game::expansion::pilot(kind())){
            const double distance=std::max(0.,local(m));
            if(info->single(distance))return 0.;
            double space=1.;
            const auto& leg=game::expansion::pilotLeg(kind(),distance);
            if(leg.start>0 && info->single(leg.start-1.))space=ramp(distance-leg.start,220.);
            if(leg.end<info->length() && info->single(leg.end))space=std::min(space,ramp(leg.end-distance,220.));
            return 4.*space;
        }
        const double x=local(m);
        switch(kind()){
            case BranchRoute::Negishi:case BranchRoute::AsamaUp:return 4.;
            case BranchRoute::Airport:return 4.*ramp(game::expansion::TsuchiyaM-x,245.);
            case BranchRoute::Uno:case BranchRoute::UnoUp:{
                const double down=game::expansion::fromOkayama(kind(),x);
                return 4.*ramp(down-10600.,220.)*ramp(13400.-down,205.);
            }
            default:break;
        }
        if(game::expansion::sotokyu(kind()))return 4.*ramp(game::expansion::sotokyuSingle(kind())-x,220.)+8.*quad(m);
        if(game::expansion::tokaido(kind()))return 4.+8.*quad(m);
        if(game::expansion::city(kind())){
            double open=1.;
            for(const auto& s:game::expansion::CitySingles)if(s.part==game::expansion::cityIndex(kind()))
                open=std::min(open,std::max(ramp(s.from-x,220.),ramp(x-s.to,220.)));
            return 4.*open+8.*quad(m);
        }
        if(game::expansion::shonanTrialRoute(kind()) || game::expansion::kosei(kind()) || game::expansion::freight(kind()))return 4.;
        // Double track between short single sections at either end.
        if(game::expansion::johoku(kind()))return 4.*ramp(x-450.,180.)*ramp(10750.-x,180.);
        if(game::expansion::tsurumi(kind()))return 4.*ramp(game::expansion::tsurumiSingle(kind())+60.-x,180.);
        if(!game::expansion::shinetsu(kind()))return 0.;
        const double g=x+game::expansion::chain(kind()).metre;
        return 4.*std::max({ramp(221100.-g,220.),ramp(g-246300.,220.)*ramp(254500.-g,220.)});
    }
    // Kagurazaka: westbound B1 above eastbound B2. The level separation
    // and throat lengths are estimates. Shift only after clearing the roof.
    KeiyoLevel toyosuna()const{return KeiyoLevel::forRoute(kind());}
    double upperRail(double m)const{
        if(game::expansion::pilot(kind()))return toyosuna().otherOffset(m);
        if(kind()!=BranchRoute::TozaiThrough && kind()!=BranchRoute::ToyoThrough)return 0.;
        return 8.6*ramp(750.-std::abs(local(m)-16100.),430.);
    }
    double returnRoad(double m)const{
        if(game::expansion::pilot(kind()) || upperRail(m)<=0.)return opposite(m);
        return 4.*ramp(std::abs(local(m)-16100.)-145.,175.);
    }
    // Ramps end at exactly zero on the open single line. AI encounters
    // can use the loop only between the two platform clearances.
    double opposite(double m)const{
        if(kind()==BranchRoute::NambuBranch)return industrial::returnRoad(local(m));
        if(!info)return 4.;
        const int k=nearest(m);
        const double f=extension(m,k),common=base(m);
        if(f<=0.)return common;
        const auto p=station(k);
        return common+(p.tracks[p.other]-common)*f;
    }
    double siding(double m,int inner=1)const{
        const int k=nearest(m);
        if(k<0)return 0.;
        const auto p=station(k);
        if(inner<1 || inner>=p.other)return opposite(m);
        const double f=extension(m,k);
        const double q=quad(m),open=base(m)*(1.-q)+4.*inner*q;
        // Show the same up-line connection at Yutenji from either cab.
        // Timetabled movements on the shared bypass are not simulated.
        if(inner==1 && kind()!=BranchRoute::ToyokoDown && yutenji(k))
            return p.tracks[1]*f;
        // Split the eastbound refuge off the eastbound main, not the
        // opposing road. Also applies to the outer-main island stations.
        if(inner==1 && (outsideLoops(k) || ((kind()==BranchRoute::TozaiThrough ||
           kind()==BranchRoute::ToyoThrough) && local(mark(k))>=36200. &&
           local(mark(k))<=40200. && p.other==3)))return p.tracks[inner]*f;
        if(kind()>=BranchRoute::PilotZ0 && kind()<=BranchRoute::PilotZD &&
           (inner*2<p.other || (p.other==2 && pattern(k)==OuterToInner)))
            return p.tracks[inner]*f;
        return open*(1.-f)+p.tracks[inner]*f;
    }
    // Independent corridor roads, not loops branching from the player's
    // pair. Keep one physical frame across the nearest-station boundary.
    double omiyaM(double m)const{return musashino::forward(kind(),info->length(),local(m));}
    bool omiyaParallel(double m)const{
        return musashino::viaOmiya(kind()) && omiyaM(m)>=42225.;
    }
    double omiyaFan(double m)const{
        // nearest() uses the centre of the consist. Start after the later
        // of the two chart boundaries, even for the reverse journey.
        return ramp(omiyaM(m)-.5*(musashino::Shintoshin+info->length())-125.,300.);
    }
    double omiyaRoad(double m,int r)const{
        const double x=omiyaM(m);
        const bool south=musashino::inbound(kind());
        const double y=musashino::parallel(south,x,r);
        // At the southern limit, take the adjacent lines off-scene on
        // either side of the open cutting, clear of the tunnel entrance.
        const double away=36.*ramp(43050.-x,825.);
        // Leave room for the existing platform faces at Omiya. The west
        // road clears the side slab. Do not infer turnouts or track numbers.
        const double west=r==2?8.*ramp(x-44750.,550.):0.;
        return y+(y>0.?away+west+9.68*omiyaFan(m):-away-west);
    }
    double outsidePilotRoad(double m,int i,const sagami::Plan& p,int r)const{
        if(musashino::viaOmiya(kind()) && p.roads==8)return omiyaRoad(m,r);
        const bool far=p.tracks[r]>0.;
        return (far?opposite(m):0.)+(p.tracks[r]-(far?p.tracks[p.other]:0.))*extension(m,i);
    }
    double motosumiyoshiSpur(double m,int i,bool far)const{
        const double road=game::expansion::meguro(kind())?neighbour(m,far,0):far?opposite(m):0.;
        const double offset=toyokoBypass(i)?4.:-4.;
        return road+(far?-offset:offset)*extension(m,i);
    }
    // Both ends of the shared centre track have a crossover to the
    // down main. Locations are approximate, aligned to the 12.5 m strips.
    double yutenjiDistance(double m,int i)const{
        const double d=m-mark(i);
        return std::max(d,-20.*cars()-d);
    }
    double yutenjiCrossover(double m,int i)const{
        const double centre=siding(m,1);
        const double down=kind()==BranchRoute::ToyokoDown?0.:opposite(m);
        return centre+(down-centre)*ramp(yutenjiDistance(m,i)-37.5,87.5);
    }
    bool hasSiding(double m,int inner=1)const{
        const int k=nearest(m);
        return k>=0 && inner>=1 && inner<station(k).other && (extension(m,k)>0. || quad(m)>0.);
    }
    bool right(double m)const{
        const int k=nearest(m);
        return k>=0 && station(k).right;
    }
    double edge(double m,bool rightSide)const{
        const int k=nearest(m);
        const auto p=station(k);
        const double f=extension(m,k);
        const double ordinary=rightSide?base(m)+2.:-2.;
        double out=ordinary+((rightSide?p.outer():p.left())-ordinary)*f;
        if(omiyaParallel(m)){
            const int roadJM=rightSide==musashino::inbound(kind())?2:7;
            const double outerJM=omiyaRoad(m,roadJM);
            out=rightSide?std::max(out,outerJM+2.):std::min(out,outerJM-2.);
        }
        if(hokuhoku::active(kind())){
            const double y=hokuhoku::refuge(kind(),local(m));
            out=rightSide?std::max(out,y+2.):std::min(out,y-2.);
        }
        if(f>0. && game::expansion::meguro(kind()) && motosumiyoshi(k)){
            const double extra=motosumiyoshiSpur(m,k,rightSide);
            out=rightSide?std::max(out,extra+2.):std::min(out,extra-2.);
        }
        if(kind()==BranchRoute::NambuBranch){
            if(rightSide && m>=675. && m<2412.5)out=std::max(out,industrial::freightDown(m)+2.);
            if(!rightSide && m>=1550. && m<=2300.)out=std::min(out,industrial::bypass(m)-2.);
            if(!rightSide && m>=3375.)out=std::min(out,industrial::terminalRoad(m)-2.);
        }
        if(rightSide && nearRefuge(m))out=std::max({out,bypass(m)+2.,m<refugeStop()-Diamond?refuge(m)+2.:0.});
        if(negishiEnd() && rightSide!=toOfuna()){
            // Keep the full clearance at Hongodai yard. Taper both ends
            // of its approach instead of stepping across a tile.
            const double u=ofunaM(m);
            const double apron=ramp(std::min(u-2700.,4250.-u),250.);
            out=rightSide?std::max(out,39.*apron):std::min(out,-35.*apron);
        }
        if(jobanRapid() && rightSide==(kind()==BranchRoute::JobanUp)){
            // Preserve the full envelope around the Ayase local turnback.
            // The two 200 m transitions are outside its third road.
            const double width=ramp(530.-std::abs(jobanM(m)-9900.),200.);
            out=rightSide?std::max(out,31.*width):std::min(out,-27.*width);
        }
        if(info && (game::expansion::laned(kind()) || game::expansion::shonanTrialRoute(kind()) || negishiEnd()))for(int n=0;n<Lanes;++n){
            if(lane(m,rightSide,n)<=0.)continue;
            const double y=neighbour(m,rightSide,n)+(rightSide?2.:-2.);
            out=rightSide?std::max(out,y):std::min(out,y);
        }
        return out;
    }
    // The Tokaido freight pair approaches on its own structure. Do
    // not span the entire 61 m gap with a single pier at the crossing.
    double deckEdge(double m,bool rightSide)const{
        const double boundary=edge(m,rightSide);
        if(kind()!=BranchRoute::NambuBranch || !rightSide || m<675. || m>=1100.)return boundary;
        return std::min(boundary,2.+(industrial::freightDown(1100.))*ramp(m-1000.,100.));
    }
};
} // namespace ot::rail
