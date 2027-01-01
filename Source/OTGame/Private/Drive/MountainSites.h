#pragma once
#include "BranchLines.h"
namespace ot::rail::mountain_sites {
using Route=game::expansion::Route;
using Corridor=game::expansion::Corridor;
// The grid is the chart's 25 m sample, not a survey datum. Joined services
// use the same physical strip; the cab direction determines the shore side.
enum class Area {None,Hida,Hokuriku,Hoku,Oito,Hime};
struct Site {Area area; double m; bool back;};
inline Site locate(const Corridor& c,double along){
    const auto r=c.route;
    if(r<Route::PilotZS || r>Route::PilotQE)return {Area::None,0.,false};
    const bool back=(int(r)-int(Route::PilotZS))%2!=0;
    const double x=back?c.length()-along:along;
    if(r<=Route::PilotZV)return {Area::Hida,x-(r>=Route::PilotZU?29700.:0.),back};
    if(r<=Route::PilotZZ)return {Area::Hokuriku,x,back};
    if(r<=Route::PilotQ5){
        if(r>=Route::PilotQ4 && x>=84525.)return {Area::Hokuriku,438000.-x,!back};
        return {Area::Hoku,x-(r>=Route::PilotQ2?17775.:0.),back};
    }
    if(r==Route::PilotQ8 || r==Route::PilotQ9)return {Area::Hime,x,back};
    return {Area::Oito,x,back};
}
struct Water {int begin,end;};
template<int N> inline bool spans(double x,const Water (&v)[N]){
    for(const auto& s:v){if(x<s.begin)return false;if(x<s.end)return true;}
    return false;
}
inline bool truss(const Corridor& c,double along){
    const auto p=locate(c,along);
    if(p.area==Area::Oito)return p.m>=63275. && p.m<63325.;
    if(p.area==Area::Hida)return (p.m>=55475. && p.m<55550.) || (p.m>=59925. && p.m<60000.);
    return false;
}
inline void scenery(const Corridor& c,double along,char& left,char& right,char& base){
    const auto p=locate(c,along);
    const double x=p.m;
    char& west=p.back?right:left;
    char& east=p.back?left:right;
    bool water=false;
    switch(p.area){
    case Area::Hida:{
        // Hida gorge and the two Miya river crossings south of Inotani.
        static constexpr Water river[]={{53900,54050},{55450,55575},{59900,60025},
            {183675,183800},{186075,186225},{223900,224225}};
        water=spans(x,river);
        if((x>43200 && x<52800) || (x>54100 && x<55300) || (x>60100 && x<61300) ||
           (x>183850 && x<186025)){west='g';east='w';}
        if((x>55600 && x<59800) || (x>181000 && x<183600) || (x>186300 && x<188900)){west='w';east='g';}
        if(x>124000 && x<128950)west=east='g';
        break;
    }
    case Area::Hokuriku:{
        // Kuzuryu, Tedori, Sho, Jinzu, Joganji, Hayatsuki, Kurobe and Hime.
        static constexpr Water river[]={{104600,105175},{157775,158150},{219275,219775},
            {234325,234650},{245200,245675},{257350,257650},{274250,274975},{312400,312850}};
        water=spans(x,river);
        if((x>288000 && x<289550) || (x>291150 && x<294050) ||
           (x>344100 && x<346825) || (x>347750 && x<348775)){west='w';east='g';}
        break;
    }
    case Area::Hoku:
        // Shinano River between Tokamachi and the Yakushitoge portal.
        water=(x>=17700. && x<18100.) || (x>=27700. && x<27800.);
        if(x>14900 && x<15925)base='v';
        break;
    case Area::Oito:{
        static constexpr Water river[]={{4400,4775},{63250,63350},{66925,67050},{69275,69375}};
        water=spans(x,river);
        // Kizaki, Nakatsuna and Aoki, from Matsumoto toward Hakuba.
        if((x>=40150 && x<42675) || (x>=46025 && x<46825) ||
           (x>=47450 && x<50100)){west='w';east='g';}
        if(x>=16000 && x<30000)west='f';
        break;
    }
    case Area::Hime:{
        // 4th and 5th Hime bridges abut the portals. Keep spans clear of
        // both tunnel lining and the existing station stop/door geometry.
        static constexpr Water river[]={{3500,3700},{6000,6150},{13400,13575},
            {15475,15600},{18400,18525},{19400,19500},{20675,20800},
            {22300,22525},{23300,23475},{24250,24400},{25550,25625}};
        water=spans(x,river);
        if((x>500 && x<3000) || (x>6150 && x<13400) || (x>15600 && x<18400) ||
           (x>19500 && x<20675) || (x>22525 && x<23300)){west='w';east='g';}
        if((x>4000 && x<6000) || (x>13425 && x<15475) || (x>18525 && x<19400) ||
           (x>20800 && x<22300) || (x>23475 && x<24250)){east='w';west='g';}
        break;
    }
    default:return;
    }
    if(water){base='w';left=right='g';}
}
} // namespace ot::rail::mountain_sites
