#pragma once
#include "Tokyu.h"
#include "BranchLines.h"
#include "BranchStock.h"

namespace ot::game::expansion {
inline constexpr int First=sotetsu::ThroughLast+1;
inline constexpr const char* Revision="/beta3-extensions-v1";
// Trains of the Sotetsu and Tokyu tables that also run beyond their own line.
// They keep the bodies, cab and desk of those services, so they are no Drivers.
struct Guest {const char* formation;const char* name;int cars;};
inline constexpr Guest Guests[]={
    {"f_tokyu5050_4000","東急5050系4000番台",10},{"f_sotetsu20000","相鉄20000系",10},
    {"f_sotetsu12000","相鉄12000系",10},{"f_e233_7000","E233系7000番台",10},
};
enum GuestModel:int {Guest5050=-2,Guest20000=-3,Guest12000=-4,Guest233=-5};
inline constexpr const Guest* guest(int model){return model<=-2 && model>=-1-int(std::size(Guests))?&Guests[-2-model]:nullptr;}
inline const char* stockName(int model){const auto* g=guest(model);return g?g->name:model>=0?Drivers[model].name:"";}
inline int stockCars(int model){const auto* g=guest(model);return g?g->cars:model>=0?Drivers[model].cars:15;}
struct Working {
    Route route;
    int model;
    const char* destination;
    int minute;
    const char* id;
    const char* pattern=""; // calls of its own, see TokaidoStops.inl
};
inline constexpr Working Workings[]={
    {Route::Gotemba,0,"沼津",550,"svc_b3_gt_numazu_313"},
    {Route::Gotemba,1,"沼津",550,"svc_b3_gt_numazu_211"},
    {Route::Gotemba,2,"沼津",550,"svc_b3_gt_numazu_315"},
    {Route::Negishi,3,"大宮",283,"svc_b3_ng_omiya"},
    {Route::Negishi,3,"南浦和",359,"svc_b3_ng_minamiurawa"},
    {Route::Negishi,4,"八王子",1295,"svc_b3_ng_hachioji_e233"},
    {Route::Negishi,5,"八王子",1295,"svc_b3_ng_hachioji_205"},
    {Route::Uno,Uno113,"宇野",915,"svc_b3_un_uno_113"},
    {Route::Uno,Uno223,"宇野",975,"svc_b3_un_uno_223"},
    {Route::Uno,Uno227,"宇野",975,"svc_b3_un_uno_227"},
    {Route::Airport,-1,"成田空港",1002,"svc_b3_na_airport"},
    {Route::Abiko,9,"成田",367,"svc_b3_ab_narita"},
    // Append only. In particular, keep the airport and Abiko slots fixed.
    {Route::Uno,Uno115,"宇野",975,"svc_b3_un_uno_115"},
    {Route::Takasaki,stock(data::TrainSeries::Series115_Shonan),"高崎",543,"svc_b3_tk_takasaki_115"},
    {Route::Usui,stock(data::TrainSeries::Series189),"軽井沢",640,"svc_b3_su_karuizawa_189"},
    {Route::Usui,stock(data::TrainSeries::Series115_Nagano),"軽井沢",702,"svc_b3_su_karuizawa_115"},
    {Route::Shinano,stock(data::TrainSeries::SeriesSR1),"長野",612,"svc_b3_sn_nagano_sr1"},
    {Route::Shinano,stock(data::TrainSeries::Series115_Shinano),"長野",731,"svc_b3_sn_nagano_115"},
    {Route::Shinano,stock(data::TrainSeries::Series115_Nagano),"長野",851,"svc_b3_sn_nagano_115n"},
    {Route::Myoko,stock(data::TrainSeries::SeriesET127),"直江津",588,"svc_b3_my_naoetsu_et127"},
    {Route::Myoko,stock(data::TrainSeries::Series115_Nagano),"直江津",905,"svc_b3_my_naoetsu_115"},
    {Route::Shinetsu,stock(data::TrainSeries::Series189),"直江津",540,"svc_b3_st_naoetsu_189"},
    {Route::EbinaOgawa,Guest5050,"小川町",558,"svc_b3_eo_ogawa_5050"},
    {Route::EbinaOgawa,Guest20000,"小川町",678,"svc_b3_eo_ogawa_20000"},
    {Route::ShonanOgawa,Guest5050,"小川町",604,"svc_b3_yo_ogawa_5050"},
    {Route::EbinaKawagoe,Guest12000,"川越",486,"svc_b3_ek_kawagoe_12000"},
    {Route::EbinaKawagoe,Guest233,"川越",631,"svc_b3_ek_kawagoe_e233"},
    {Route::ShonanKawagoe,Guest12000,"川越",742,"svc_b3_yk_kawagoe_12000"},
    // Trial departures from Uno. No published working is reproduced here.
    {Route::UnoUp,Uno115,"岡山",1046,"svc_b3_uo_okayama_115"},
    {Route::UnoUp,Uno113,"岡山",985,"svc_b3_uo_okayama_113"},
    {Route::UnoUp,Uno223,"岡山",1050,"svc_b3_uo_okayama_223"},
    {Route::UnoUp,Uno227,"岡山",1108,"svc_b3_uo_okayama_227"},
    {Route::AsamaUp,stock(data::TrainSeries::Series189),"上野",870,"svc_b3_sd_ueno_189"},
    // Tokyo to Shimonoseki by section. Trial times; the last entry picks the calls.
    {Route::TokaidoEast,stock(data::TrainSeries::Series113_Shonan),"熱海",545,"svc_b3_ta_atami_113"},
    {Route::TokaidoEast,stock(data::TrainSeries::Series211_3000),"熱海",612,"svc_b3_ta_atami_211"},
    {Route::TokaidoEast,stock(data::TrainSeries::Series215),"熱海",685,"svc_b3_ta_atami_215","acty"},
    {Route::TokaidoEast,stock(data::TrainSeries::Series185),"伊豆急下田",600,"svc_b3_ta_odoriko_185","odoriko"},
    {Route::TokaidoEast,stock(data::TrainSeries::SeriesE257_2000),"伊豆急下田",660,"svc_b3_ta_odoriko_e257","odoriko"},
    {Route::TokaidoShizuoka,stock(data::TrainSeries::Series211_5000),"浜松",430,"svc_b3_tb_hamamatsu_211"},
    {Route::TokaidoShizuoka,stock(data::TrainSeries::Series115_Shonan),"浜松",520,"svc_b3_tb_hamamatsu_115"},
    {Route::TokaidoShizuoka,stock(data::TrainSeries::Series313_5000),"浜松",640,"svc_b3_tb_hamamatsu_313"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series311),"米原",470,"svc_b3_tc_maibara_311"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series313_5000),"米原",585,"svc_b3_tc_rapid_313","rapid"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series311),"米原",720,"svc_b3_tc_special_311","special"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series313_5000),"米原",750,"svc_b3_tc_special_313","special"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series113_Kansai),"姫路",400,"svc_b3_td_himeji_113"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series207),"姫路",480,"svc_b3_td_himeji_207"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series321),"姫路",540,"svc_b3_td_himeji_321"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series221),"姫路",600,"svc_b3_td_rapid_221","rapid"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series223_2000),"姫路",660,"svc_b3_td_rapid_223","rapid"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series223_2000),"姫路",690,"svc_b3_td_special_223","special"},
    {Route::TokaidoKansai,stock(data::TrainSeries::Series225_0),"姫路",735,"svc_b3_td_special_225","special"},
    {Route::SanyoHimeji,Uno113,"岡山",420,"svc_b3_te_okayama_113"},
    {Route::SanyoHimeji,Uno115,"岡山",560,"svc_b3_te_okayama_115"},
    {Route::SanyoHimeji,stock(data::TrainSeries::Series223_2000),"岡山",640,"svc_b3_te_okayama_223"},
    {Route::SanyoOkayama,Uno115,"広島",430,"svc_b3_tf_hiroshima_115"},
    {Route::SanyoOkayama,Uno113,"広島",590,"svc_b3_tf_hiroshima_113"},
    {Route::SanyoOkayama,Uno227,"広島",670,"svc_b3_tf_hiroshima_227"},
    {Route::SanyoHiroshima,Uno115,"下関",410,"svc_b3_tg_shimonoseki_115"},
    {Route::SanyoHiroshima,Uno227,"下関",600,"svc_b3_tg_shimonoseki_227"},
    // Asked for on 25 December 2026: more stock at Kozu, and two short lines.
    {Route::Gotemba,stock(data::TrainSeries::SeriesE231_1000),"沼津",430,"svc_b3_gt_numazu_e231"},
    {Route::Gotemba,stock(data::TrainSeries::SeriesE233_3000),"沼津",1010,"svc_b3_gt_numazu_e233"},
    {Route::SagamiLine,stock(data::TrainSeries::SeriesE131_500),"橋本",475,"svc_b3_sm_hashimoto_e131"},
    {Route::TsurumiMain,stock(data::TrainSeries::SeriesE131_1000),"扇町",430,"svc_b3_tr_ogimachi_e131"},
    {Route::TsurumiSea,stock(data::TrainSeries::SeriesE131_1000),"海芝浦",1035,"svc_b3_tu_umishibaura_e131"},
    {Route::KoseiLine,stock(data::TrainSeries::Series113_Kansai),"近江塩津",455,"svc_b3_ks_shiotsu_113"},
    {Route::KoseiLine,stock(data::TrainSeries::Series221),"近江塩津",570,"svc_b3_ks_shiotsu_221"},
    {Route::KoseiLine,stock(data::TrainSeries::Series223_2000),"近江塩津",645,"svc_b3_ks_special_223","special"},
    {Route::KoseiLine,stock(data::TrainSeries::Series225_0),"近江塩津",765,"svc_b3_ks_special_225","special"},
    {Route::YamatojiLine,stock(data::TrainSeries::Series113_Kansai),"JR難波",440,"svc_b3_ym_namba_113"},
    {Route::YamatojiLine,stock(data::TrainSeries::Series221),"JR難波",575,"svc_b3_ym_namba_221"},
    {Route::YamatojiLine,stock(data::TrainSeries::Series221),"JR難波",615,"svc_b3_ym_rapid_221","rapid"},
    // Limited expresses. Shinano, Hida and Hakuto are taken over at Nagoya,
    // Gifu and Kyoto; the real trains leave our line beyond the last call.
    {Route::TokaidoEast,stock(data::TrainSeries::Series373),"静岡",535,"svc_b3_ta_tokai_373","tokai"},
    {Route::TokaidoEast,stock(data::TrainSeries::Series285),"高松・出雲市",1310,"svc_b3_ta_sunrise_285","sunrise"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series383),"大阪",615,"svc_b3_tc_shinano_383","shinano"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::SeriesHC85),"大阪",1100,"svc_b3_tc_hida_hc85","hida"},
    {Route::TokaidoKansai,stock(data::TrainSeries::SeriesHOT7000),"鳥取・倉吉",530,"svc_b3_td_hakuto_hot7000","hakuto"},
    {Route::SanyoHimeji,stock(data::TrainSeries::Series285),"高松・出雲市",327,"svc_b3_te_sunrise_285","sunrise"},
    {Route::JohokuLine,stock(data::TrainSeries::SeriesKiHa11_300),"枇杷島",470,"svc_b3_jh_biwajima_kiha11"},
    {Route::JohokuLine,stock(data::TrainSeries::SeriesKiHa11_300),"枇杷島",1060,"svc_b3_jh_evening_kiha11"},
    // Asked for on 26 December 2026: no published working runs this way.
    {Route::FreightFujisawa,Guest233,"藤沢",655,"svc_b3_fj_fujisawa_e233"},
    {Route::FreightFujisawa,Guest233,"藤沢",1090,"svc_b3_fj_evening_e233"},
    // Asked for on 28 December 2026: the present suburban stock from Tokyo.
    {Route::TokaidoEast,stock(data::TrainSeries::SeriesE231_1000_Ten),"熱海",575,"svc_b3_ta_atami_e231"},
    {Route::TokaidoEast,stock(data::TrainSeries::SeriesE233_3000_Ten),"熱海",640,"svc_b3_ta_atami_e233"},
};
inline constexpr int Count=int(std::size(Workings));
inline constexpr int Last=First+Count-1;
inline constexpr int GotembaSlot=First,NegishiSlot=First+3,UnoSlot=First+7;
inline constexpr int AirportSlot=First+10,AbikoSlot=First+11;
inline constexpr int UnoMenu[]={First+12,UnoSlot,UnoSlot+1,UnoSlot+2};
inline constexpr int UnoChoices=int(std::size(UnoMenu));
inline constexpr int unoRow(int slot){
    for(int i=0;i<UnoChoices;++i)if(UnoMenu[i]==slot)return i;
    return -1;
}
inline constexpr bool previousUnoAvailable(int slot){
    return slot>=UnoSlot && slot<AirportSlot;
}
// Menu rows 7.. follow Takasaki, Usui, Shinano, Myoko, the through express
// the four Sotetsu through lines, Uno to Okayama, the up Asama and the
// seven sections from Tokyo to Shimonoseki.
inline constexpr int ShinetsuFirst=First+13,Lines=32;
inline constexpr int lineOf(int slot){
    // Older lines keep their own rows even when a train joins them later.
    return slot<ShinetsuFirst || slot>Last || Workings[slot-First].route<Route::Takasaki?-1:7+int(Workings[slot-First].route)-int(Route::Takasaki);
}
inline constexpr int lineRow(int slot){
    int n=0;
    for(int i=ShinetsuFirst;i<slot;++i)n+=lineOf(i)==lineOf(slot);
    return n;
}
inline constexpr int lineSlot(int line,int row){
    for(int i=ShinetsuFirst;i<=Last;++i)if(lineOf(i)==line && row--==0)return i;
    return -1;
}
inline constexpr int lineCount(int line){
    int n=0;
    for(int i=ShinetsuFirst;i<=Last;++i)n+=lineOf(i)==line;
    return n;
}
inline constexpr bool limited(std::string_view p){return p=="odoriko" || p=="tokai" || p=="sunrise" || p=="shinano" || p=="hida" || p=="hakuto";}
inline constexpr bool express(const Working& w){return w.model==stock(data::TrainSeries::Series189) || limited(w.pattern);}
inline const Stop* stopsFor(const Working& w,const Corridor& c){
    if(*w.pattern)for(const auto& p:Patterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    if(*w.pattern)for(const auto& p:ExpressPatterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    if(*w.pattern)for(const auto& p:KoseiPatterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    return c.stops;
}
inline const char* tokaidoClass(const Working& w){
    const std::string_view p=w.pattern;
    return limited(p)?"特急":p=="special"?"新快速":p=="acty"||p=="rapid"?"快速":"普通";
}
inline constexpr const char* versionFor(int slot,bool previousUno=false){
    return !previousUno && unoRow(slot)>=0?"/uno-services-v2":Revision;
}
inline constexpr const char* unoEdition(int model){
    return model==Uno113?"2023年 653M 参考":model==Uno115?"2019年 661M 参考":
           model==Uno227?"2024年 657M 参考":"ゲーム用の特別運用";
}
static_assert(Workings[AirportSlot-First].route==Route::Airport &&
              Workings[AbikoSlot-First].route==Route::Abiko &&
              Workings[UnoMenu[0]-First].model==Uno115,"Stable replay and menu order");
inline const Working* working(std::string_view id){
    for(const auto& w:Workings)if(id==w.id)return &w;
    return nullptr;
}
inline const Working* atSlot(int slot){
    return slot>=First && slot<=Last?&Workings[slot-First]:nullptr;
}
inline constexpr int selection(int line,int run,int model){
    if(line==4)return GotembaSlot+model;
    if(line==5)return NegishiSlot+run+(run==2?model:0);
    if(line>=7)return lineSlot(line,model);
    if(line==6 && model>=0 && model<UnoChoices)return UnoMenu[model];
    return -1;
}
inline const char* zone(Route r,double m){
    if(shinetsuLine(r)){
        const double g=fromUeno(r,m);
        if(g<30000 || (g>99000 && g<103500) || (g>179500 && g<184500) || (g>214000 && g<220500) || g>284500)return "se_urban";
        return (g>129000 && g<144500) || (g>228000 && g<268000)?"se_hills":"se_rural";
    }
    if(sotokyu(r))return m>(sotokyuJr(r)?86000.:78000.)?"sk_suburb":"sk_urban";
    if(tokaido(r)){
        const double g=m+chain(r).metre;
        // Hakone and Yui by the sea, Sekigahara, Rokko foot and the Inland Sea.
        if((g>86000. && g<120500.) || (g>403000. && g<437000.) || (g>842000. && g<878000.))return "se_hills";
        constexpr double Towns[][2]={{0.,72000.},{124000.,152000.},{168000.,184000.},{252000.,262000.},{288000.,297000.},{322000.,404000.},
            {448000.,456000.},{484000.,652000.},{726000.,752000.},{784000.,794000.},{880000.,918000.},{932000.,938000.},{988000.,1002000.},{1026000.,1034000.},{1098000.,1118000.}};
        for(const auto& t:Towns)if(g>=t[0] && g<=t[1])return "se_urban";
        return "se_rural";
    }
    m=fromOkayama(r,m);
    switch(r){
    case Route::SagamiLine:
        return m<3000 || (m>13800 && m<17000) || m>27500?"ab_urban":"ab_rural";
    case Route::TsurumiMain:case Route::TsurumiSea:return m<2100?"ng_urban":"ng_industrial";
    // Otsu, then the shore below Hira; the last hills before Omi-Shiotsu.
    case Route::KoseiLine:return m<17000?"se_urban":(m>39000 && m<46500) || m>66000?"se_hills":"se_rural";
    case Route::JohokuLine:return "se_urban";
    case Route::FreightFujisawa:return m<21500?"sk_urban":"se_urban";
    case Route::YamatojiLine:return m<1800 || (m>14000 && m<17600) || m>24500?"se_urban":m>17600 && m<23500?"se_hills":"se_rural";
    case Route::Gotemba:
        if(m<2100 || (m>9200 && m<11100) || (m>34200 && m<36800) || m>55900)return "gt_urban";
        return (m>12800 && m<34400) || (m>39000 && m<48700)?"gt_hills":"gt_rural";
    case Route::Negishi:
        if(m>=9550 && m<=15750)return "ng_industrial";
        return m<1800 || m>17400?"ng_urban":"ng_hills";
    case Route::Uno:case Route::UnoUp:
        if(m<4600 || (m>13800 && m<15650))return "un_urban";
        if(m>=30900)return "un_coast";
        return m>=25100?"un_hills":"un_rural";
    case Route::Abiko:
        return m<4000 || (m>11200 && m<14700) || m>31000?"ab_urban":"ab_rural";
    case Route::Airport:
        if(m>=38000)return "na_airport";
        return m<5100 || (m>=6840 && m<=9100) || (m>=27900 && m<=31000)?"na_urban":"na_rural";
    default:return "rural";
    }
}
inline void installBands(const Corridor& c,data::Service& train){
    const double start=c.offset();
    for(int i=0;i<c.bands;++i){
        const double a=start+c.limits[i].m,b=start+(i+1<c.bands?c.limits[i+1].m:c.length());
        data::SpeedBand band{a,b,c.limits[i].kmh/3.6,{}};
        if(!train.speedBands.empty()){
            const auto& previous=train.speedBands.back();
            if(previous.limitMps>band.limitMps)band.noticeM=std::max(previous.startM,a-1100.);
        }
        train.speedBands.push_back(band);
    }
}
inline bool appendPath(data::ScenarioBundle& bundle,const Corridor& c){
    data::Path path;
    if(c.route==Route::Airport){
        const auto parent=std::find_if(bundle.paths.begin(),bundle.paths.end(),
            [](const auto& p){return p.id=="p_kurihama_chiba";});
        if(parent==bundle.paths.end())return false;
        path.edgeIds=parent->edgeIds;
    }
    path.id=std::string("p_b3_")+c.key;
    for(int i=0;i<c.count;++i){
        const auto& stop=c.stops[i];
        const auto n=std::find_if(bundle.nodes.begin(),bundle.nodes.end(),[&](const auto& p){return p.id==stop.id;});
        if(n==bundle.nodes.end())bundle.nodes.push_back({stop.id,stop.name,data::NodeKind::Station});
        else if(n->name!=stop.name)return false;
        if(i==0)continue;
        const auto& prev=c.stops[i-1];
        data::Edge e;
        e.id=std::string(c.key)+"_leg_"+std::to_string(i-1);
        e.fromNodeId=prev.id;e.toNodeId=stop.id;e.lengthM=stop.m-prev.m;
        e.geometryId="g_"+e.id;e.operatorIds={c.operatorId};
        for(int x=0;x<e.lengthM;x+=500){
            const auto id="tile_"+e.id+"_"+std::to_string(x);
            bundle.tiles.push_back({id,double(x),std::min(double(x+500),e.lengthM),zone(c.route,prev.m+x)});
            e.tileIds.push_back(id);
        }
        bundle.edges.push_back(e);path.edgeIds.push_back(e.id);
    }
    bundle.paths.push_back(path);
    return true;
}
inline bool append(data::ScenarioBundle& bundle,bool previousUno=false){
    if(bundle.services.size()!=First-1 || !addRollingStock(bundle,previousUno))return false;
    for(const auto& c:Corridors)if(!appendPath(bundle,c))return false;
    for(int i=0;i<Count;++i){
        const auto& w=Workings[i];
        const auto& c=*get(w.route);
        data::Service trip;
        int start=(previousUno && w.route==Route::Uno?975:w.minute)*60,vertex=0,first=0;
        if(w.route==Route::Airport){
            // Same cut and four-car coupling as the E235 rapid from Kurihama.
            // The 60 km inherited portion stays save-compatible.
            trip=bundle.services[ChibaSlot-1];
            if(trip.id!="svc_chiba_e235" || trip.calls.size()!=28 || trip.speedBands.back().endM!=60000.)return false;
            constexpr int departures[]={0,5,10,13,17,27,31,34,39,44,47,52,55,64,68,73,77,82,86,88,91,95,100,105,111,116,124,131};
            for(size_t j=0;j<trip.calls.size();++j){
                auto& call=trip.calls[j];
                call.depS=start+60*departures[j];
                if(j==0)call.arrS=call.depS;
                else call.arrS=call.depS-(j==5?300:j==18?60:j==27?180:30);
            }
            for(auto& event:trip.events)event.id+="_airport";
            vertex=int(trip.calls.back().vertex);start=int(trip.calls.back().depS);
        }else{
            const auto* visitor=guest(w.model);
            trip.formationId=visitor?std::string(visitor->formation):std::string("f_")+specFor(w.model,previousUno).code;
            int from=0;
            while(from+1<c.count && stopsFor(w,c)[from].arrive<0)++from;
            trip.calls.push_back({from,c.stops[from].id,start,start});vertex=0;first=from;
        }
        trip.pathId=std::string("p_b3_")+c.key;
        trip.id=w.id;trip.serviceClass=std::string("mixed_trial_")+c.key;
        trip.seed=4272000+First+i;trip.era="fictional_mixed_era";
        if(w.route==Route::Uno && !previousUno && w.model!=Uno223)
            trip.era=w.model==Uno113?"reference_2023_653M":w.model==Uno115?"reference_2019_661M":"reference_2024_657M";
        for(int j=first+1;j<c.count;++j){
            const auto& stop=stopsFor(w,c)[j];
            if(stop.arrive<0)continue;
            int a=stop.arrive,d=stop.depart;
            // Only the endpoints of the older 661M are documented here.
            // Keep intermediate times provisional, including the last leg.
            if(w.route==Route::Uno && w.model==Uno115 && j==c.count-1)a=d=58*60;
            if(w.route==Route::Negishi){
                constexpr int south[]={0,4,7,10,13,16,20,22,25,27,29,33};
                constexpr int west[]={0,4,7,10,13,16,19,22,24,26,28,31};
                if(w.model!=3 || w.minute==359){
                    d=(w.model==3?south[j]:west[j])*60;
                    a=d-(j==c.count-1?0:25);
                }
            }
            trip.calls.push_back({vertex+j,stop.id,start+a,start+d});
        }
        installBands(c,trip);
        bundle.services.push_back(trip);
    }
    return bundle.services.size()==Last;
}
} // namespace ot::game::expansion
