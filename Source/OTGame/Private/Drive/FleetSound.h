#pragma once
#include "Data/OTDataTypes.h"
#include <string_view>
#include <iterator>

namespace ot::audio {
// Names match the actual graphics keys, including the separately built
// passing stock. A preset is a family of synthesized tones, not a sample.
struct FleetSound { const char *mesh,*name,*door,*horn; float pitch; };
inline constexpr FleetSound soundList[]={
    {"113","横須賀線・113系","Jnr","Classic",.962f},
    {"E217","横須賀線・E217系","Early","East",.942f},
    {"E235","横須賀線・E235系1000番台","East","East",1.042f},
    {"E2337000","埼京線・E233系7000番台","East","East",.99f},
    {"S12000","相鉄12000系","East","Sotetsu",.995f},
    {"S20000","相鉄20000系","Metro","Sotetsu",1.038f},
    {"HF01","ハピラインふくい・521系","West","West",1.008f},
    {"T3020","東急3020系・通常塗装","Metro","Tokyu",1.027f},
    {"T50504000","東急5050系4000番台","Metro","Tokyu",.989f},
    {"T3000","東急3000系・従来塗装","Early","Tokyu",.964f},
    {"T3000R","東急3000系・更新塗装","Early","Tokyu",.964f},
    {"T5080","東急5080系","Metro","Tokyu",.978f},
    {"G313","御殿場線・313系3000番台","Early","Central",1.007f},
    {"G211","御殿場線・211系5000番台","Steel","Classic",.969f},
    {"G315","御殿場線・315系3000番台","East","Central",1.039f},
    {"N233","京浜東北線・E233系1000番台","East","East",.981f},
    {"Y233","横浜線・E233系6000番台","East","East",1.006f},
    {"Y205","横浜線・205系","Steel","Suburban",1.002f},
    {"U113","岡山・113系B編成","Jnr","Classic",.987f},
    {"U223","岡山・223系0番台","Early","West",1.032f},
    {"U227","岡山・227系500番台","West","WestEM",.996f},
    {"A131","成田線・E131系0番台","East","East",1.014f},
    {"U115","岡山・115系D編成","Jnr","Suburban",1.021f},
    {"K115","115系 しなの鉄道色","Jnr","Suburban",1.018f},
    {"N115","115系 長野色","Jnr","Suburban",1.026f},
    {"S115","115系 湘南色","Jnr","Classic",1.01f},
    {"KSR1","SR1系200番台","East","East",1.024f},
    {"E127","ET127系","Early","East",0.988f},
    {"L189","189系 あさま色","Hinged","Ltd",0.991f},
    {"T113","113系 湘南色","Jnr","Classic",0.975f},
    {"E185","185系 踊り子","Express","Ltd",0.965f},
    {"E257T","E257系2000番台 踊り子","Express","East",0.955f},
    {"T211","211系 湘南帯","Steel","Suburban",0.975f},
    {"E215","215系","Steel","Suburban",0.912f},
    {"C311","311系","Steel","Central",0.982f},
    {"C313","313系5000番台","Early","Central",1.000f},
    {"W113","113系 JR西日本更新色","Jnr","Classic",0.981f},
    {"W207","207系1000番台","West","West",0.969f},
    {"W221","221系","Steel","West",0.961f},
    {"W223","223系2000番台","West","West",1.012f},
    {"W225","225系0番台","West","WestEM",1.003f},
    {"W321","321系","West","WestEM",0.988f},
    {"K231","E231系1000番台","Early","East",0.967f},
    {"K233","E233系3000番台","East","East",0.988f},
    {"M131","E131系500番台 相模線","East","East",1.017f},
    {"B131","E131系1000番台 鶴見線","East","East",1.024f},
    {"C373","373系 東海","Express","Central",1.000f},
    {"C383","383系 しなの","Express","Central",1.020f},
    {"C85","HC85系 ひだ","Express","Central",0.985f},
    {"H7000","HOT7000系 スーパーはくと","Express","Ltd",0.970f},
    {"W285","285系 サンライズエクスプレス","Express","West",0.950f},
    {"D11","キハ11形300番台 城北線","Steel","Central",0.940f},
    {"E231s","E231系近郊タイプ","Early","East",.967f},
    {"115","115系横須賀色","Jnr","Classic",1.013f},
    {"215","215系","Steel","Suburban",.912f},
    {"E2310","中央・総武線・E231系0番台","Early","East",.987f},
    {"E2350","中央・総武線・E235系0番台","East","East",1.021f},
    {"209500","中央・総武線・209系500番台","Early","Suburban",1.03f},
    {"209900","京浜東北線・209系900番台","Steel","Classic",1.004f},
    {"E231900","中央・総武線・E231系900番台","Early","Suburban",.968f},
    {"Metro05","東京メトロ05系","Early","Metro",.963f},
    {"Metro07","東京メトロ07系","Early","Metro",.983f},
    {"Metro15000","東京メトロ15000系","Metro","Metro",1.01f},
    {"Metro5000","営団5000系","Jnr","Metro",.941f},
    {"2092000","房総・209系2000番台","Early","Suburban",.993f},
    {"E257500","房総・E257系500番台","Express","East",.951f},
    {"E1310","房総・E131系0番台","East","East",1.014f},
    {"N700S","東海道新幹線・N700S","Hinged","High",1.014f},
    {"N700A","東海道新幹線・N700A","Hinged","High",.98f},
    {"E1311000","鶴見線・E131系1000番台","East","East",1.024f},
    {"Keikyu1000","京急1000形","Metro","Keikyu",1.0f},
    {"285","サンライズ・285系","Express","Ltd",.97f},
    {"373","特急東海・373系","Express","Central",.95f},
    {"E233Boso","房総色・E233系0番台","East","East",.98f},
    {"E259","成田エクスプレス・E259系","Express","East",1.018f},
    {"2090K","京浜東北線・209系0番台","Classic","Suburban",.974f},
    {"209500K","京浜東北線・209系500番台","Early","Suburban",1.03f},
    {"E2331000","京浜東北線・E233系1000番台（対向）","East","East",.981f},
    {"205Y","横浜線・205系（対向）","Steel","Suburban",1.002f},
    {"E2336000","横浜線・E233系6000番台（対向）","East","East",1.006f},
    {"MSE","小田急60000形・MSE","Express","Ltd",1.083f},
    {"RSE","小田急20000形・RSE","Hinged","Ltd",.975f},
    {"S8000","相鉄8000系","Steel","Sotetsu",.914f},
    {"S9000","相鉄9000系","Early","Sotetsu",.965f},
    {"S10000","相鉄10000系","Early","Sotetsu",.984f},
    {"S11000","相鉄11000系","East","Sotetsu",1.014f},
    {"JR521","JR塗装・521系","West","West",.985f},
    {"IR521","IR塗装・521系","West","West",1.008f},
    {"J681","681系・しらさぎ","Hinged","Ltd",1.013f},
    {"J683","683系・サンダーバード","Express","Ltd",.989f},
    {"OdaJoban","常磐線・E233系2000番台","East","East",1.015f},
    {"OdaOdakyu","小田急4000形","Metro","Metro",.97f},
    {"OdaChiyoda","千代田線・16000系","Metro","Metro",1.038f},
    {"EbinaBlue","海老名留置車・通勤型","Steel","Suburban",1.023f},
    {"EbinaRed","海老名留置車・展望型","Express","Ltd",1.049f},
};
// The list by area, with the names of the departure board. Zero is all of it.
inline constexpr const char* soundAreas[]={"すべて","東京・神奈川","千葉","相鉄・東急・小田急","信越","東海・西日本","東海道","関西・山陽"};
inline constexpr std::string_view soundMembers[]={"",
    " 113 E217 E235 E2337000 N233 Y233 Y205 M131 B131 115 E2310 E2350 209500 209900 E231900 Metro05 Metro07 Metro15000 Metro5000 E1311000 Keikyu1000 2090K 209500K E2331000 205Y E2336000 OdaJoban OdaChiyoda ",
    " A131 2092000 E257500 E1310 E233Boso E259 ",
    " S12000 S20000 T3020 T50504000 T3000 T3000R T5080 MSE RSE S8000 S9000 S10000 S11000 OdaOdakyu EbinaBlue EbinaRed ",
    " K115 N115 S115 KSR1 E127 L189 ",
    " HF01 G313 G211 G315 U113 U223 U227 U115 D11 JR521 IR521 J681 J683 ",
    " T113 E185 E257T T211 E215 C311 C313 K231 K233 C373 C383 C85 E231s 215 N700S N700A 285 373 ",
    " W113 W207 W221 W223 W225 W321 H7000 W285 "};
constexpr bool soundIn(int row,int area) {
    if(area==0)return true;
    const std::string_view key=soundList[row].mesh,all=soundMembers[area];
    for(size_t at=all.find(key);at!=std::string_view::npos;at=all.find(key,at+1))
        if(all[at-1]==' ' && all[at+key.size()]==' ')return true;
    return false;
}
constexpr bool soundAreasWhole() {
    for(int i=0;i<int(std::size(soundList));++i) {
        int found=0;
        for(int a=1;a<int(std::size(soundAreas));++a)found+=soundIn(i,a);
        if(found!=1)return false;
    }
    return true;
}
static_assert(std::size(soundAreas)==std::size(soundMembers) && soundAreasWhole(),"every sound in one area");
constexpr int soundIndex(std::string_view key){
    for(int i=0;i<int(std::size(soundList));++i)if(key==soundList[i].mesh)return i;
    return -1;
}
constexpr int driverSound(data::TrainSeries s){
    switch(s){
    case data::TrainSeries::Series113:return soundIndex("113");
    case data::TrainSeries::SeriesE217:return soundIndex("E217");
    case data::TrainSeries::SeriesE235_1000:return soundIndex("E235");
    case data::TrainSeries::SeriesE233_7000:return soundIndex("E2337000");
    case data::TrainSeries::Sotetsu12000:return soundIndex("S12000");
    case data::TrainSeries::Sotetsu20000:return soundIndex("S20000");
    case data::TrainSeries::Series521:return soundIndex("HF01");
    case data::TrainSeries::Tokyu3020:return soundIndex("T3020");
    case data::TrainSeries::Tokyu5050_4000:return soundIndex("T50504000");
    case data::TrainSeries::Tokyu3000:return soundIndex("T3000");
    case data::TrainSeries::Tokyu3000Renewal:return soundIndex("T3000R");
    case data::TrainSeries::Tokyu5080:return soundIndex("T5080");
    case data::TrainSeries::Series313_3000:return soundIndex("G313");
    case data::TrainSeries::Series211_5000:return soundIndex("G211");
    case data::TrainSeries::Series315_3000:return soundIndex("G315");
    case data::TrainSeries::SeriesE233_1000:return soundIndex("N233");
    case data::TrainSeries::SeriesE233_6000:return soundIndex("Y233");
    case data::TrainSeries::Series205_Yokohama:return soundIndex("Y205");
    case data::TrainSeries::Series113_Okayama:return soundIndex("U113");
    case data::TrainSeries::Series223_5000:return soundIndex("U223");
    case data::TrainSeries::Series227_500:return soundIndex("U227");
    case data::TrainSeries::SeriesE131_0:return soundIndex("A131");
    case data::TrainSeries::Series115_Okayama:return soundIndex("U115");
    case data::TrainSeries::Series223_0:return soundIndex("U223");
    case data::TrainSeries::Series227_500_L:return soundIndex("U227");
    case data::TrainSeries::Series115_Shinano:return soundIndex("K115");
    case data::TrainSeries::Series115_Nagano:return soundIndex("N115");
    case data::TrainSeries::Series115_Shonan:return soundIndex("S115");
    case data::TrainSeries::SeriesSR1:return soundIndex("KSR1");
    case data::TrainSeries::SeriesET127:return soundIndex("E127");
    case data::TrainSeries::Series189:return soundIndex("L189");
    case data::TrainSeries::Series113_Shonan:return soundIndex("T113");
    case data::TrainSeries::Series185:return soundIndex("E185");
    case data::TrainSeries::SeriesE257_2000:return soundIndex("E257T");
    case data::TrainSeries::Series211_3000:return soundIndex("T211");
    case data::TrainSeries::Series215:return soundIndex("E215");
    case data::TrainSeries::Series311:return soundIndex("C311");
    case data::TrainSeries::Series313_5000:return soundIndex("C313");
    case data::TrainSeries::Series113_Kansai:return soundIndex("W113");
    case data::TrainSeries::Series207:return soundIndex("W207");
    case data::TrainSeries::Series221:return soundIndex("W221");
    case data::TrainSeries::Series223_2000:return soundIndex("W223");
    case data::TrainSeries::Series225_0:return soundIndex("W225");
    case data::TrainSeries::Series321:return soundIndex("W321");
    case data::TrainSeries::SeriesE231_1000:case data::TrainSeries::SeriesE231_1000_Ten:return soundIndex("K231");
    case data::TrainSeries::SeriesE233_3000:case data::TrainSeries::SeriesE233_3000_Ten:return soundIndex("K233");
    case data::TrainSeries::SeriesE131_500:return soundIndex("M131");
    case data::TrainSeries::SeriesE131_1000:return soundIndex("B131");
    case data::TrainSeries::Series373:return soundIndex("C373");
    case data::TrainSeries::Series383:return soundIndex("C383");
    case data::TrainSeries::SeriesHC85:return soundIndex("C85");
    case data::TrainSeries::SeriesHOT7000:return soundIndex("H7000");
    case data::TrainSeries::Series285:return soundIndex("W285");
    case data::TrainSeries::SeriesKiHa11_300:return soundIndex("D11");
    case data::TrainSeries::Count:break;
    }
    return -1;
}
static_assert([](){
    for(int i=0;i<int(data::TrainSeries::Count);++i)
        if(driverSound(data::TrainSeries(i))<0)return false;
    return true;
}(),"every driving and legacy series has audio");
}
