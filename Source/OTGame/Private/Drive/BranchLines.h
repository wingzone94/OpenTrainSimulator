#pragma once
#include <string_view>
#include <cstdint>
#include <iterator>

namespace ot::game::expansion {
// Kilometres are station-to-station commercial distances. The line is
// continuous across published-company boundaries. No timetable codes on signs.
enum class Route:uint8_t { None, Gotemba, Negishi, Uno, Abiko, Airport,
    Takasaki, Usui, Shinano, Myoko, Shinetsu,
    EbinaOgawa, ShonanOgawa, EbinaKawagoe, ShonanKawagoe, UnoUp, AsamaUp,
    TokaidoEast, TokaidoShizuoka, TokaidoNagoya, TokaidoKansai, SanyoHimeji, SanyoOkayama, SanyoHiroshima,
    SagamiLine, TsurumiMain, TsurumiSea,
    KoseiLine, YamatojiLine, JohokuLine,
    FreightFujisawa,
    // In the order of CityParts, CityShapes.inl.
    KeihinTohoku, KeihinRefresh, YamanoteOuter, YamanoteInner, YamanoteRefresh, YokohamaLine,
    ChuoRapid, ChuoExpress, ChuoEast, ChuoKofu, ShinonoiLine, ChuoWest, ChuoKiso, OmeLine, OkutamaLine,
    ChuoLocal, TozaiThrough, NambuBranch, ToyoThrough, SagamiHachioji, KeihinNorth, OgakiUp,
    OdakyuDown, OdakyuUp, EnoshimaDown, EnoshimaUp, EnoshimaSea, EnoshimaBack, TamaDown, TamaUp,
    ChiyodaJoban, JobanChiyoda, JobanDown, JobanUp,
    ShonanShinjuku, ShonanShinjukuUp, ShonanTokyo, ShonanTokyoUp, ShonanSobuUp,
    ToyokoDown, ToyokoUp, ToyokoOldDown, ToyokoOldUp,
    MeguroDown, MeguroUp,
#include "ThroughEnums.inl"
    ShonanTakasakiOdawara, ShonanOdawaraTakasaki, ShonanUtsunomiyaZushi, ShonanZushiUtsunomiya,
    ShinjukuFujisawa, FujisawaShinjuku,
#include "PilotEnums.inl"
};
inline constexpr bool pilot(Route route){return route>=Route::PilotZ0;}
// Directional changeover spans identify the enclosing station pair. A
// neutral section is not an unwired leg, and has no surveyed offset here.
enum class PilotPower {Unspecified,DC1500,AC20000_60Hz,DC1500_to_AC20000_60Hz,AC20000_60Hz_to_DC1500};
struct PilotLeg {
    Route route;
    int start,end;
    const char* zone;
    bool single,wired;
    const char* section;
    PilotPower supply=PilotPower::Unspecified;
};
inline constexpr bool coastRoute(Route r){return r>=Route::PilotZW && r<=Route::PilotZZ;}
inline constexpr PilotLeg PilotLegs[]={
#include "PilotLegs.inl"
};
inline constexpr const PilotLeg& pilotLeg(Route r,double m){
    int lo=0,hi=int(std::size(PilotLegs));
    while(lo+1<hi){
        const int mid=(lo+hi)/2;
        const auto& leg=PilotLegs[mid];
        if(leg.route<r || (leg.route==r && leg.start<=m))lo=mid;
        else hi=mid;
    }
    return PilotLegs[lo];
}
inline constexpr bool hokuhoku(Route r){return r>=Route::PilotQ0 && r<=Route::PilotQ5;}
inline constexpr bool oito(Route r){return r>=Route::PilotQ6 && r<=Route::PilotQE;}
// The present-day infrastructure owner and the name shown on a historical
// service are different attributes. Preserve the same IDs as REGIONAL_LEGS.
inline constexpr const char* snowOperator(std::string_view section){
    if(section=="ha")return "jr_west";
    if(section=="hb")return "hapi";
    return section=="hh"?"hokuhoku":section=="ob"?"jr_west":section=="hc"?"ir":
        section=="hd"?"ainokaze":section=="he"?"hisui":"jr_east";
}
inline constexpr bool fujisawaRapid(Route r){
    return r==Route::ShinjukuFujisawa || r==Route::FujisawaShinjuku;
}
inline constexpr bool shonanTrialRoute(Route r){
    return r>=Route::ShonanTakasakiOdawara && r<=Route::ShonanZushiUtsunomiya;
}
struct ThroughSegment {
    Route route,source;
    int offset,start,end;
    const char* line;
    constexpr double local(double m)const{return start+(end>start?m-offset:offset-m);}
};
inline constexpr ThroughSegment ThroughSegments[]={
#include "ThroughSegments.inl"
};
inline constexpr bool through(Route r){return (r>=Route::TokyoOtsuki && r<=Route::TamaShinjuku) || fujisawaRapid(r);}
inline constexpr const ThroughSegment* segment(Route r,double m){
    const ThroughSegment* found=nullptr;
    for(const auto& s:ThroughSegments)if(s.route==r && (!found || m>=s.offset))found=&s;
    return found;
}
inline constexpr int ThroughBoards[][80]={
#include "ThroughBoards.inl"
};
struct Stop {const char* id;const char* name;int m,arrive,depart;};
struct Band {int m,kmh;};
// MLIT line profile, from Narita towards the airport. GSI places
// the start of the single-track alignment near km 31.3 from Chiba.
inline constexpr double TsuchiyaM=29200.+2100.;
// Five workings share one surveyed chain from Ueno to Naoetsu.
struct Chain {int metre,station;};
inline constexpr bool shinetsu(Route r){return r>=Route::Takasaki && r<=Route::Shinetsu;}
// Sotetsu through lines, by way of Hazawa to Tokyu and Tobu or to JR.
inline constexpr bool sotokyu(Route r){return r>=Route::EbinaOgawa && r<=Route::ShonanKawagoe;}
inline constexpr bool sotokyuJr(Route r){return r==Route::EbinaKawagoe || r==Route::ShonanKawagoe;}
#include "SotokyuTrack.inl"
// Tokyo to Shimonoseki, one surveyed chain in seven corridors.
#include "TokaidoTrack.inl"
#include "LocalShapes.inl"
#include "KoseiShapes.inl"
#include "JohokuShapes.inl"
#include "FujisawaShapes.inl"
#include "CityShapes.inl"
// Tokyo's suburban railways, the Chuo and Shinonoi lines, and Maibara to Ogaki.
inline constexpr bool city(Route r){return (r>=Route::KeihinTohoku && r<=Route::TamaShinjuku) || fujisawaRapid(r);}
inline constexpr int cityIndex(Route r){
    // Preserve the four Shonan route numbers outside CityParts.
    const int gap=int(Route::ShinjukuFujisawa)-int(Route::TamaShinjuku)-1;
    return int(r)-int(Route::KeihinTohoku)-(fujisawaRapid(r)?gap:0);
}
inline constexpr const CityPart& cityPart(Route r){return CityParts[cityIndex(r)];}
static_assert(cityIndex(Route::FujisawaShinjuku)+1==int(std::size(CityParts)),"city corridors in order");
inline constexpr bool citySingle(Route r,double m){
    if(city(r))for(const auto& s:CitySingles)if(s.part==cityIndex(r) && m>=s.from && m<=s.to)return true;
    return false;
}
// Omiya to Ofuna by the Keihin-Tohoku and Negishi lines, both ways.
inline constexpr bool keihin(Route r){return r==Route::KeihinTohoku || r==Route::KeihinRefresh || r==Route::KeihinNorth;}
inline constexpr bool odakyu(Route r){return r>=Route::OdakyuDown && r<=Route::TamaUp;}
// Shibuya to Motomachi-Chukagai by the Toyoko and Minatomirai lines.
inline constexpr bool toyoko(Route r){return r>=Route::ToyokoDown && r<=Route::ToyokoOldUp;}
// By way of Takashimacho to Sakuragicho, closed after 30 January 2004.
inline constexpr bool toyokoOld(Route r){return r==Route::ToyokoOldDown || r==Route::ToyokoOldUp;}
// Meguro to Hiyoshi, on the inner pair from Den-en-chofu.
inline constexpr bool meguro(Route r){return r==Route::MeguroDown || r==Route::MeguroUp;}
inline constexpr bool chiyoda(Route r){return r==Route::ChiyodaJoban || r==Route::JobanChiyoda;}
// Shonan limited expresses and the Shonan Liners before them.
inline constexpr bool shonanLine(Route r){return r>=Route::ShonanShinjuku && r<=Route::ShonanSobuUp;}
inline constexpr bool yamanote(Route r){return r>=Route::YamanoteOuter && r<=Route::YamanoteRefresh;}
inline constexpr bool tsurumi(Route r){return r==Route::TsurumiMain || r==Route::TsurumiSea;}
// Kyoto to Omi-Shiotsu along Lake Biwa, and Nara to JR-Namba.
inline constexpr bool kosei(Route r){return r==Route::KoseiLine || r==Route::YamatojiLine;}
// Kachigawa to Biwajima on its own viaduct, without overhead wires.
inline constexpr bool johoku(Route r){return r==Route::JohokuLine;}
// Shinjuku to Fujisawa by the freight line, when Sotetsu cannot be entered.
inline constexpr bool freight(Route r){return r==Route::FreightFujisawa;}
// Trains of the through service carry their own bodies on these routes.
inline constexpr bool visiting(Route r){return sotokyu(r) || freight(r) || toyoko(r) || meguro(r);}
inline constexpr bool local(Route r){return r==Route::SagamiLine || tsurumi(r) || kosei(r) || johoku(r) || freight(r);}
// Double track of the Tsurumi line ends at Hama-Kawasaki and at Shin-Shibaura.
inline constexpr int tsurumiSingle(Route r){return r==Route::TsurumiMain?5300:3900;}
inline constexpr bool tokaido(Route r){return r>=Route::TokaidoEast && r<=Route::SanyoHiroshima;}
// Lines drawn with the railways beside them. The Tokaido Line out of Tokyo,
// the Saikyo Line and the freight line to Fujisawa have the last rows of the tables in CityShapes.inl.
inline constexpr bool laned(Route r){return city(r) || r==Route::TokaidoEast || r==Route::EbinaKawagoe ||
    r==Route::ShonanKawagoe || r==Route::FreightFujisawa;}
inline constexpr int laneIndex(Route r){return city(r)?cityIndex(r)+(through(r)?4:0):cityIndex(Route::TokyoOtsuki)+
    (r==Route::EbinaKawagoe?1:r==Route::ShonanKawagoe?2:r==Route::FreightFujisawa?3:0);}
static_assert(std::size(CityLaneStops)==std::size(CityParts)+4,"neighbours in order");
inline constexpr int tokaidoPart(Route r){return int(r)-int(Route::TokaidoEast);}
inline constexpr int sotokyuSingle(Route r){
    return r==Route::EbinaOgawa?Single_eo:r==Route::ShonanOgawa?Single_yo:r==Route::EbinaKawagoe?Single_ek:Single_yk;
}
inline constexpr Chain chain(Route r){
    if(tokaido(r))return Chain{TokaidoMetre[tokaidoPart(r)],TokaidoFirst[tokaidoPart(r)]};
    return r==Route::Usui?Chain{101400,23}:r==Route::Shinano?Chain{142800,31}:r==Route::Myoko?Chain{217200,53}:Chain{0,0};
}
// The up Asama runs the same chain backwards, from Karuizawa to Ueno.
inline constexpr double AsamaLength=142800.;
inline constexpr bool shinetsuLine(Route r){return shinetsu(r) || r==Route::AsamaUp;}
inline constexpr double fromUeno(Route r,double m){return r==Route::AsamaUp?AsamaLength-m:m+chain(r).metre;}
// Place of a stop in the table from Ueno to Naoetsu.
inline constexpr int uenoStation(Route r,int i){return r==Route::AsamaUp?31-i:chain(r).station+i;}
// Kita-Nagano to Kurohime and everything beyond Myoko-Kogen is single.
inline constexpr bool shinetsuSingle(double m){return (m>221100. && m<246300.) || m>254500.;}
// Bank engines stand on the Yokokawa end of every train on Usui Pass: behind
// a down train, ahead of an up train. Up engines leave during the stop at the foot.
inline constexpr bool banked(Route r,double m){
    return (r==Route::Usui || r==Route::Shinetsu) && m+chain(r).metre>131099. && m+chain(r).metre<142801.;
}
inline constexpr double BankerPitch=18.44;
struct LeadEngines {
    bool here=false;   // still in sight
    bool coupled=false; // the driver sits in the first of them
    double ahead=0.;   // gap that has opened after uncoupling
};
// standing: seconds since the stop, or below zero while running.
inline LeadEngines leadEngines(Route r,double m,size_t call,double standing) {
    constexpr double Foot=11700.,Release=45.,Accel=.28,Top=6.9,Clear=520.;
    if(r!=Route::AsamaUp || m>Foot+30.)return {};
    if(m<Foot-30. || (call==0 && standing<Release))return {true,true,0.};
    const double t=standing-Release;
    if(t<0.)return {standing>=0.,standing>=0.,0.};
    const double ramp=Top/Accel,gone=t<ramp?.5*Accel*t*t:.5*Top*ramp+Top*(t-ramp);
    return {gone<Clear,false,gone};
}
// Uno -> Okayama uses the surveyed line of the other direction, turned round.
inline constexpr double UnoLength=32800.;
inline constexpr bool uno(Route r){return r==Route::Uno || r==Route::UnoUp;}
// Metres from Okayama on either direction of the Uno line.
inline constexpr double fromOkayama(Route r,double m){return r==Route::UnoUp?UnoLength-m:m;}
struct Corridor {
    Route route;
    const char* key;
    const char* name;
    const char* operatorId;
    const Stop* stops;
    int count;
    const Band* limits;
    int bands;
    int length()const{return stops[count-1].m;}
    int offset()const{return route==Route::Airport?60000:0;}
    bool single(double m)const{
        if(pilot(route))return pilotLeg(route,m<0.?0.:m).single;
        return route==Route::Gotemba || route==Route::Abiko || route==Route::SagamiLine ||
               (tsurumi(route) && m>tsurumiSingle(route)) || citySingle(route,m) ||
               (uno(route) && (fromOkayama(route,m)<10800. || fromOkayama(route,m)>13200.)) ||
               (route==Route::Airport && m>=TsuchiyaM) ||
               (shinetsu(route) && shinetsuSingle(m+chain(route).metre)) ||
               (sotokyu(route) && m>sotokyuSingle(route));
    }
};
// Seconds between advertised minutes and all intermediate speed changes
// are trial values for this simulation. See docs/Beta3Timetables.md.
inline constexpr Stop GotembaStops[]={
    {"gt_kozu","国府津",0,0,0},
    {"gt_shimosoga","下曽我",3800,300,360},
    {"gt_kamioi","上大井",6500,600,660},
    {"gt_sagamikaneko","相模金子",8300,780,800},
    {"gt_matsuda","松田",10200,960,1020},
    {"gt_higashiyamakita","東山北",13100,1200,1260},
    {"gt_yamakita","山北",15900,1440,1560},
    {"gt_yaga","谷峨",20000,1800,1820},
    {"gt_surugaoyama","駿河小山",24600,2160,2180},
    {"gt_ashigara","足柄",28900,2460,2520},
    {"gt_gotemba","御殿場",35500,2940,3240},
    {"gt_minamigotemba","南御殿場",38200,3420,3480},
    {"gt_fujioka","富士岡",40600,3660,3900},
    {"gt_iwanami","岩波",45300,4140,4200},
    {"gt_susono","裾野",50700,4500,4620},
    {"gt_nagaizuminameri","長泉なめり",53500,4800,4820},
    {"gt_shimotogari","下土狩",55600,4980,5000},
    {"gt_ooka","大岡",57800,5160,5220},
    {"gt_numazu","沼津",60200,5460,5460},
};
inline constexpr Band GotembaLimits[]={
    {0,45},{430,85},{2800,70},{3640,50},{4030,85},{5980,65},{6810,85},
    {9100,65},{9990,45},{10430,80},{14200,90},{15530,55},{16170,80},{17600,70},
    {19500,60},{20290,75},{22550,70},{24410,55},{24920,80},{28150,70},{29400,85},
    {33800,80},{35000,55},{35850,90},{39000,95},{42400,85},{45500,95},{48600,85},
    {50100,70},{51000,90},{54800,70},{55700,80},{57800,85},{59000,65},{59700,45},
};
inline constexpr Stop NegishiStops[]={
    {"ng_ofuna","大船",0,0,0},
    {"ng_hongodai","本郷台",3600,215,240},
    {"ng_konandai","港南台",6100,395,420},
    {"ng_yokodai","洋光台",8000,515,540},
    {"ng_shinsugita","新杉田",11000,755,780},
    {"ng_isogo","磯子",12600,935,960},
    {"ng_negishi","根岸",15000,1115,1140},
    {"ng_yamate","山手",17100,1235,1260},
    {"ng_ishikawacho","石川町",18300,1355,1380},
    {"ng_kannai","関内",19100,1475,1500},
    {"ng_sakuragicho","桜木町",20100,1655,1680},
    {"ng_yokohama","横浜",22100,1860,1860},
};
inline constexpr Band NegishiLimits[]={
    {0,55},{420,85},{1850,95},{3350,75},{3870,90},{6400,95},{7750,80},
    {8310,90},{9750,80},{10700,75},{11300,85},{12400,65},{13100,85},{14650,70},
    {15400,80},{16700,75},{18150,65},{19200,60},{19950,70},{20400,80},{21450,60},
    {21830,45},
};
inline constexpr Stop UnoStops[]={
    {"un_okayama","岡山",0,0,0},
    {"un_omoto","大元",2500,240,260},
    {"un_bizennishiichi","備前西市",4500,420,480},
    {"un_senoo","妹尾",8300,720,740},
    {"un_bitchumishima","備中箕島",10200,840,900},
    {"un_hayashima","早島",11900,1020,1040},
    {"un_kuguhara","久々原",13200,1140,1200},
    {"un_chayamachi","茶屋町",14900,1320,1560},
    {"un_hikosaki","彦崎",18100,1800,1820},
    {"un_bizenkataoka","備前片岡",20900,1980,2040},
    {"un_hazakawa","迫川",22800,2160,2400},
    {"un_tsuneyama","常山",24100,2520,2580},
    {"un_hachihama","八浜",26600,2700,2760},
    {"un_bizentai","備前田井",30300,3000,3180},
    {"un_uno","宇野",32800,3420,3420},
};
inline constexpr Band UnoLimits[]={
    {0,35},{390,65},{1050,85},{2750,95},{4200,75},{4780,95},{6700,100},
    {7930,80},{8730,95},{10700,100},{12850,90},{14250,65},{14600,45},{15200,65},
    {16550,80},{17840,55},{18360,85},{20600,60},{21200,80},{22600,50},{23100,70},
    {24300,75},{26000,60},{26850,85},{28600,70},{30100,55},{30500,70},{31950,45},
    {32500,25},
};
#include "UnoUpStops.inl"
inline constexpr Stop AbikoStops[]={
    {"ab_abiko","我孫子",0,0,0},
    {"ab_higashiabiko","東我孫子",3400,240,260},
    {"ab_kohoku","湖北",6300,420,480},
    {"ab_araki","新木",8900,660,720},
    {"ab_fusa","布佐",12100,900,920},
    {"ab_kioroshi","木下",14000,1080,1140},
    {"ab_kobayashi","小林",18300,1380,1620},
    {"ab_ajiki","安食",23200,1920,2100},
    {"ab_shimousamanzaki","下総松崎",27800,2400,2460},
    {"ab_narita","成田",32900,2820,2820},
};
inline constexpr Band AbikoLimits[]={
    {0,45},{510,70},{1560,85},{3280,55},{3700,85},{6070,65},{6700,85},
    {8580,65},{9290,85},{11800,55},{12410,80},{13740,65},{14380,85},{18100,55},
    {18700,85},{22900,45},{23290,35},{23580,85},{27430,65},{28160,85},{31900,65},
    {32490,45},
};
inline constexpr Stop AirportStops[]={
    {"chiba","千葉",0,0,0},
    {"na_higashichiba","東千葉",900,-1,-1},
    {"na_tsuga","都賀",4200,240,300},
    {"na_yotsukaido","四街道",7700,480,540},
    {"na_monoi","物井",11900,780,800},
    {"sakura","佐倉",16100,1020,1380},
    {"na_shisui","酒々井",22500,1740,1800},
    {"narita","成田",29200,2220,2340},
    {"na_terminal2","空港第２ビル",39000,3120,3180},
    {"narita_airport","成田空港",40000,3300,3300},
};
inline constexpr Band AirportLimits[]={
    {0,55},{520,85},{1500,100},{3600,85},{4600,105},{7350,85},{7900,105},
    {11300,95},{12200,110},{15300,80},{15920,55},{16500,85},{18200,100},{21900,80},
    {22900,100},{25700,95},{27800,75},{28700,55},{29500,65},{30700,90},{32700,100},
    {36600,85},{38300,65},{38840,45},{39300,55},{39750,30},
};
#include "ShinetsuStops.inl"
#include "SotokyuStops.inl"
#include "TokaidoStops.inl"
#include "LocalStops.inl"
#include "KoseiStops.inl"
#include "JohokuStops.inl"
#include "FujisawaStops.inl"
#include "ExpressStops.inl"
#include "CityStops.inl"
#include "ThroughStops.inl"
#include "ShonanStops.inl"
#include "OgakiStops.inl"
// One name at a time for the Joetsu side: the Takasaki line up to Takasaki,
// then the Shin'etsu line, with the company of today beyond Karuizawa.
inline constexpr double stopAt(const Stop* stops,int count,std::string_view id){
    for(int i=0;i<count;++i)if(std::string_view(stops[i].id)==id)return stops[i].m;
    return -1.;
}
inline constexpr double MyokoKogenM=stopAt(ShinetsuStops,int(std::size(ShinetsuStops)),"se_myokokogen");
#include "AsamaUpStops.inl"
static_assert(AsamaUpStops[31].m==int(AsamaLength) && std::size(AsamaUpStops)==32,"up Asama stops");
static_assert(MyokoKogenM>chain(Route::Myoko).metre,"company border");
inline constexpr double KyotoM=stopAt(TokaidoKansaiStops,int(std::size(TokaidoKansaiStops)),"tm_kyoto");
inline constexpr double OsakaM=stopAt(TokaidoKansaiStops,int(std::size(TokaidoKansaiStops)),"tm_osaka");
static_assert(KyotoM>0. && OsakaM>KyotoM,"Kansai line names");
inline constexpr const char* lineAt(Route r,double m){
    if(r==Route::YamatojiLine)return "大和路線（関西本線）";
    if(pilot(r)){
        const std::string_view section=pilotLeg(r,m<0.?0.:m).section;
        if(section=="ke" || section=="ks" || section=="kw")return "京葉線";
        if(section=="sb")return "外房線";
        if(section=="tg")return "東金線";
        if(section=="mu" || section=="ku" || section=="mb")return "武蔵野線";
        if(section=="mc")return "中央本線";
        if(section=="my")return "東北本線";
        if(hokuhoku(r)){
            if(section=="ya")return "上越線";
            if(section=="hh")return "ほくほく線";
            if(section=="yn")return "信越本線";
            if(section=="hc" || section=="hd" || section=="he")return "旧北陸本線";
        }
        if(oito(r))return "大糸線";
        if(section=="kc")return "大和路線（関西本線）";
        if(section=="ka" || section=="kb")return "関西本線";
        return nullptr;
    }
    if(r==Route::EbinaOgawa || r==Route::ShonanOgawa){
        // Both timetables use the same alignment from Futamata-gawa.
        const double at=m+(r==Route::ShonanOgawa?2800.:0.);
        constexpr int n=int(std::size(EbinaOgawaStops));
        if(at<stopAt(EbinaOgawaStops,n,"sk_shinyokohama"))return "相鉄・東急直通線";
        if(at<stopAt(EbinaOgawaStops,n,"sk_hiyoshi"))return "東急新横浜線";
        if(at<stopAt(EbinaOgawaStops,n,"sk_shibuya"))return "東急東横線";
        if(at<stopAt(EbinaOgawaStops,n,"sk_wakoshi"))return "東京メトロ副都心線";
        return "東武東上線";
    }
    if(shonanTrialRoute(r))return "湘南新宿ライン";
    if(r==Route::TokaidoKansai)return m<KyotoM?"琵琶湖線（東海道線）":m<OsakaM?"JR京都線（東海道線）":"JR神戸線（東海道線）";
    if(through(r))if(const auto* part=segment(r,m)){
        const auto* detail=lineAt(part->source,part->local(m));
        return detail?detail:part->line;
    }
    // Trains that run on from one railway into the next.
    if(r==Route::SagamiHachioji)return m<33300.?"相模線":"横浜線";
    if(r==Route::TozaiThrough)return m<9400.?"中央線（各駅停車）":m<40200.?"東西線":"総武線（各駅停車）";
    if(r==Route::ToyoThrough)return m<9400.?"中央線（各駅停車）":m<40200.?"東西線":"東葉高速線";
    if(r==Route::ChiyodaJoban)return m<21900.?"千代田線":"常磐線（各駅停車）";
    if(r==Route::JobanChiyoda)return m<29700.?"常磐線（各駅停車）":"千代田線";
    if(r==Route::ShonanShinjuku)return m<8600.?"山手貨物線":m<17900.?"横須賀線":m<55500.?"東海道貨物線":"東海道線";
    if(r==Route::ShonanShinjukuUp)return m<32800.?"東海道線":m<70400.?"東海道貨物線":m<79700.?"横須賀線":"山手貨物線";
    if(r==Route::ShonanSobuUp)return m<32800.?"東海道線":m<70400.?"東海道貨物線":"横須賀線";
    return shinetsuLine(r)?(fromUeno(r,m)<chain(Route::Usui).metre?"高崎線":"信越本線"):nullptr;
}
inline constexpr const char* operatorAt(Route r,double m){
    const double g=m+chain(r).metre;
    return !shinetsu(r) || g<chain(Route::Shinano).metre?"":g<chain(Route::Myoko).metre?"しなの鉄道線":g<MyokoKogenM?"北しなの線":"えちごトキめき鉄道線";
}
inline constexpr Corridor Corridors[]={
    {Route::Gotemba,"gt","御殿場線","jr_central",GotembaStops,int(std::size(GotembaStops)),GotembaLimits,int(std::size(GotembaLimits))},
    {Route::Negishi,"ng","根岸線","jr_east",NegishiStops,int(std::size(NegishiStops)),NegishiLimits,int(std::size(NegishiLimits))},
    {Route::Uno,"un","宇野みなと線","jr_west",UnoStops,int(std::size(UnoStops)),UnoLimits,int(std::size(UnoLimits))},
    {Route::Abiko,"ab","成田線","jr_east",AbikoStops,int(std::size(AbikoStops)),AbikoLimits,int(std::size(AbikoLimits))},
    {Route::Airport,"na","総武快速線・成田線","jr_east",AirportStops,int(std::size(AirportStops)),AirportLimits,int(std::size(AirportLimits))},
#include "ShinetsuCorridors.inl"
#include "SotokyuCorridors.inl"
#include "TokaidoCorridors.inl"
#include "LocalCorridors.inl"
#include "KoseiCorridors.inl"
#include "JohokuCorridors.inl"
#include "FujisawaCorridors.inl"
#include "CityCorridors.inl"
#include "ThroughCorridors.inl"
#include "ShonanCorridors.inl"
    {Route::UnoUp,"uo","宇野みなと線","jr_west",UnoUpStops,int(std::size(UnoUpStops)),UnoUpLimits,int(std::size(UnoUpLimits))},
    {Route::AsamaUp,"sd","信越本線","jr_east",AsamaUpStops,int(std::size(AsamaUpStops)),AsamaUpLimits,int(std::size(AsamaUpLimits))},
};
#include "PilotStops.inl"
inline constexpr Band PilotLimits[]={{0,85}};
#include "PilotSnowLimits.inl"
#include "PilotCoastLimits.inl"
inline constexpr Corridor Pilots[]={
#include "PilotCorridors.inl"
};
inline const Corridor* get(Route r){
    if(pilot(r))return &Pilots[int(r)-int(Route::PilotZ0)];
    for(const auto& item:Corridors)if(item.route==r)return &item;
    return nullptr;
}
inline const Corridor* pathInfo(std::string_view id) {
    if(id.size()==7 && id.substr(0,5)=="p_b3_"){
        for(const auto& c:Pilots)if(id.substr(5)==c.key)return &c;
        for(const auto& c:Corridors)if(id.substr(5)==c.key)return &c;
    }
    return nullptr;
}
inline const Corridor* serviceInfo(std::string_view id) {
    if(id.size()>10 && id.substr(0,7)=="svc_b3_" && id[9]=='_'){
        for(const auto& c:Pilots)if(id.substr(7,2)==c.key)return &c;
        for(const auto& c:Corridors)if(id.substr(7,2)==c.key)return &c;
    }
    return nullptr;
}
// Business districts beside the Tokaido, Sanyo and Yamatoji lines: offices and
// tall blocks whatever the map calls the plot next to the fence.
inline bool downtown(Route r,double m){
    if(shonanTrialRoute(r)){
        const bool western=r==Route::ShonanTakasakiOdawara || r==Route::ShonanOdawaraTakasaki;
        const bool north=r==Route::ShonanOdawaraTakasaki || r==Route::ShonanZushiUtsunomiya;
        const double km=((north?get(r)->length()-m:m)-(western?74700.:82500.))*.001;
        return (km> -1.4 && km<1.8) || (km>4.9 && km<7.1) || (km>20. && km<38.) ||
               (km>44. && km<46.5) || (km>58. && km<62.);
    }
    if(through(r))if(const auto* part=segment(r,m))return downtown(part->source,part->local(m));
    if(r==Route::YamatojiLine)return m>34800. && m<39300.;
    if(city(r)){
        const auto& part=cityPart(r);
        const std::string_view chainKey=part.chain;
        const double g=part.metre+(part.turned?part.length-m:m);
        if(chainKey=="mo")return true;
        if(chainKey=="kt")return m<1200. || (m>11500. && m<34500.) || (m>47000. && m<49500.) || m>57800.;
        if(chainKey=="cc")return g<15500. || (g>46400. && g<48000.) || (g>133200. && g<134800.);
        if(chainKey=="cl")return m>8500. && m<30500.;
        return chainKey=="cw" && m<8000.;
    }
    if(!tokaido(r))return false;
    const double g=m+chain(r).metre;
    constexpr double Cores[][2]={{0.,10400.},{17200.,19300.},{26400.,30400.},{179400.,181100.},{256300.,257900.},{363400.,368200.},
        {395500.,397100.},{512300.,514900.},{551500.,560200.},{585000.,590600.},{643300.,645100.},{731700.,734300.},{892700.,896000.}};
    for(const auto& c:Cores)if(g>=c[0] && g<=c[1])return true;
    return false;
}
} // namespace ot::game::expansion
