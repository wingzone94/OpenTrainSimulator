#pragma once
#include "DepartureBoard.h"
#include <algorithm>
#include <cmath>

// How full a train is and who works it, for the train chooser.
// Crew follows the lines and formations known to run without a conductor in
// December 2026. The load is an estimate made for this game from the line, the
// hour and the kind of train. No operator publishes it for single trains.
namespace ot::game {
enum class Crew { Conductor, OneMan, Partly };
inline const char* crewName(Crew c) {
    return c==Crew::OneMan?"ワンマン":c==Crew::Partly?"一部ワンマン":"車掌乗務";
}
inline Crew crewOf(const Departure& d) {
    if(hapi::active(d.serviceId))return Crew::OneMan; // two car 521
    const auto* run=expansion::atSlot(d.slot);
    if(!run)return Crew::Conductor;
    using R=expansion::Route;
    switch(run->route) {
    case R::TsurumiMain:case R::TsurumiSea: // the older sets had a conductor
        return d.series==int(data::TrainSeries::SeriesE131_1000)?Crew::OneMan:Crew::Conductor;
    case R::SagamiLine:case R::JohokuLine:case R::NambuBranch:case R::OkutamaLine:return Crew::OneMan;
    case R::YokohamaLine:return d.series==int(data::TrainSeries::SeriesE233_6000)?Crew::OneMan:Crew::Conductor;
    case R::ChuoKiso:return d.cars==2?Crew::OneMan:Crew::Conductor;
    case R::Shinano:return Crew::OneMan; // two and three cars outside the rush hours
    case R::Myoko:return d.cars==2?Crew::OneMan:Crew::Conductor;
    case R::Gotemba:return d.cars==2?Crew::OneMan:Crew::Conductor;
    case R::Negishi:return d.serviceId=="svc_b3_ng_hachioji_e233"?Crew::OneMan:Crew::Conductor; // Yokohama line set, March 2026
    case R::Uno:case R::UnoUp:return d.serviceId.find("_227")!=std::string::npos?Crew::OneMan:Crew::Conductor;
    case R::ToyokoDown:case R::ToyokoUp:return Crew::OneMan; // since March 2023
    case R::MeguroDown:case R::MeguroUp:return Crew::OneMan; // since August 2000
    case R::ChiyodaJoban:case R::JobanChiyoda:return Crew::Partly; // alone between Ayase and Toride
    default:break;
    }
    // Conductors work the Sotetsu and Tobu sections, not Tokyu and Fukutoshin.
    if(expansion::sotokyu(run->route) && !expansion::sotokyuJr(run->route))return Crew::Partly;
    return Crew::Conductor;
}
// Limited expresses count seats. Nobody is meant to stand in them.
inline bool seatsOnly(const Departure& d){
    if(const auto* job=expansion::working(d.serviceId))if(expansion::sotokyu(job->route))return false;
    const std::string_view k=d.kind();return (k=="特急" || k.find("ライナー")!=k.npos) && !sotetsu::active(d.serviceId) && d.serviceId.rfind("svc_b3_q",0)!=0; /* no extra fare on the Toyoko Line */}
// Percent of the nominal capacity on the busiest section, in steps of five.
inline int crowdOf(const Departure& d) {
    struct Level { int day,rush; };
    static constexpr Level lines[]={
        {60,120},{50,100},{50,100},{40,85},{40,80},{60,115},{60,115},{60,120},{60,125},{60,120}, // Yokosuka .. Sotetsu and JR
        {60,120},{25,55},{35,80},{35,75},{55,75},{35,75},{35,80},{40,85},                        // Takasaki .. Uno
        {65,125},{45,85},{50,100},{55,105},                              // Tokaido .. Sanyo
        {50,100},{25,110},{40,85},{50,95},{15,35},
        {65,135},{65,130},{55,125},{65,145},{45,75},{35,75},{40,95},{45,95},{60,145},{60,150},{25,70},
        {60,135},{50,115},{40,95},{60,135},{60,130},{45,80},{65,125},  // Odakyu .. Shonan-Shinjuku trial
        {55,115},{55,115},{45,85},{30,55},{40,75},{30,55},{25,50}}; // trial estimates in menu order
    static_assert(int(std::size(lines))==DepartureBoard::Groups,"one level for each line");
    auto level=lines[int(DepartureBoard::routeOf(d))];
    // One entry on the board from Ogaki to Shimonoseki, quieter past Himeji.
    if(const auto* run=expansion::working(d.serviceId)){
        using R=expansion::Route;
        if(run->route==R::SanyoHimeji || run->route==R::SanyoOkayama)level={40,85};
        else if(run->route==R::SanyoHiroshima)level={35,75};
    }
    float value;
    if(seatsOnly(d))value=float(level.day)+8.f;
    else {
        const float t=float(d.departure)/3600.f;
        const auto near=[&](float from,float to){return std::clamp(1.f-std::max(from-t,t-to),0.f,1.f);};
        const std::string_view kind=d.kind();
        const float rush=kind=="通勤急行"?.8f:d.departure>0?std::max({near(7.f,8.5f),.75f*near(17.f,19.f),.35f*near(20.f,22.f)}):0.f;
        value=float(level.day)+float(level.rush-level.day)*rush;
        if(kind!="普通" && kind!="各駅停車")value*=1.15f;
    }
    value+=float(d.slot*7%5-2)*3.f; // trains of a line differ a little
    return std::clamp(int(std::lround(value/5.f))*5,5,seatsOnly(d)?100:180);
}
// One to five figures, and what a passenger would notice.
inline int crowdStep(int percent){return percent<30?1:percent<60?2:percent<90?3:percent<120?4:5;}
inline const char* crowdWord(const Departure& d) {
    static constexpr const char* words[]={"空いている","座れる","立つ人もいる","混んでいる","とても混んでいる"};
    static constexpr const char* seats[]={"空席が多い","空席あり","空席は少なめ","ほぼ満席","満席"};
    return (seatsOnly(d)?seats:words)[crowdStep(crowdOf(d))-1];
}
} // namespace ot::game
