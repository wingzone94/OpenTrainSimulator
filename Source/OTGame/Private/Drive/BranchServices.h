#pragma once
#include <array>
#include "Tokyu.h"
#include "BranchLines.h"
#include "BranchStock.h"
#include "Honda.h"

namespace ot::game::expansion {
// A positive direction means car 1 leads the player. Opposing trains
// face the other way. Do not reverse the individual Honda portions here.
inline int coastalDirection(Route route,data::TrainSeries series){
    using T=data::TrainSeries;
    if(series==T::Series205_Musashino || series==T::Series209_Musashino || series==T::SeriesE231_Musashino){
        switch(route){
            case Route::PilotZ6: case Route::PilotZ9: case Route::PilotZA: case Route::PilotZC:return 1;
            case Route::PilotZ7: case Route::PilotZ8: case Route::PilotZB: case Route::PilotZD:return -1;
            default:return 0;
        }
    }
    if(series==T::Series103_Keiyo || series==T::Series201_Keiyo || series==T::Series205_Keiyo ||
       series==T::Series209_Keiyo || series==T::SeriesE233_5000){
        switch(route){
            case Route::PilotZ1: case Route::PilotZ3: case Route::PilotZ5: case Route::PilotZ9:return 1;
            case Route::PilotZ0: case Route::PilotZ2: case Route::PilotZ4: case Route::PilotZ8:return -1;
            default:return 0;
        }
    }
    return 0;
}
// The only playable 321 service heads from Maibara toward Himeji.
inline bool reverse321View(Route route,data::TrainSeries series,int first,int count){
    return route==Route::TokaidoKansai && series==data::TrainSeries::Series321 && first==7 && count==7;
}
inline bool reverseCoastalView(Route route,data::TrainSeries series,int leadingNumber,int count){
    if(route==Route::PilotZ0 || route==Route::PilotZ1 || route==Route::PilotZ2 || route==Route::PilotZ3)return false;
    return (count==10 || count==8) && leadingNumber==count && coastalDirection(route,series)>0;
}
// Before Honda the route selected by the player does not determine the
// destination of the other portion. The four-car unit always goes to Naruto.
inline const char* keiyoPortionSign(Route route,bool four){
    return route==Route::PilotZ0 || route==Route::PilotZ2 ?
           (four?"Naruto":"Katsuura"):"Tokyo";
}
inline constexpr int First=sotetsu::ThroughLast+1;
inline constexpr const char* Revision="/beta3-extensions-v1";
// Trains of the Sotetsu and Tokyu tables that also run beyond their own line.
// They keep the bodies, cab and desk of those services, so they are no Drivers.
struct Guest {const char* formation;const char* name;int cars;};
inline constexpr Guest Guests[]={
    {"f_tokyu5050_4000","東急5050系4000番台",10},{"f_sotetsu20000","相鉄20000系",10},
    {"f_sotetsu12000","相鉄12000系",10},{"f_e233_7000","E233系7000番台",10},
    {"f_tokyu3020","東急3020系",8},{"f_tokyu3000","東急3000系",8},{"f_tokyu3000renewal","東急3000系 リニューアル車",8},{"f_tokyu5080","東急5080系",8},
};
enum GuestModel:int {Guest5050=-2,Guest20000=-3,Guest12000=-4,Guest233=-5,Guest3020=-6,Guest3000=-7,Guest3000R=-8,Guest5080=-9};
inline constexpr const Guest* guest(int model){return model<=-2 && model>=-1-int(std::size(Guests))?&Guests[-2-model]:nullptr;}
inline const char* stockName(int model){const auto* g=guest(model);return g?g->name:model>=0?Drivers[model].name:"";}
inline int stockCars(int model){const auto* g=guest(model);return g?g->cars:model<0?15:model==stock(data::TrainSeries::SeriesE257_2500)?14:Drivers[model].cars;}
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
    // Asked for on the same day: the suburban lines of Tokyo, the Chuo line both
    // ways round and the sets of JR West that used to run on to Ogaki. Trial times.
    {Route::KeihinTohoku,stock(data::TrainSeries::SeriesE233_1000),"大船",372,"svc_b3_kt_ofuna_e233"},
    {Route::KeihinTohoku,stock(data::TrainSeries::SeriesE233_1000),"大船",645,"svc_b3_kt_rapid_e233","rapid"},
    {Route::KeihinTohoku,stock(data::TrainSeries::Series209_Keihin),"大船",660,"svc_b3_kt_rapid_209","rapid1988"},
    {Route::KeihinTohoku,stock(data::TrainSeries::Series209_500_Keihin),"大船",430,"svc_b3_kt_ofuna_2095","old"},
    {Route::KeihinRefresh,stock(data::TrainSeries::SeriesE233_1000),"大船",690,"svc_b3_kr_refresh_e233"},
    {Route::YamanoteOuter,stock(data::TrainSeries::Series205_Yamanote),"渋谷・新宿方面",500,"svc_b3_mo_outer_205","old"},
    {Route::YamanoteOuter,stock(data::TrainSeries::SeriesE231_500),"渋谷・新宿方面",560,"svc_b3_mo_outer_e231","old"},
    {Route::YamanoteOuter,stock(data::TrainSeries::SeriesE235_0),"渋谷・新宿方面",620,"svc_b3_mo_outer_e235"},
    {Route::YamanoteInner,stock(data::TrainSeries::Series205_Yamanote),"品川・東京方面",520,"svc_b3_mi_inner_205","old"},
    {Route::YamanoteInner,stock(data::TrainSeries::SeriesE231_500),"品川・東京方面",580,"svc_b3_mi_inner_e231","old"},
    {Route::YamanoteInner,stock(data::TrainSeries::SeriesE235_0),"品川・東京方面",640,"svc_b3_mi_inner_e235"},
    {Route::YamanoteRefresh,stock(data::TrainSeries::Series205_Yamanote),"渋谷・新宿方面",660,"svc_b3_mr_refresh_205","old"},
    {Route::YamanoteRefresh,stock(data::TrainSeries::SeriesE231_500),"渋谷・新宿方面",690,"svc_b3_mr_refresh_e231","old"},
    {Route::YokohamaLine,stock(data::TrainSeries::Series205_Yokohama),"八王子",480,"svc_b3_yh_hachioji_205"},
    {Route::YokohamaLine,stock(data::TrainSeries::SeriesE233_6000),"八王子",540,"svc_b3_yh_hachioji_e233"},
    {Route::YokohamaLine,stock(data::TrainSeries::SeriesE233_6000),"八王子",655,"svc_b3_yh_rapid_e233","rapid"},
    {Route::ChuoRapid,stock(data::TrainSeries::Series201),"高尾",295,"svc_b3_ch_local_201"},
    {Route::ChuoRapid,stock(data::TrainSeries::SeriesE233_0),"高尾",310,"svc_b3_ch_local_e233"},
    {Route::ChuoRapid,stock(data::TrainSeries::Series201),"高尾",560,"svc_b3_ch_rapid_201","rapid"},
    {Route::ChuoRapid,stock(data::TrainSeries::SeriesE233_0),"高尾",620,"svc_b3_ch_rapid_e233","rapid"},
    {Route::ChuoRapid,stock(data::TrainSeries::Series201),"高尾",680,"svc_b3_ch_special_201","special"},
    {Route::ChuoRapid,stock(data::TrainSeries::SeriesE233_0),"高尾",700,"svc_b3_ch_special_e233","special"},
    {Route::ChuoExpress,stock(data::TrainSeries::SeriesE257_0),"松本",600,"svc_b3_az_azusa_e257","azusa"},
    {Route::ChuoExpress,stock(data::TrainSeries::SeriesE353),"松本",480,"svc_b3_az_azusa_e353","azusa"},
    {Route::ChuoExpress,stock(data::TrainSeries::SeriesE353),"松本",780,"svc_b3_az_super_e353","superazusa"},
    {Route::ChuoEast,stock(data::TrainSeries::Series115_Nagano),"甲府",530,"svc_b3_ce_kofu_115"},
    {Route::ChuoEast,stock(data::TrainSeries::Series211_Nagano),"甲府",600,"svc_b3_ce_kofu_211"},
    {Route::ChuoEast,stock(data::TrainSeries::SeriesE131_200),"甲府",690,"svc_b3_ce_kofu_e131"},
    {Route::ChuoKofu,stock(data::TrainSeries::Series115_Nagano),"松本",520,"svc_b3_cs_matsumoto_115"},
    {Route::ChuoKofu,stock(data::TrainSeries::Series211_Nagano),"松本",615,"svc_b3_cs_matsumoto_211"},
    {Route::ChuoKofu,stock(data::TrainSeries::SeriesE131_200),"松本",700,"svc_b3_cs_matsumoto_e131"},
    {Route::ShinonoiLine,stock(data::TrainSeries::Series115_Nagano),"長野",505,"svc_b3_sh_nagano_115"},
    {Route::ShinonoiLine,stock(data::TrainSeries::Series211_Nagano),"長野",570,"svc_b3_sh_nagano_211"},
    {Route::ShinonoiLine,stock(data::TrainSeries::SeriesE131_200),"長野",650,"svc_b3_sh_nagano_e131"},
    {Route::ShinonoiLine,stock(data::TrainSeries::Series383),"長野",700,"svc_b3_sh_shinano_383","shinano"},
    {Route::ChuoWest,stock(data::TrainSeries::Series211_5000),"中津川",440,"svc_b3_cw_nakatsugawa_211"},
    {Route::ChuoWest,stock(data::TrainSeries::Series315_3000),"中津川",500,"svc_b3_cw_nakatsugawa_315"},
    {Route::ChuoWest,stock(data::TrainSeries::Series313_5000),"中津川",600,"svc_b3_cw_rapid_313","rapid"},
    {Route::ChuoWest,stock(data::TrainSeries::Series383),"長野",540,"svc_b3_cw_shinano_383","shinano"},
    {Route::ChuoKiso,stock(data::TrainSeries::Series313_3000),"塩尻",530,"svc_b3_cn_shiojiri_313"},
    {Route::ChuoKiso,stock(data::TrainSeries::Series315_3000),"塩尻",620,"svc_b3_cn_shiojiri_315"},
    {Route::ChuoKiso,stock(data::TrainSeries::Series383),"長野",590,"svc_b3_cn_shinano_383","shinano"},
    {Route::OmeLine,stock(data::TrainSeries::Series201),"青梅",530,"svc_b3_om_ome_201"},
    {Route::OmeLine,stock(data::TrainSeries::SeriesE233_0),"青梅",610,"svc_b3_om_ome_e233"},
    {Route::OkutamaLine,stock(data::TrainSeries::SeriesE233_0_Four),"奥多摩",640,"svc_b3_oo_okutama_e233"},
    {Route::ChuoLocal,stock(data::TrainSeries::SeriesE231_0),"千葉",500,"svc_b3_cl_chiba_e231"},
    {Route::ChuoLocal,stock(data::TrainSeries::Series209_500),"千葉",560,"svc_b3_cl_chiba_2095"},
    {Route::ChuoLocal,stock(data::TrainSeries::SeriesE231_900),"千葉",600,"svc_b3_cl_chiba_e231p"},
    {Route::ChuoLocal,stock(data::TrainSeries::SeriesE235_Sobu),"千葉",650,"svc_b3_cl_chiba_e235"},
    {Route::TozaiThrough,stock(data::TrainSeries::SeriesE231_800),"津田沼",450,"svc_b3_tz_tsudanuma_e231"},
    {Route::TozaiThrough,stock(data::TrainSeries::Metro05),"津田沼",475,"svc_b3_tz_tsudanuma_05","rapid"},
    {Route::TozaiThrough,stock(data::TrainSeries::Metro07),"津田沼",1030,"svc_b3_tz_tsudanuma_07"},
    {Route::TozaiThrough,stock(data::TrainSeries::Metro15000),"津田沼",1060,"svc_b3_tz_tsudanuma_15000","rapid"},
    {Route::NambuBranch,stock(data::TrainSeries::Series101_Nambu),"浜川崎",500,"svc_b3_nb_hamakawasaki_101"},
    {Route::NambuBranch,stock(data::TrainSeries::Series205_1000),"浜川崎",600,"svc_b3_nb_hamakawasaki_205"},
    {Route::NambuBranch,stock(data::TrainSeries::SeriesE127_0),"浜川崎",700,"svc_b3_nb_hamakawasaki_e127"},
    {Route::ToyoThrough,stock(data::TrainSeries::Metro05),"東葉勝田台",540,"svc_b3_ty_katsutadai_05"},
    {Route::ToyoThrough,stock(data::TrainSeries::Metro07),"東葉勝田台",600,"svc_b3_ty_katsutadai_07"},
    {Route::ToyoThrough,stock(data::TrainSeries::Metro15000),"東葉勝田台",660,"svc_b3_ty_katsutadai_15000","rapid"},
    {Route::ToyoThrough,stock(data::TrainSeries::Toyo2000),"東葉勝田台",720,"svc_b3_ty_katsutadai_2000"},
    {Route::ToyoThrough,stock(data::TrainSeries::Toyo2000),"東葉勝田台",810,"svc_b3_ty_rapid_2000","rapid"},
    {Route::SagamiHachioji,stock(data::TrainSeries::SeriesE131_500),"八王子",440,"svc_b3_hc_hachioji_e131"},
    {Route::SagamiHachioji,stock(data::TrainSeries::SeriesE131_500),"八王子",1080,"svc_b3_hc_evening_e131"},
    {Route::TsurumiMain,stock(data::TrainSeries::Series103_Tsurumi),"扇町",450,"svc_b3_tr_ogimachi_103"},
    {Route::TsurumiMain,stock(data::TrainSeries::Series205_1100),"扇町",500,"svc_b3_tr_ogimachi_205"},
    {Route::TsurumiSea,stock(data::TrainSeries::Series103_Tsurumi),"海芝浦",1010,"svc_b3_tu_umishibaura_103"},
    {Route::TsurumiSea,stock(data::TrainSeries::Series205_1100),"海芝浦",1055,"svc_b3_tu_umishibaura_205"},
    {Route::OgakiUp,stock(data::TrainSeries::Series221),"大垣",420,"svc_b3_og_ogaki_221"},
    {Route::OgakiUp,stock(data::TrainSeries::Series223_2000),"大垣",1110,"svc_b3_og_ogaki_223"},
    {Route::OgakiUp,stock(data::TrainSeries::Series225_0),"大垣",1150,"svc_b3_og_ogaki_225"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series221),"姫路",480,"svc_b3_tc_ogaki_221","ogaki"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series223_2000),"姫路",375,"svc_b3_tc_ogaki_223","ogaki"},
    {Route::TokaidoNagoya,stock(data::TrainSeries::Series225_0),"姫路",400,"svc_b3_tc_ogaki_225","ogaki"},
    // Asked for on 29 December 2026: Ofuna to Omiya, the way back. Trial times.
    {Route::KeihinNorth,stock(data::TrainSeries::SeriesE233_1000),"大宮",385,"svc_b3_ku_omiya_e233"},
    {Route::KeihinNorth,stock(data::TrainSeries::SeriesE233_1000),"大宮",630,"svc_b3_ku_rapid_e233","rapid"},
    {Route::KeihinNorth,stock(data::TrainSeries::Series209_Keihin),"大宮",690,"svc_b3_ku_omiya_209","old"},
    {Route::KeihinNorth,stock(data::TrainSeries::Series209_500_Keihin),"大宮",420,"svc_b3_ku_omiya_2095","old"},
    // Asked for on 29 December 2026: Odakyu, Chiyoda, Joban, and the Shonan trains with
    // the classes that ran them in turn. Times are trial times, not a year's timetable.
    {Route::OdakyuDown,stock(data::TrainSeries::Odakyu4000),"小田原",540,"svc_b3_od_local_4000"},
    {Route::OdakyuDown,stock(data::TrainSeries::Odakyu4000),"小田原",620,"svc_b3_od_express_4000","express"},
    {Route::OdakyuDown,stock(data::TrainSeries::Odakyu4000),"小田原",600,"svc_b3_od_rapid_4000","rapid"},
    {Route::OdakyuDown,stock(data::TrainSeries::Odakyu60000),"小田原",660,"svc_b3_od_romance_mse","romance"},
    {Route::OdakyuUp,stock(data::TrainSeries::Odakyu4000),"新宿",430,"svc_b3_ou_local_4000"},
    {Route::OdakyuUp,stock(data::TrainSeries::Odakyu4000),"新宿",470,"svc_b3_ou_express_4000","express"},
    {Route::OdakyuUp,stock(data::TrainSeries::Odakyu4000),"新宿",500,"svc_b3_ou_rapid_4000","rapid"},
    {Route::OdakyuUp,stock(data::TrainSeries::Odakyu60000),"新宿",930,"svc_b3_ou_romance_mse","romance"},
    {Route::EnoshimaDown,stock(data::TrainSeries::Odakyu3000),"藤沢",570,"svc_b3_oe_local_3000"},
    {Route::EnoshimaDown,stock(data::TrainSeries::Odakyu4000),"藤沢",640,"svc_b3_oe_express_4000","express"},
    {Route::ShinjukuFujisawa,stock(data::TrainSeries::Odakyu4000),"藤沢",610,"svc_b3_xf_rapid_4000","rapid"},
    {Route::EnoshimaUp,stock(data::TrainSeries::Odakyu3000),"相模大野",480,"svc_b3_ow_local_3000"},
    {Route::EnoshimaUp,stock(data::TrainSeries::Odakyu4000),"相模大野",520,"svc_b3_ow_express_4000","express"},
    {Route::FujisawaShinjuku,stock(data::TrainSeries::Odakyu4000),"新宿",450,"svc_b3_xu_rapid_4000","rapid"},
    {Route::EnoshimaSea,stock(data::TrainSeries::Odakyu3000),"片瀬江ノ島",600,"svc_b3_of_sea_3000"},
    {Route::EnoshimaBack,stock(data::TrainSeries::Odakyu3000),"藤沢",630,"svc_b3_oz_fujisawa_3000"},
    {Route::TamaDown,stock(data::TrainSeries::Odakyu4000),"唐木田",560,"svc_b3_ot_karakida_4000"},
    {Route::TamaUp,stock(data::TrainSeries::Odakyu4000),"新百合ヶ丘",500,"svc_b3_oy_yurigaoka_4000"},
    {Route::ChiyodaJoban,stock(data::TrainSeries::Metro16000),"取手",600,"svc_b3_cy_through_16000"},
    {Route::ChiyodaJoban,stock(data::TrainSeries::SeriesE233_2000),"取手",625,"svc_b3_cy_through_e233"},
    {Route::ChiyodaJoban,stock(data::TrainSeries::Odakyu4000),"取手",650,"svc_b3_cy_through_4000"},
    {Route::JobanChiyoda,stock(data::TrainSeries::Metro16000),"代々木上原",540,"svc_b3_cu_through_16000"},
    {Route::JobanChiyoda,stock(data::TrainSeries::SeriesE233_2000),"代々木上原",565,"svc_b3_cu_through_e233"},
    {Route::JobanChiyoda,stock(data::TrainSeries::Odakyu4000),"代々木上原",590,"svc_b3_cu_through_4000"},
    {Route::JobanDown,stock(data::TrainSeries::SeriesE231_Joban),"取手",615,"svc_b3_jk_rapid_e231"},
    {Route::JobanUp,stock(data::TrainSeries::SeriesE231_Joban),"上野",455,"svc_b3_jn_rapid_e231"},
    {Route::ShonanShinjuku,stock(data::TrainSeries::SeriesE257_2000),"小田原",1170,"svc_b3_ln_shonan_e257","shonan"},
    {Route::ShonanShinjuku,stock(data::TrainSeries::SeriesE257_0),"小田原",1155,"svc_b3_ln_liner_e2570","liner"},
    {Route::ShonanShinjuku,stock(data::TrainSeries::Series251),"小田原",1230,"svc_b3_ln_liner_251","liner"},
    {Route::ShonanShinjuku,stock(data::TrainSeries::Series185),"小田原",1265,"svc_b3_ln_liner_185","liner"},
    {Route::ShonanShinjuku,stock(data::TrainSeries::Series215),"小田原",1290,"svc_b3_ln_liner_215","liner"},
    {Route::ShonanShinjuku,stock(data::TrainSeries::Series183),"小田原",1320,"svc_b3_ln_liner_183","liner"},
    {Route::ShonanShinjukuUp,stock(data::TrainSeries::SeriesE257_2000),"新宿",400,"svc_b3_lu_shonan_e257","shonan"},
    {Route::ShonanShinjukuUp,stock(data::TrainSeries::SeriesE257_0),"新宿",390,"svc_b3_lu_liner_e2570","liner"},
    {Route::ShonanShinjukuUp,stock(data::TrainSeries::Series251),"新宿",410,"svc_b3_lu_liner_251","liner"},
    {Route::ShonanShinjukuUp,stock(data::TrainSeries::Series215),"新宿",375,"svc_b3_lu_liner_215","liner"},
    {Route::ShonanShinjukuUp,stock(data::TrainSeries::Series183),"新宿",420,"svc_b3_lu_liner_183","liner"},
    {Route::ShonanTokyo,stock(data::TrainSeries::SeriesE257_2000),"小田原",1140,"svc_b3_lx_shonan_e257","shonan"},
    {Route::ShonanTokyo,stock(data::TrainSeries::Series215),"小田原",1110,"svc_b3_lx_liner_215","liner"},
    {Route::ShonanTokyo,stock(data::TrainSeries::Series185),"小田原",1200,"svc_b3_lx_liner_185","liner"},
    {Route::ShonanTokyo,stock(data::TrainSeries::Series251),"小田原",1260,"svc_b3_lx_liner_251","liner"},
    {Route::ShonanTokyo,stock(data::TrainSeries::Series183),"小田原",1350,"svc_b3_lx_liner_183","liner"},
    {Route::ShonanTokyoUp,stock(data::TrainSeries::SeriesE257_2000),"東京",385,"svc_b3_lt_shonan_e257","shonan"},
    {Route::ShonanTokyoUp,stock(data::TrainSeries::SeriesE257_2500),"東京",415,"svc_b3_lt_shonan_e2575","shonan"},
    {Route::ShonanTokyoUp,stock(data::TrainSeries::Series185),"東京",395,"svc_b3_lt_liner_185","liner"},
    {Route::ShonanTokyoUp,stock(data::TrainSeries::Series251),"東京",435,"svc_b3_lt_liner_251","liner"},
    {Route::ShonanTokyoUp,stock(data::TrainSeries::Series215),"東京",370,"svc_b3_lt_liner_215","liner"},
    {Route::ShonanTokyoUp,stock(data::TrainSeries::Series183),"東京",445,"svc_b3_lt_liner_183","liner"},
    {Route::ShonanSobuUp,stock(data::TrainSeries::SeriesE257_2000),"東京",420,"svc_b3_lb_shonan_e257","shonan"},
    {Route::ShonanSobuUp,stock(data::TrainSeries::Series215),"東京",405,"svc_b3_lb_liner_215","liner"},
    // Asked for on 29 December 2026: the Toyoko line, with set 5162. Trial times.
    {Route::ToyokoDown,stock(data::TrainSeries::Tokyu5050_Renewal),"元町・中華街",600,"svc_b3_qd_local_5162"},
    {Route::ToyokoDown,stock(data::TrainSeries::Tokyu5050_Renewal),"元町・中華街",640,"svc_b3_qd_express_5162","express"},
    {Route::ToyokoDown,Guest5050,"元町・中華街",660,"svc_b3_qd_tokkyu_5050","tokkyu"},
    {Route::ToyokoUp,stock(data::TrainSeries::Tokyu5050_Renewal),"渋谷",540,"svc_b3_qu_local_5162"},
    {Route::ToyokoUp,stock(data::TrainSeries::Tokyu5050_Renewal),"渋谷",570,"svc_b3_qu_express_5162","express"},
    {Route::ToyokoUp,Guest5050,"渋谷",620,"svc_b3_qu_tokkyu_5050","tokkyu"},
    // The closed section to Sakuragicho. No train of the time is in the game, so today's set runs there.
    {Route::ToyokoOldDown,stock(data::TrainSeries::Tokyu5050_Renewal),"桜木町",615,"svc_b3_qa_local_5162"},
    {Route::ToyokoOldDown,stock(data::TrainSeries::Tokyu5050_Renewal),"桜木町",655,"svc_b3_qa_express_5162","express"},
    {Route::ToyokoOldUp,stock(data::TrainSeries::Tokyu5050_Renewal),"渋谷",555,"svc_b3_qb_local_5162"},
    {Route::ToyokoOldUp,stock(data::TrainSeries::Tokyu5050_Renewal),"渋谷",585,"svc_b3_qb_express_5162","express"},
    // Trains of the companies beyond Shibuya, and the 5050 in its first livery. Trial times.
    {Route::ToyokoDown,stock(data::TrainSeries::Tokyu5050),"元町・中華街",700,"svc_b3_qd_local_5050"},
    {Route::ToyokoDown,stock(data::TrainSeries::Metro10000),"元町・中華街",720,"svc_b3_qd_express_10000","express"},
    {Route::ToyokoDown,stock(data::TrainSeries::Metro17000),"元町・中華街",735,"svc_b3_qd_tokkyu_17000","tokkyu"},
    {Route::ToyokoDown,stock(data::TrainSeries::Metro17000_8),"元町・中華街",750,"svc_b3_qd_local_17000_8"},
    {Route::ToyokoDown,stock(data::TrainSeries::Seibu6000),"元町・中華街",765,"svc_b3_qd_tokkyu_6000","tokkyu"},
    {Route::ToyokoDown,stock(data::TrainSeries::Seibu40000),"元町・中華街",780,"svc_b3_qd_express_40000","express"},
    {Route::ToyokoDown,stock(data::TrainSeries::Tobu9000),"元町・中華街",800,"svc_b3_qd_express_9000","express"},
    {Route::ToyokoDown,stock(data::TrainSeries::Tobu50070),"元町・中華街",815,"svc_b3_qd_tokkyu_50070","tokkyu"},
    {Route::ToyokoUp,stock(data::TrainSeries::Tokyu5050),"渋谷",655,"svc_b3_qu_local_5050"},
    {Route::ToyokoUp,stock(data::TrainSeries::Metro10000),"渋谷",675,"svc_b3_qu_express_10000","express"},
    {Route::ToyokoUp,stock(data::TrainSeries::Metro17000),"渋谷",690,"svc_b3_qu_tokkyu_17000","tokkyu"},
    {Route::ToyokoUp,stock(data::TrainSeries::Metro17000_8),"渋谷",705,"svc_b3_qu_local_17000_8"},
    {Route::ToyokoUp,stock(data::TrainSeries::Seibu6000),"渋谷",720,"svc_b3_qu_tokkyu_6000","tokkyu"},
    {Route::ToyokoUp,stock(data::TrainSeries::Seibu40000),"渋谷",735,"svc_b3_qu_express_40000","express"},
    {Route::ToyokoUp,stock(data::TrainSeries::Tobu9000),"渋谷",755,"svc_b3_qu_express_9000","express"},
    {Route::ToyokoUp,stock(data::TrainSeries::Tobu50070),"渋谷",770,"svc_b3_qu_tokkyu_50070","tokkyu"},
    // Meguro Line. Trial times.
    {Route::MeguroDown,Guest3000,"日吉",560,"svc_b3_qm_local_3000"},
    {Route::MeguroDown,Guest3000R,"日吉",580,"svc_b3_qm_express_3000r","express"},
    {Route::MeguroDown,Guest3020,"日吉",600,"svc_b3_qm_express_3020","express"},
    {Route::MeguroDown,Guest5080,"日吉",620,"svc_b3_qm_local_5080"},
    {Route::MeguroUp,Guest3000,"目黒",530,"svc_b3_qn_local_3000"},
    {Route::MeguroUp,Guest3000R,"目黒",550,"svc_b3_qn_express_3000r","express"},
    {Route::MeguroUp,Guest3020,"目黒",570,"svc_b3_qn_express_3020","express"},
    {Route::MeguroUp,Guest5080,"目黒",590,"svc_b3_qn_local_5080"},
#include "ThroughServices.inl"
#include "OdakyuTrials.inl"
#include "ShonanTrials.inl"
#include "SotetsuConnections.inl"
};
inline constexpr int Count=int(std::size(Workings));
inline constexpr int Last=First+Count-1;
inline constexpr Working Trials[]={
#include "PilotServices.inl"
};
inline constexpr bool revisedRegional(Route r){
    return (r>=Route::PilotZ0 && r<=Route::PilotZR) || (r>=Route::PilotZW && r<=Route::PilotZZ) || (r>=Route::PilotQ0 && r<=Route::PilotQE);
}
inline constexpr int LastTrial=Last+int(std::size(Trials));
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
inline constexpr int ShinetsuFirst=First+13,Lines=8+int(Route::ShonanSobuUp)-int(Route::Takasaki);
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
inline constexpr bool limited(std::string_view p){return p=="odoriko" || p=="tokai" || p=="sunrise" || p=="shinano" || p=="hida" || p=="hakuto" || p=="azusa" || p=="superazusa" || p=="romance" || p=="shonan";}
inline constexpr bool express(const Working& w){return w.model==stock(data::TrainSeries::Series189) || limited(w.pattern);}
#include "OdakyuExpress.inl"
#include "SotetsuPatterns.inl"
inline const Stop* stopsFor(const Working& w,const Corridor& c){
    if(sotokyu(w.route))if(const auto* calls=connectionPattern(w))return calls;
    if(std::string_view(w.pattern)=="od_trial"){
        if(w.route==Route::ShinjukuSea)return TrialShinjukuSea.data();
        if(w.route==Route::SeaShinjuku)return TrialSeaShinjuku.data();
        if(w.route==Route::ShinjukuTama)return TrialShinjukuTama.data();
        if(w.route==Route::TamaShinjuku)return TrialTamaShinjuku.data();
    }
    if(*w.pattern)for(const auto& p:Patterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    if(*w.pattern)for(const auto& p:ExpressPatterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    if(*w.pattern)for(const auto& p:KoseiPatterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    if(*w.pattern)for(const auto& p:CityPatterns)if(p.route==w.route && std::string_view(p.tag)==w.pattern)return p.stops;
    if(w.route==Route::TokaidoNagoya && std::string_view(w.pattern)=="ogaki")return TokaidoNagoyaOgakiStops;
    return c.stops;
}
inline const char* tokaidoClass(const Working& w){
    const std::string_view p=w.pattern;
    return limited(p)?"特急":p=="special"?"新快速":p=="acty"||p=="rapid"?"快速":"普通";
}
inline constexpr bool shonanTrial(std::string_view id){
    return id=="svc_b3_sa_special" || id=="svc_b3_sb_special" ||
           id=="svc_b3_sc_local" || id=="svc_b3_se_local";
}
// The words on the train itself for the city lines.
inline const char* cityClass(const Working& w){
    if(shonanTrialRoute(w.route))return std::string_view(w.pattern)=="ssl_special"?"特別快速":"普通";
    const std::string_view p=w.pattern;
    if(limited(p))return "特急";
    if(p=="special")return "中央特快";
    if(p=="liner")return w.route==Route::ShonanShinjuku?"ホームライナー小田原":w.route==Route::ShonanShinjukuUp?"おはようライナー新宿":"湘南ライナー";
    if(toyoko(w.route) || meguro(w.route))return p=="tokkyu"?"特急":p=="express"?"急行":"各駅停車";
    if(fujisawaRapid(w.route))return "快速急行";
    if(p=="od_trial")return "急行";
    if(through(w.route))return p=="rapid"?"快速":"各駅停車";
    if(odakyu(w.route))return p=="express"?"急行":p=="rapid"?"快速急行":"各駅停車";
    if(w.route==Route::JobanDown || w.route==Route::JobanUp)return "快速";
    if(p.substr(0,5)=="rapid")return "快速";
    switch(w.route){
    case Route::KeihinTohoku:case Route::KeihinRefresh:case Route::KeihinNorth:case Route::YamanoteOuter:case Route::YamanoteInner:case Route::YamanoteRefresh:
    case Route::ChuoRapid:case Route::ChuoLocal:case Route::TozaiThrough:case Route::ToyoThrough:
    case Route::ChiyodaJoban:case Route::JobanChiyoda:return "各駅停車";
    default:return "普通";
    }
}
// Sign of a vehicle on the city lines, or nothing where the usual choice holds.
inline const char* citySign(Route r,std::string_view pattern,data::TrainSeries s,bool oncoming=false){
    using T=data::TrainSeries;
    const bool rapid=pattern.substr(0,5)=="rapid";
    switch(r){
#include "ThroughSigns.inl"
    case Route::KeihinTohoku:case Route::KeihinRefresh:
        if(s==T::SeriesE233_1000)return oncoming?"Omiya":rapid?"OfunaRapid":"Return";
        if(s==T::Series209_500_Keihin)return oncoming?"Board":rapid?"Rapid":"Return";
        return oncoming?"Return":"Board";
    case Route::KeihinNorth:
        if(s==T::SeriesE233_1000)return oncoming?"Return":rapid?"OmiyaRapid":"Omiya";
        return oncoming?"Return":"Board";
    case Route::YokohamaLine:return oncoming?"Return":rapid && s==T::SeriesE233_6000?"Rapid":"Board";
    case Route::ChuoRapid:
        if(oncoming)return "Board";
        if(s==T::Series201)return pattern=="special"?"Special":"Return";
        return s==T::SeriesE233_0?(pattern=="special"?"Special":rapid?"Return":"Local"):"Return";
    case Route::ChuoExpress:return s==T::SeriesE233_0 || s==T::Series201?"Board":s==T::SeriesE131_200?"Return":"Board";
    case Route::OmeLine:return oncoming?"Board":"Ome";
    case Route::OkutamaLine:return oncoming?"Ome":"Okutama";
    case Route::ChuoEast:return "Return";
    case Route::ChuoKofu:return oncoming?"Return":"Board";
    case Route::ShinonoiLine:return oncoming?"Board":"Nagano";
    case Route::ChuoWest:return oncoming?"Nagoya":s==T::Series313_5000 && rapid?"NakatsuRapid":"Nakatsugawa";
    case Route::ChuoKiso:return oncoming?"Nakatsugawa":"Shiojiri";
    case Route::ChuoLocal:return oncoming?"Board":"Return";
    case Route::TozaiThrough:
        if(s==T::SeriesE231_800)return oncoming?"Mitaka":"Return";
        return oncoming?"Board":"Tsudanuma";
    case Route::ToyoThrough:
        if(s==T::Toyo2000)return oncoming?"Return":"Board";
        return oncoming?(s==T::SeriesE231_800?"Mitaka":"Board"):"Return";
    case Route::NambuBranch:return oncoming?"Return":"Board";
    case Route::SagamiHachioji:return oncoming?"Return":s==T::SeriesE131_500?"Hachioji":"Board";
    case Route::OgakiUp:return oncoming?(s==T::Series311?"Board":"Return"):"Ogaki";
    case Route::TsurumiSea:return oncoming?"Return":"Sea";
    case Route::OdakyuDown:return oncoming?"Return":pattern=="express"?"Board":rapid?"Rapid":"Local";
    case Route::OdakyuUp:return oncoming?"Board":pattern=="express"?"Return":rapid?"RapidUp":"LocalUp";
    case Route::EnoshimaDown:return oncoming?"Sagami":pattern=="express"?"ExpressFujisawa":rapid?"RapidFujisawa":"Fujisawa";
    case Route::EnoshimaUp:return oncoming?"Fujisawa":pattern=="express"?"ExpressSagami":rapid?"RapidSagami":"Sagami";
    case Route::EnoshimaSea:return oncoming?"Fujisawa":"Enoshima";
    case Route::EnoshimaBack:return oncoming?"Enoshima":"Fujisawa";
    case Route::TamaDown:return oncoming?"Yurigaoka":"Karakida";
    case Route::TamaUp:return oncoming?"Karakida":"Yurigaoka";
    case Route::ChiyodaJoban:if(s==T::Odakyu4000)return oncoming?"Uehara":"Toride";return oncoming?"Board":"Return";
    case Route::JobanChiyoda:if(s==T::Odakyu4000)return oncoming?"Toride":"Uehara";return oncoming?"Return":"Board";
    case Route::JobanDown:return oncoming?"Return":"Board";
    case Route::JobanUp:return oncoming?"Board":"Return";
    case Route::EbinaOgawa:case Route::ShonanOgawa:return oncoming && s==T::Tokyu5050_Renewal?"Board":"";
    case Route::ToyokoDown:return oncoming?"Return":pattern=="express"?"Express":pattern=="tokkyu"?"Motomachi":"Board";
    case Route::ToyokoUp:return oncoming?"Board":pattern=="express"?"ExpressUp":pattern=="tokkyu"?"Shibuya":"Return";
    case Route::ToyokoOldDown:return oncoming?"Return":pattern=="express"?"ExpressSakuragicho":"Sakuragicho";
    case Route::ToyokoOldUp:return oncoming?"Sakuragicho":pattern=="express"?"ExpressUp":"Return";
    default:return yamanote(r)?"Board":"";
    }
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
    for(const auto& w:Trials)if(id==w.id)return &w;
    for(const auto& w:Workings)if(id==w.id)return &w;
    return nullptr;
}
// Rails, passing stock and the meet camera must share the same origin.
// Keep immutable copies: BranchTerrain is copied when generating scenery.
inline const Corridor* tozaiTrack(const Corridor* path,std::string_view service){
    if(!path || (path->route!=Route::TozaiThrough && path->route!=Route::ToyoThrough &&
                 path->route!=Route::ChuoRapid && path->route!=Route::ChuoExpress &&
                 path->route!=Route::ToyokoDown && path->route!=Route::ToyokoUp))return path;
    const auto* w=working(service);
    if(!w || w->route!=path->route)return path;
    const auto* base=get(path->route);
    const auto* calls=stopsFor(*w,*base);
    if(calls==base->stops)return base;
    // Toyoko express services use the outer bypass at Motosumiyoshi.
    // Keep the local table and pre-2004 Sakuragicho paths untouched.
    if(path->route==Route::ToyokoDown || path->route==Route::ToyokoUp ||
       path->route==Route::ChuoRapid || path->route==Route::ChuoExpress){
        const auto withStops=[](Route route,const Stop* stops){
            auto c=*get(route);c.stops=stops;return c;
        };
        static const Corridor variants[]={
            withStops(Route::ChuoRapid,ChuoRapidRapidStops),withStops(Route::ChuoRapid,ChuoRapidSpecialStops),
            withStops(Route::ChuoExpress,ChuoExpressAzusaStops),withStops(Route::ChuoExpress,ChuoExpressSuperazusaStops),
            withStops(Route::ToyokoDown,ToyokoDownExpressStops),withStops(Route::ToyokoDown,ToyokoDownTokkyuStops),
            withStops(Route::ToyokoUp,ToyokoUpExpressStops),withStops(Route::ToyokoUp,ToyokoUpTokkyuStops)
        };
        for(const auto& variant:variants)if(variant.stops==calls)return &variant;
        return base;
    }
    static const Corridor tz=[]{
        auto c=*get(Route::TozaiThrough);c.stops=TozaiThroughRapidStops;return c;
    }();
    static const Corridor ty=[]{
        auto c=*get(Route::ToyoThrough);c.stops=ToyoThroughRapidStops;return c;
    }();
    return calls==tz.stops?&tz:calls==ty.stops?&ty:base;
}
inline const Working* atSlot(int slot){
    if(slot>Last && slot<=LastTrial)return &Trials[slot-Last-1];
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
    if(pilot(r))return pilotLeg(r,m).zone;
    if(shonanTrialRoute(r)){
        const bool west=r==Route::ShonanTakasakiOdawara || r==Route::ShonanOdawaraTakasaki;
        const auto& line=*get(r);
        const double along=(r==Route::ShonanOdawaraTakasaki || r==Route::ShonanZushiUtsunomiya)?line.length()-m:m;
        const double relative=along-(west?74700.:82500.);
        if(relative< -18000.)return along<4500.?"se_urban":"se_rural";
        if(relative< -4000.)return "sk_suburb";
        if(relative<65000.)return "sk_urban";
        if(!west && relative>76000.)return "se_hills";
        return relative>95000.?"sk_suburb":"se_urban";
    }
    if(through(r))if(const auto* part=segment(r,m))return zone(part->source,part->local(m));
    if(shinetsuLine(r)){
        const double g=fromUeno(r,m);
        if(g<30000 || (g>99000 && g<103500) || (g>179500 && g<184500) || (g>214000 && g<220500) || g>284500)return "se_urban";
        return (g>129000 && g<144500) || (g>228000 && g<271500)?"se_hills":"se_rural";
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
    if(city(r)){
        const auto& part=cityPart(r);
        const std::string_view key=part.chain;
        const double g=part.metre+(part.turned?part.length-m:m);
        if(key=="kt" || key=="mo" || key=="cl" || key=="tz" || key=="ty" || key=="tq" || key=="qs")return key=="ty" && g>45000.?"sk_suburb":"sk_urban";
        if(key=="yh" || key=="nb")return key=="nb"?"ng_industrial":"se_urban";
        // Tanzawa foot beyond Hon-Atsugi, the dunes, and the fields past Kita-Kogane.
        if(key=="od")return g>49000. && g<74000.?"se_hills":g>45000.?"se_rural":"se_urban";
        if(key=="oe" || key=="of" || key=="ot")return "se_urban";
        if(key=="cy" || key=="jk")return g>(key=="cy"?45500.:33500.)?"ab_rural":"sk_urban";
        if(key=="ln" || key=="lt" || key=="lb")return g>64000.?"se_rural":"se_urban";
        if(key=="hc")return g<3000 || (g>13800 && g<17000) || g>27500?"ab_urban":"ab_rural";
        if(key=="om")return g<19000.?"se_urban":"se_hills";
        // Kobotoke and Sasago, the Kofu basin, Suwa, then the Shinonoi line over Hijiri.
        if(key=="cc")return g<54000. || (g>130000. && g<138000.) || (g>191000. && g<204000.) || (g>233000. && g<238000.) || g>290000.?"se_urban":
                            g<112000. || (g>146000. && g<176000.) || (g>204000. && g<220000.) || (g>246000. && g<284000.)?"se_hills":"se_rural";
        if(key=="cw")return g<30000. || (g>78000. && g<81500.)?"se_urban":(g>32000. && g<44000.) || g>82000.?"se_hills":"se_rural";
        return g>415000. && g<437000.?"se_hills":"se_rural";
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
        // Kasuga crosses the company border at Kameyama, not at the
        // Yamatoji Line naming boundary at Kamo.
        if(c.route==Route::PilotZM || c.route==Route::PilotZN)
            e.operatorIds={std::string_view(pilotLeg(c.route,prev.m).section)=="ka"?"jr_central":"jr_west"};
        if(hokuhoku(c.route) || oito(c.route) || coastRoute(c.route))
            e.operatorIds={snowOperator(pilotLeg(c.route,prev.m).section)};
        if(through(c.route))if(const auto* part=segment(c.route,prev.m))e.operatorIds={get(part->source)->operatorId};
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
        int later=0;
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
            // Nihongi: out of the dead-end platform backwards. The time it takes
            // is an estimate of this game, added to the provisional times.
            if(w.route==Route::Myoko && !trip.calls.empty() && trip.calls.back().switchbackM>0.)later=150;
            trip.calls.push_back({vertex+j,stop.id,start+a+later,start+d+later});
            if(w.route==Route::Myoko && std::string_view(stop.id)=="se_nihongi")trip.calls.back().switchbackM=430.;
        }
        installBands(c,trip);
        bundle.services.push_back(trip);
    }
    return bundle.services.size()==Last;
}
inline void installCoastCap(data::Service& train,data::TrainSeries series){
    using S=data::TrainSeries;
    const int cap=series==S::Series413 || series==S::Series475 || series==S::Series415_800?100:
                  series==S::SeriesEF81_24?110:
                  series==S::Series521_Hokuriku || series==S::Series485 || series==S::Series489?120:130;
    // Merge redundant boundaries and discard their stale braking warnings.
    // Preserve any lower permanent restriction introduced in a later chart.
    std::vector<data::SpeedBand> out;
    for(auto band:train.speedBands){
        band.limitMps=std::min(band.limitMps,cap/3.6);
        if(!out.empty() && band.startM==out.back().endM && band.limitMps==out.back().limitMps)
            out.back().endM=band.endM;
        else out.push_back(band);
    }
    train.speedBands.swap(out);
}
// Preserve historical service indices and save digests for the original timetable.
inline bool appendTrials(data::ScenarioBundle& bundle,bool oldKeiyo=false){
    if(bundle.services.size()!=Last)return false;
    for(const auto& c:Pilots)if(!appendPath(bundle,c))return false;
    for(const auto& w:Trials){
        const auto& c=*get(w.route);
        data::Service t;
        t.formationId=std::string("f_")+specFor(w.model,false).code;
        t.id=w.id;t.pathId=std::string("p_b3_")+c.key;
        t.serviceClass=std::string(revisedRegional(w.route)?"regional_":"mixed_trial_")+c.key;
        t.era="fictional_mixed_era";t.seed=4272001+int(bundle.services.size());
        const bool localTokyo=(w.route==Route::PilotZ8 || w.route==Route::PilotZ9) &&
                              w.model==stock(data::TrainSeries::SeriesE231_Musashino);
        int depart=60*w.minute;
        for(int i=0;i<c.count;++i){
            const auto& s=c.stops[i];
            if(localTokyo){
                // All physical stations, including those the historical rapid passed.
                const int arrive=depart+(i?int((s.m-c.stops[i-1].m)/15.)+35:0);
                depart=arrive+(i && i+1<c.count?25:0);
                t.calls.push_back({i,s.id,arrive,depart});
            }else if(s.arrive>=0)t.calls.push_back({i,s.id,60*w.minute+s.arrive,60*w.minute+s.depart});
        }
        installBands(c,t);
        if(coastRoute(c.route))installCoastCap(t,Drivers[w.model].series);
        bundle.services.push_back(std::move(t));
    }
    return bundle.services.size()==LastTrial && (oldKeiyo || honda::install(bundle));
}
} // namespace ot::game::expansion
