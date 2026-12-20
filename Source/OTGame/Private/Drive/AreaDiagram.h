#pragma once
#include "AreaNetwork.h"
#include <algorithm>

namespace ot::game::area {
// Pure diagram layout, shared by C++ tests and the native-resolution HUD.
// Reference-only markers are always passed with a negative service index.
template<class Calls,class Line,class UprightLabel,class Dot,class Caption,
         class Vertical,class Horizontal>
void draw(const Projection<Calls>& Network,Line Track,UprightLabel Upright,Dot Marker,
          Caption LowText,Vertical PlaceName,Horizontal Flat) {
    namespace ar=ot::game::area;
    int From=38,Until=0;
    for(int J=1;J<=37;++J)if(Network.throughCall(J)>=0){From=std::min(From,J);Until=J;}
    auto On=[&](int Lower){return From<=Lower && Lower<Until;};
    const bool ToShingu=Network.call(ar::kashima[4])>=0;
    const bool ToUchibo=Network.call(ar::uchibo[9])>=0;
    const bool ToSotobo=Network.call(ar::sotobo[10])>=0;
    const bool ToBoso=ToUchibo || ToSotobo;
    const bool FromAbiko=Network.call(ar::abiko[9])>=0;
    // One continuous sheet. Tokyo and Chiba are bends, not terminals
    // of every service. Distances are schematic, orders follow each line.
    auto WestX=[](int J) {return 60.f+61.f*(J-1);};
    auto LocalTrackX=[](int J) {return 54.f+57.f*(18-J);};
    auto MainX=[](int J) {return 54.f+48.f*(J-28);};
    auto NaritaX=[](int I) {return 390.f+60.f*I;};
    auto LocalX=[](int I) {return 294.f+(1170.f-294.f)*I/15.f;};
    // Kurihama to Tokyo.
    for(int J=1;J<19;++J)Track(WestX(J),127,WestX(J+1),127,On(J),6);
    Track(WestX(19),127,1208,127,On(19),6);
    Track(1208,127,1238,157,On(19),6);
    Track(1238,157,1238,216,On(19),6);
    Track(1238,216,1210,244,On(19),6);
    Track(1210,244,1184,244,On(19),6);
    Track(1184,244,1133,244,On(20),6);
    Track(1133,244,LocalTrackX(1),244,On(21),6);
    // Local and rapid services share seven interchanges.
    float Prev=LocalTrackX(1);
    for(int I=2;I<19;++I)if(ar::rapidAtLocal[I]) {
        const float Stop=LocalTrackX(I);
        Track(Prev,244,Stop,244,On(ar::rapidAtLocal[I]-1),6);
        Prev=Stop;
    }
    Track(LocalTrackX(0),259,LocalTrackX(18),259);
    const float Junction=LocalTrackX(ar::tozaiJunction);
    Track(Junction,259,Junction,301,false,3);
    Track(Junction,301,Junction+89,301,false,3);
    Track(Junction+89,301,Junction+81,295,false,3);
    Track(Junction+89,301,Junction+81,307,false,3);
    LowText("東西線",Junction+48,315);
    Track(54,244,54,380,ToBoso || On(28),5);
    Track(54,380,54,486,ToBoso,5);
    // Sakura and Narita. A shared leg can be active while a station
    // along it stays grey, e.g. Higashi-Chiba on an airport service.
    for(int J=28;J<35;++J)Track(MainX(J),380,MainX(J+1),380,On(J),5);
    for(int I=0;I<14;++I)
        Track(NaritaX(I),380,NaritaX(I+1),380,ToShingu && I<6,5);
    Track(MainX(33),380,MainX(33),500);
    Track(MainX(33),500,NaritaX(13),500);
    Track(NaritaX(13),500,NaritaX(13),380);
    Track(MainX(35),380,MainX(35),448,On(35) || FromAbiko,5);
    Track(MainX(35),448,MainX(35),483,On(35),5);
    Track(MainX(35),483,500,483,On(35),5);
    Track(500,483,654,483,On(36),5);
    // Keep Higashi-Abiko clear of a highlighted Sawara marker on the line above.
    constexpr float AbikoPitch=34.f;
    Track(MainX(35),448,MainX(35)+9*AbikoPitch,448,FromAbiko,5);
    Track(NaritaX(6),380,NaritaX(6),448,ToShingu,5);
    Track(NaritaX(6),448,1086,448,ToShingu,5);
    Track(54,486,77,460,ToUchibo);
    Track(77,460,176,460,ToUchibo);
    Track(176,460,267,460,Network.call(ar::uchibo[21])>=0);
    Track(54,486,77,529,ToSotobo);
    Track(77,529,156,529,ToSotobo);
    Track(156,529,218,529,Network.call(ar::sotobo[15])>=0);
    Track(218,529,267,529,Network.call(ar::sotobo[18])>=0);
    for(int J=1;J<=19;++J) {
        PlaceName(ar::through[J-1],WestX(J),127,1.09f);
    }
    for(int J:{20,21}) {
        const float Pos=J==20?1184.f:1133.f;
        PlaceName(ar::through[J-1],Pos,244,1.04f);
    }
    for(int I=0;I<19;++I) {
        const int Interchange=ar::rapidAtLocal[I];
        const float Pos=LocalTrackX(I);
        if(Interchange)Track(Pos,244,Pos,259,false,3);
        Marker(-1,Pos,259);
        if(Interchange) {
            PlaceName(ar::through[Interchange-1],Pos,244,1.04f);
        } else Upright(ar::local[I],-1,Pos,244,1.04f);
    }
    LowText("中央・総武線各停",1143,280);
    for(int J=29;J<=35;++J) {
        PlaceName(ar::through[J-1],MainX(J),380,1.03f);
    }
    for(int I=1;I<15;++I)PlaceName(ar::naritaEast[I],NaritaX(I),380,1.04f);
    for(int I=1;I<=9;++I)PlaceName(ar::abiko[I],MainX(35)+I*AbikoPitch,448,.91f);
    for(int I=1;I<=14;++I)PlaceName(ar::mainEast[I],LocalX(I),500,1.04f,true);
    Flat(ar::through[35],500,483);Flat(ar::through[36],654,483);
    for(int I=1;I<=4;++I)Flat(ar::kashima[I],NaritaX(6)+84*I,448);
    LowText("鹿島線",1117,448);
    LowText("成田線",970,402);
    LowText("総武本線",1209,500);
    LowText("内房",37,444);LowText("外房",37,548);
    Flat(ar::boso[2],54,486,21);
    const int UI[]={3,8,9,15,21},UX[]={80,129,176,222,267};
    const int SI[]={4,10,15,18},SX[]={87,156,218,267};
    for(int I=0;I<5;++I)Flat(ar::uchibo[UI[I]],UX[I],460);
    for(int I=0;I<4;++I)Flat(ar::sotobo[SI[I]],SX[I],529,20);
}
}
