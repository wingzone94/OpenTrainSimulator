#pragma once
#include "Data/OTDataTypes.h"
#include <algorithm>
#include <string>
#include <string_view>

namespace ot::game::expansion {
// Estimated traction, weight and vehicle pitch for mixed-era trial services.
// The actual guard/physics clock, drag curve and brake tables stay unchanged.
struct Train {
    data::TrainSeries series;
    const char* code;
    const char* name;
    int cars;
    double kg,accel,pitch;
    int doors;
    const char* mesh;
    int pantographs;
};
inline constexpr Train Drivers[]={
    {data::TrainSeries::Series313_3000,"313_3000","313系3000番台",2,36600.,0.74,20.,3,"G313",1},
    {data::TrainSeries::Series211_5000,"211_5000","211系5000番台",3,34100.,0.63,20.,3,"G211",2},
    {data::TrainSeries::Series315_3000,"315_3000","315系3000番台",4,35700.,0.75,20.,3,"G315",2},
    {data::TrainSeries::SeriesE233_1000,"e233_1000","E233系1000番台",10,32400.,0.9,20.,4,"N233",274},
    {data::TrainSeries::SeriesE233_6000,"e233_6000","E233系6000番台",8,32700.,0.84,20.,4,"Y233",68},
    {data::TrainSeries::Series205_Yokohama,"205_yokohama","205系 横浜線",8,34100.,0.71,20.,4,"Y205",18},
    {data::TrainSeries::Series113_Okayama,"113_okayama","113系 B編成",4,39000.,0.59,20.,3,"U113",2},
    {data::TrainSeries::Series223_0,"223_0","223系0番台",2,36800.,0.74,20.,3,"U223",1},
    {data::TrainSeries::Series227_500_L,"227_500_l","227系 Urara L編成",3,36200.,0.77,20.,3,"U227",1},
    {data::TrainSeries::SeriesE131_0,"e131_0","E131系0番台",2,34000.,0.82,20.,4,"A131",1},
    {data::TrainSeries::Series115_Okayama,"115_okayama","115系 D編成",3,39100.,0.60,20.,3,"U115",2},
    {data::TrainSeries::Series115_Shinano,"115_shinano","115系 しなの鉄道色",3,39100.,0.60,20.,3,"K115",2},
    {data::TrainSeries::Series115_Nagano,"115_nagano","115系 長野色",3,39100.,0.60,20.,3,"N115",2},
    {data::TrainSeries::Series115_Shonan,"115_shonan","115系 湘南色",6,39100.,0.60,20.,3,"S115",18},
    {data::TrainSeries::SeriesSR1,"sr1","SR1系200番台",2,35900.,0.78,20.,3,"KSR1",1},
    {data::TrainSeries::SeriesET127,"et127","ET127系",2,33100.,0.72,20.,3,"E127",1},
    {data::TrainSeries::Series189,"189","189系 あさま色",9,40200.,0.58,20.,2,"L189",82},
    {data::TrainSeries::Series113_Shonan,"113_shonan","113系 湘南色",11,39000.,0.59,20.,3,"T113",292},
    {data::TrainSeries::Series185,"185","185系 踊り子",10,40500.,0.60,20.,2,"E185",292},
    {data::TrainSeries::SeriesE257_2000,"e257_2000","E257系2000番台 踊り子",9,35200.,0.66,20.,2,"E257T",196},
    {data::TrainSeries::Series211_3000,"211_3000","211系 湘南帯",10,33800.,0.63,20.,3,"T211",132},
    {data::TrainSeries::Series215,"215","215系",10,38600.,0.60,20.,2,"E215",258},
    {data::TrainSeries::Series311,"311","311系",4,35400.,0.68,20.,3,"C311",4},
    {data::TrainSeries::Series313_5000,"313_5000","313系5000番台",6,36300.,0.74,20.,3,"C313",20},
    {data::TrainSeries::Series113_Kansai,"113_kansai","113系 JR西日本更新色",8,39000.,0.59,20.,3,"W113",36},
    {data::TrainSeries::Series207,"207","207系1000番台",7,34100.,0.76,20.,4,"W207",18},
    {data::TrainSeries::Series221,"221","221系",8,34600.,0.66,20.,3,"W221",34},
    {data::TrainSeries::Series223_2000,"223_2000","223系2000番台",8,35600.,0.78,20.,3,"W223",34},
    {data::TrainSeries::Series225_0,"225_0","225系0番台",8,36400.,0.78,20.,3,"W225",34},
    {data::TrainSeries::Series321,"321","321系",7,35700.,0.78,20.,4,"W321",82},
    {data::TrainSeries::SeriesE231_1000,"e231_1000","E231系1000番台",5,32100.,0.70,20.,4,"K231",10},
    {data::TrainSeries::SeriesE233_3000,"e233_3000","E233系3000番台",5,33100.,0.80,20.,4,"K233",10},
    {data::TrainSeries::SeriesE131_500,"e131_500","E131系500番台 相模線",4,33700.,0.82,20.,4,"M131",2},
    {data::TrainSeries::SeriesE131_1000,"e131_1000","E131系1000番台 鶴見線",3,33700.,0.82,20.,4,"B131",2},
    {data::TrainSeries::Series373,"373","373系 東海",3,38000.,0.7,20.,2,"C373",2},
    {data::TrainSeries::Series383,"383","383系 しなの",6,37000.,0.72,20.,2,"C383",10},
    {data::TrainSeries::SeriesHC85,"hc85","HC85系 ひだ",4,45000.,0.6,20.,1,"C85",0},
    {data::TrainSeries::SeriesHOT7000,"hot7000","HOT7000系 スーパーはくと",5,42000.,0.58,20.,1,"H7000",0},
    {data::TrainSeries::Series285,"285","285系 サンライズエクスプレス",7,48000.,0.62,21.30,1,"W285",20},
    // One car with a cab at both ends, the only diesel railcar driven alone.
    {data::TrainSeries::SeriesKiHa11_300,"kiha11_300","キハ11形300番台 城北線",1,31000.,0.52,18.,2,"D11",0},
    // Collectors on cars 3 and 9, and on 3, 7 and 9, of the real sets. The
    // double-deck cars 4 and 5 have bodies of their own, see CarLayout.h.
    {data::TrainSeries::SeriesE231_1000_Ten,"e231_1000_ten","E231系1000番台",10,32100.,0.70,20.,4,"K231",130},
    {data::TrainSeries::SeriesE233_3000_Ten,"e233_3000_ten","E233系3000番台",10,33100.,0.80,20.,4,"K233",138},
    // Asked for on 28 December 2026. Weights and rates are estimates like the rest.
    {data::TrainSeries::Series209_Keihin,"209_keihin","209系 京浜東北線",10,24500.,0.70,20.,4,"P209",132},
    {data::TrainSeries::Series209_500_Keihin,"209_500_keihin","209系500番台 京浜東北線",10,25600.,0.70,20.,4,"K2095",132},
    {data::TrainSeries::Series209_500,"209_500","209系500番台",10,25600.,0.70,20.,4,"S2095",132},
    {data::TrainSeries::Series205_Yamanote,"205_yamanote","205系 山手線",11,30300.,0.70,20.,4,"M205",292},
    {data::TrainSeries::SeriesE231_500,"e231_500","E231系500番台",11,28600.,0.84,20.,4,"M231",292},
    {data::TrainSeries::SeriesE235_0,"e235_0","E235系0番台",11,28700.,0.84,20.,4,"M235",292},
    {data::TrainSeries::Series201,"201","201系",10,37200.,0.64,20.,4,"C201",146},
    {data::TrainSeries::SeriesE233_0,"e233_0","E233系0番台",10,31400.,0.84,20.,4,"C233",146},
    {data::TrainSeries::SeriesE233_0_Four,"e233_0_four","E233系0番台",4,33000.,0.84,20.,4,"C233",2},
    {data::TrainSeries::SeriesE257_0,"e257_0","E257系0番台 あずさ",9,35200.,0.66,20.,2,"C257",196},
    {data::TrainSeries::SeriesE353,"e353","E353系 あずさ",9,38200.,0.66,20.,2,"C353",292},
    {data::TrainSeries::SeriesE231_0,"e231_0","E231系0番台",10,28500.,0.70,20.,4,"S231",18},
    {data::TrainSeries::SeriesE231_900,"e231_900","E231系900番台",10,28000.,0.70,20.,4,"S2319",132},
    {data::TrainSeries::SeriesE235_Sobu,"e235_sobu","E235系0番台 中央・総武線",10,28700.,0.84,20.,4,"S235",146},
    // Eastbound Tozai services lead with real car 1 (unitNumber 10).
    // Cars 2/5/8 are therefore bits 8/5/2. P05 follows 05-143F.
    // The refurbished 07-106F has collectors on cars 2/4/7/9.
    {data::TrainSeries::SeriesE231_800,"e231_800","E231系800番台",10,28500.,0.76,20.,4,"T231",292},
    {data::TrainSeries::Metro05,"metro05","東京メトロ05系",10,28600.,0.80,20.,4,"P05",292},
    {data::TrainSeries::Metro07,"metro07","東京メトロ07系",10,28200.,0.80,20.,4,"P07",330},
    {data::TrainSeries::Metro15000,"metro15000","東京メトロ15000系",10,29900.,0.80,20.,4,"P15",292},
    {data::TrainSeries::Toyo2000,"toyo2000","東葉高速2000系",10,28400.,0.80,20.,4,"P20",292},
    {data::TrainSeries::Series103_Tsurumi,"103_tsurumi","103系 鶴見線",3,34800.,0.56,20.,4,"B103",2},
    {data::TrainSeries::Series205_1100,"205_1100","205系1100番台 鶴見線",3,30800.,0.70,20.,4,"B205",2},
    {data::TrainSeries::Series101_Nambu,"101_nambu","101系 南武支線",2,34600.,0.52,20.,4,"B101",1},
    {data::TrainSeries::Series205_1000,"205_1000","205系1000番台 南武支線",2,32000.,0.70,20.,4,"J205",1},
    {data::TrainSeries::SeriesE127_0,"e127_0","E127系0番台 南武支線",2,33100.,0.72,20.,3,"B127",1},
    {data::TrainSeries::SeriesE131_200,"e131_200","E131系200番台",3,33700.,0.82,20.,4,"N131",2},
    {data::TrainSeries::Series211_Nagano,"211_nagano","211系 長野色",6,33600.,0.63,20.,3,"N211",18},
    // Asked for on 29 December 2026. The E257-2500 runs coupled ahead of a nine-car set.
    {data::TrainSeries::Series183,"183","183系 湘南ライナー",10,40200.,0.58,20.,2,"L183",292},
    {data::TrainSeries::Series251,"251","251系 スーパービュー踊り子",10,41000.,0.60,20.,1,"V251",292},
    {data::TrainSeries::SeriesE257_2500,"e257_2500","E257系2500番台 湘南",5,35600.,0.66,20.,2,"E257U",10},
    {data::TrainSeries::Odakyu4000,"odakyu4000","小田急4000形",10,30500.,0.84,20.,4,"O400",82},
    {data::TrainSeries::Metro16000,"metro16000","東京メトロ16000系",10,30200.,0.86,20.,4,"C160",162},
    {data::TrainSeries::SeriesE233_2000,"e233_2000","E233系2000番台",10,31700.,0.86,20.,4,"J233",146},
    {data::TrainSeries::SeriesE231_Joban,"e231_joban","E231系0番台 常磐線快速",10,28500.,0.70,20.,4,"J231",132},
    {data::TrainSeries::Odakyu60000,"odakyu60000","小田急60000形 MSE",10,39000.,0.56,20.,1,"M600",146},
    {data::TrainSeries::Tokyu5050_Renewal,"tokyu5050_renewal","東急5050系 リニューアル車",8,31400.,0.9,20.,4,"T505",0x52},
    {data::TrainSeries::Tokyu5050,"tokyu5050","東急5050系",8,31400.,0.9,20.,4,"T50A",0x52},
    {data::TrainSeries::Metro10000,"metro10000","東京メトロ10000系",10,29500.,0.9,20.,4,"M100",146},
    {data::TrainSeries::Metro17000,"metro17000","東京メトロ17000系",10,30500.,0.92,20.,4,"M17T",146},
    {data::TrainSeries::Metro17000_8,"metro17000_8","東京メトロ17000系 8両",8,30500.,0.92,20.,4,"M170",0x24},
    {data::TrainSeries::Seibu6000,"seibu6000","西武6000系",10,31500.,0.86,20.,4,"S600",146},
    {data::TrainSeries::Seibu40000,"seibu40000","西武40000系",10,32000.,0.9,20.,4,"S400",146},
    {data::TrainSeries::Tobu9000,"tobu9000","東武9000型",10,33000.,0.86,20.,4,"T900",146},
    {data::TrainSeries::Tobu50070,"tobu50070","東武50070型",10,31000.,0.9,20.,4,"T507",146},
    {data::TrainSeries::Odakyu3000,"odakyu3000","小田急3000形",6,30700.,0.84,20.,4,"O400",18},
    // Keiyo E233-5000 collectors are on cars 3, 5 and 9 in both the fixed
    // ten-car and 6+4 formations. Only the split formation has a spare on car 9.
    {data::TrainSeries::SeriesE233_5000,"e233_5000","E233系5000番台",10,32400.,0.90,20.,4,"KE5",276},
    {data::TrainSeries::SeriesHK100,"hk100","北越急行 HK100形",2,36500.,0.98,20.5,2,"HK100",3},
    {data::TrainSeries::Series681,"681","681系2000番台 はくたか",9,38900.,0.72,20.0,1,"HK681",146},
    {data::TrainSeries::Series683_8000,"683_8000","683系8000番台 はくたか",9,37400.,0.74,20.0,1,"HK683",146},
    {data::TrainSeries::SeriesKiHa120,"kiha120","キハ120形",1,27400.,0.57,16.3,2,"OT120",0},
    {data::TrainSeries::SeriesKiHa52,"kiha52","キハ52形 大糸線",1,39300.,0.46,21.3,2,"OT52",0},
    {data::TrainSeries::SeriesE127_100,"e127_100","E127系100番台 大糸線",2,32300.,0.72,20.0,3,"OT127",1},
    {data::TrainSeries::Series103_Keiyo,"103_keiyo","103系 京葉線",10,34800.,0.56,20.0,4,"K103",292},
    {data::TrainSeries::Series201_Keiyo,"201_keiyo","201系 京葉線",10,37200.,0.64,20.0,4,"K201",276},
    {data::TrainSeries::Series205_Keiyo,"205_keiyo","205系 京葉線",10,32600.,0.7,20.0,4,"K205",292},
    {data::TrainSeries::Series209_Keiyo,"209_keiyo","209系500番台 京葉線",10,25600.,0.7,20.0,4,"K209",132},
    // 4M4T Musashino sets, cars 2 and 6. Excludes the older 6M2T 205s.
    {data::TrainSeries::Series205_Musashino,"205_musashino","205系5000番台 武蔵野線",8,33600.,0.71,20.0,4,"U205",34},
    {data::TrainSeries::Series209_Musashino,"209_musashino","209系500番台 武蔵野線",8,25900.,0.7,20.0,4,"U209",34},
    {data::TrainSeries::SeriesE231_Musashino,"e231_musashino","E231系0番台 武蔵野線",8,28500.,0.7,20.0,4,"U231",34},
    {data::TrainSeries::SeriesKiHa75,"kiha75","キハ75形 かすが",2,39000.,0.58,21.3,3,"KB75",0},
    {data::TrainSeries::Series201_Yamatoji,"201_yamatoji","201系 大和路線",6,37200.,0.64,20.0,4,"W201",10},
    {data::TrainSeries::Series521_Hokuriku,"521_hokuriku","521系 北陸",2,39200.,0.69,20.1,3,"HR521",1},
    {data::TrainSeries::Series413,"413","413系",3,42500.,0.48,20.0,2,"HR413",2},
    {data::TrainSeries::Series475,"475","475系",3,42800.,0.48,20.0,2,"HR475",2},
    {data::TrainSeries::Series415_800,"415_800","415系800番台",3,40800.,0.48,20.0,3,"HR415",2},
    {data::TrainSeries::Series485,"485","485系",6,40100.,0.53,20.0,1,"HR485",18},
    {data::TrainSeries::Series489,"489","489系",6,41200.,0.53,20.0,1,"HR489",18},
    {data::TrainSeries::SeriesEF81_24,"ef81_24","EF81形＋24系",10,46100.,0.32,21.03,1,"HR81",1}
};
inline constexpr int StockCount=int(sizeof(Drivers)/sizeof(Drivers[0]));
constexpr int stock(data::TrainSeries series) {
    // Earlier recordings retain their unit IDs and physics. Only the
    // corresponding visual family is shared with the revised trains.
    if(series==data::TrainSeries::Series223_5000)series=data::TrainSeries::Series223_0;
    if(series==data::TrainSeries::Series227_500)series=data::TrainSeries::Series227_500_L;
    for(int i=0;i<StockCount;++i)if(Drivers[i].series==series)return i;
    return -1;
}
// ND619/620: car 1 faces JR Namba. MoHa 201 occupies cars 2 and 4.
constexpr bool yamatojiCollector(int index,bool towardNamba){
    const auto& train=Drivers[stock(data::TrainSeries::Series201_Yamatoji)];
    if(index<0 || index>=train.cars)return false;
    const int bit=towardNamba?index:train.cars-1-index;
    return (train.pantographs&(1<<bit))!=0;
}
// M600 is indexed from the leading car. The inner cab faces +X on
// the mesh. Cars 6 and 7 meet at the six/four boundary from Odawara.
struct M600Body {bool joint,reverse,collector;};
constexpr M600Body m600Body(int index,bool towardOdawara){
    const int number=towardOdawara?index+1:10-index;
    const bool joint=number==6 || number==7;
    const bool reverse=joint?(towardOdawara?number==6:number==7):index==9;
    return {joint,reverse,(Drivers[stock(data::TrainSeries::Odakyu60000)].pantographs&(1u<<(number-1)))!=0};
}
constexpr int Uno113=stock(data::TrainSeries::Series113_Okayama);
constexpr int Uno115=stock(data::TrainSeries::Series115_Okayama);
constexpr int Uno223=stock(data::TrainSeries::Series223_0);
constexpr int Uno227=stock(data::TrainSeries::Series227_500_L);
// The limited express is driven from a raised cab, 0.42 m above a commuter's.
// Steeply raked fronts: desk, dials and eye sit this far behind the usual place,
// or the desk would come through the windscreen.
constexpr bool hakutaka(int model){
    return model==stock(data::TrainSeries::Series681) || model==stock(data::TrainSeries::Series683_8000);
}
constexpr double cabBack(int model){
    if(model==stock(data::TrainSeries::Series485) || model==stock(data::TrainSeries::Series489))return .55;
    if(hakutaka(model))return 1.3;
    return model==stock(data::TrainSeries::Series383) || model==stock(data::TrainSeries::SeriesHOT7000) ||
           model==stock(data::TrainSeries::SeriesE353) || model==stock(data::TrainSeries::Series251) ||
           model==stock(data::TrainSeries::Odakyu60000)?.5:0.;
}
constexpr double cabRise(int model){return model==stock(data::TrainSeries::Series285)?.83: model==stock(data::TrainSeries::Series485) || model==stock(data::TrainSeries::Series489)?.76: hakutaka(model)?.60: model==stock(data::TrainSeries::Series189) || model==stock(data::TrainSeries::Series183)?.76:model==stock(data::TrainSeries::Series251)?.30:model==stock(data::TrainSeries::SeriesE353)?.85:0.;}
// Its centre pane is narrow, so the desk and the driver sit nearer the middle.
constexpr double cabSide(int model){return model==stock(data::TrainSeries::Series285)?.22: hakutaka(model)?.36: model==stock(data::TrainSeries::SeriesE353)?.36:0.;}
// Artwork calibration only. Does not change the train speed limit.
constexpr float cabSpeedScale(data::TrainSeries series,bool priorContent){
    return series==data::TrainSeries::Series285 && !priorContent?160.f:140.f;
}
constexpr float speedNeedleRadians(float kmh,float fullScale){
    return -2.33f+4.66f*std::clamp(kmh/fullScale,0.f,1.f);
}
// Zero-based from the leading end of a seven-car Sunrise unit.
// A westbound train starts at car 1 (or 8). At Okayama Izumo approaches
// with car 7, while the waiting Seto faces it with car 8.
constexpr int sunriseNumber(int index,bool tokyoFirst){
    return tokyoFirst?7-index:index+1;
}
// The intermediate meshes point +X towards Tokyo (lounge on car 3,
// single rooms on car 5). Cab cars already face outwards at both ends.
// Reverse the entire car including the door pocket, never just the shell.
constexpr bool sunriseCoachReversed(int index,bool tokyoFirst){
    return index>0 && index<6 && !tokyoFirst;
}
constexpr const char* sunriseCoach(int index,bool tokyoFirst){
    switch(sunriseNumber(index,tokyoFirst)){
    case 3:return "Pan";       // MoHaNe 285, Solo and lounge
    case 4:return "Deluxe";    // SaRoHaNe 285, A single / B twin
    case 5:return "Nobi";      // MoHaNe 285-200, open sleeping spaces
    default:return "Mid";
    }
}
constexpr bool fixedBoard(int model){
    if(model>=stock(data::TrainSeries::SeriesHK100) && model<StockCount)return true;
    using T=data::TrainSeries;
    for(const auto t:{T::Series115_Shinano,T::Series115_Nagano,T::Series115_Shonan,T::Series189,T::Series113_Okayama,T::Series115_Okayama,T::Series211_5000,
                      T::Series113_Shonan,T::Series185,T::SeriesE257_2000,T::Series211_3000,T::Series215,T::Series113_Kansai,
                      T::Series373,T::Series383,T::SeriesHC85,T::SeriesHOT7000,T::Series285,T::SeriesKiHa11_300,
                      T::SeriesE257_0,T::SeriesE353,T::Series211_Nagano,
                      T::Series183,T::Series251,T::SeriesE257_2500,T::Odakyu60000})if(model==stock(t))return true;
    return false;
}
// White, blue or cream ends have leading doors without the saloon colours.
constexpr bool endLeaf(data::TrainSeries s){
    using T=data::TrainSeries;
    return s==T::SeriesE257_2000 || s==T::Series383 || s==T::SeriesHC85 || s==T::SeriesHOT7000 || s==T::Series285 ||
           s==T::SeriesE257_0 || s==T::SeriesE353 || s==T::Series251 || s==T::SeriesE257_2500;
}
constexpr Train specFor(int model,bool previousUno){
    Train item=Drivers[model];
    if(previousUno && model==Uno223){
        item.series=data::TrainSeries::Series223_5000;
        item.code="223_5000";
    }else if(previousUno && model==Uno227){
        item.series=data::TrainSeries::Series227_500;
        item.code="227_500";
        item.cars=2;
    }
    return item;
}
// Series 285 has two longer cab cars per seven-car unit.
inline double carPitch(const Train& train,int index){
    if(train.series==data::TrainSeries::Series285 && (index==0 || index+1==train.cars))return 21.67;
    return train.pitch;
}
inline bool addRollingStock(data::ScenarioBundle& bundle,bool previousUno=false){
    const auto it=std::find_if(bundle.carSpecs.begin(),bundle.carSpecs.end(),[](const auto& spec){return spec.id=="c_e235";});
    if(it==bundle.carSpecs.end())return false;
    const auto base=*it;
    for(int model=0;model<StockCount;++model){
        const auto item=specFor(model,previousUno);
        const std::string code=item.code;
        auto car=base;
        car.series=item.series;
        car.id="c_"+code;
        car.modelId="train_"+code;
        car.massKg=item.kg;car.lengthM=item.pitch;
        car.driveCurveId="drive_"+code;
        const double f=item.kg*item.accel;
        data::ForceCurve curve;
        curve.id=car.driveCurveId;
        curve.samples={{0.,f},{12.,f*.99},{19.,f*.84},{28.,f*.52},{35.,f*.38}};
        bundle.curves.push_back(curve);
        bundle.carSpecs.push_back(car);
        data::Unit unit;
        unit.series=car.series;unit.id="u_"+code;
        unit.carIds.assign(item.cars,car.id);
        if(item.series==data::TrainSeries::Series285){
            auto cab=car;
            cab.id+="_cab";
            cab.lengthM=carPitch(item,0);
            bundle.carSpecs.push_back(cab);
            unit.carIds.front()=unit.carIds.back()=cab.id;
        }
        bundle.units.push_back(unit);
        data::Formation formation;
        formation.id="f_"+code;formation.units.push_back({unit.id,false});
        bundle.formations.push_back(formation);
    }
    // Fourteen cars of the Shonan: the five-car set at the Tokyo end.
    for(auto& f:bundle.formations)if(f.id=="f_e257_2500")f.units.push_back({"u_e257_2000",false});
    return true;
}
} // namespace ot::game::expansion
