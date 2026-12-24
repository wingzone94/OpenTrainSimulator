#pragma once
#include "BranchStock.h"
#include "BranchTrack.h"
#include <string_view>
#include <cmath>

namespace ot::game::expansion {
constexpr int MSE=StockCount,RSE=StockCount+1;
// Passing trains drawn with the bodies of the Sotetsu and Tokyu tables.
struct Visitor {const char* mesh;int cars;unsigned pantographs;data::TrainSeries series;const char* leaf;double half;};
inline constexpr Visitor Visitors[]={
    {"T50504000",10,0x112,data::TrainSeries::Tokyu5050_4000,"T50504000",0.},{"T3020",8,0x52,data::TrainSeries::Tokyu3020,"T3020",0.},
    {"S20000",10,0x92,data::TrainSeries::Sotetsu20000,"S20000",1.394},{"S12000",10,0x144,data::TrainSeries::Sotetsu12000,"S12000",1.475},
    {"T5080",8,0x52,data::TrainSeries::Tokyu5080,"T3020",0.},
};
constexpr int V5050=StockCount+2,V3020=V5050+1,V20000=V5050+2,V12000=V5050+3,V5080=V5050+4;
inline const Visitor* visitor(int model){return model>=V5050 && model<V5050+int(std::size(Visitors))?&Visitors[model-V5050]:nullptr;}
struct Passing {
    Route route;
    int station;
    int model;
    int trackM; // on a continuous double line: centre of encounter, local m
    bool loop()const{return trackM==0;}
    int cars()const{if(const auto* v=visitor(model))return v->cars;return model==MSE?6:model==RSE?7:Drivers[model].cars;}
    double pitch(int i)const{
        if(model<StockCount)return Drivers[model].pitch;
        if(visitor(model))return 20.;
        const bool end=i==0 || i+1==cars();
        if(model==MSE)return i==cars()-1?20.22:20.;
        return end?20.9:i==3 || i==4?20.25:20.;
    }
    double length()const{
        double sum=0.;
        for(int i=0;i<cars();++i)sum+=pitch(i);
        return sum;
    }
    const char* maker()const{return visitor(model)?"RSO_":"RSO_B3";}
    const char* mesh()const{if(const auto* v=visitor(model))return v->mesh;return model==MSE?"MSE":model==RSE?"RSE":Drivers[model].mesh;}
    const char* board()const {
        if(visitor(model))return "Inland";
        if(model>=StockCount || fixedBoard(model))return "";
        return route==Route::Airport?"Chiba":route==Route::UnoUp?"Board":"Return";
    }
    enum Piece{Front,Middle,Power,Tail,DoubleDeck};
    Piece part(int i)const{
        if(!i)return Front;
        if(i+1==cars())return Tail;
        if(const auto* v=visitor(model))return (v->pantographs&(1u<<(cars()-1-i)))!=0?Power:Middle;
        if(model==RSE){
            // The Shinjuku-bound train is led by car 7. Cars 4 and 3
            // have two levels; a single high-deck coach follows car 6.
            if(i==3 || i==4)return DoubleDeck;
            return i==1 || i==5?Power:Middle;
        }
        if(model==MSE)return i==3 || i==4?Power:Middle;
        return (Drivers[model].pantographs&(1<<(cars()-1-i)))!=0?Power:Middle;
    }
    double at(const rail::BranchTrack& line)const{
        return loop()?line.mark(station)-10.*line.cars():line.info->offset()+trackM;
    }
};
// These are encounter points, not a claim that this rolling stock shares
// today's timetable. Each passing track remains clear of the player's path.
// The two Odakyu trains are absent from Drivers and all selectable services.
inline constexpr Passing Traffic[]={
    {Route::Gotemba,1,0,0},{Route::Gotemba,4,1,0},
    {Route::Gotemba,6,MSE,0},{Route::Gotemba,8,2,0},
    {Route::Gotemba,10,0,0},{Route::Gotemba,12,2,0},
    {Route::Gotemba,14,RSE,0},{Route::Gotemba,16,0,0},
    {Route::Negishi,-1,3,1465},{Route::Negishi,-1,4,4640},
    {Route::Negishi,-1,3,7170},{Route::Negishi,-1,5,10050},
    {Route::Negishi,-1,3,13780},{Route::Negishi,-1,4,15840},
    {Route::Negishi,-1,3,18130},{Route::Negishi,-1,3,21270},
    {Route::Uno,2,Uno115,0},{Route::Uno,3,Uno223,0},{Route::Uno,7,Uno227,0},
    {Route::Uno,9,Uno115,0},{Route::Uno,12,Uno113,0},
    {Route::UnoUp,2,Uno113,0},{Route::UnoUp,5,Uno115,0},{Route::UnoUp,7,Uno227,0},
    {Route::UnoUp,11,Uno223,0},{Route::UnoUp,12,Uno115,0},
    {Route::Abiko,2,9,0},{Route::Abiko,5,9,0},{Route::Abiko,7,9,0},
    {Route::Airport,-1,9,6230},{Route::Airport,-1,9,14320},
    {Route::Airport,-1,9,24270},
    {Route::Takasaki,-1,13,9300},{Route::Takasaki,-1,16,31800},{Route::Takasaki,-1,13,58600},{Route::Takasaki,-1,16,88400},
    {Route::Usui,-1,12,12600},{Route::Usui,-1,16,35300},
    {Route::Shinano,-1,11,9600},{Route::Shinano,-1,14,31200},{Route::Shinano,-1,12,52700},{Route::Shinano,-1,16,69400},
    {Route::Myoko,-1,11,2300},{Route::Myoko,7,14,0},{Route::Myoko,11,15,0},
    {Route::Shinetsu,-1,13,31800},{Route::Shinetsu,-1,13,88400},{Route::Shinetsu,-1,16,136700},{Route::Shinetsu,-1,11,174000},{Route::Shinetsu,63,15,0},
    {Route::EbinaOgawa,-1,V20000,3400},{Route::EbinaOgawa,-1,V12000,10100},{Route::EbinaOgawa,-1,V3020,17000},{Route::EbinaOgawa,-1,V5050,31800},
    {Route::EbinaOgawa,-1,V5080,34600},{Route::EbinaOgawa,-1,V5050,42500},{Route::EbinaOgawa,-1,V20000,66000},{Route::EbinaOgawa,-1,V5050,88500},
    {Route::ShonanOgawa,-1,V20000,4200},{Route::ShonanOgawa,-1,V3020,14200},{Route::ShonanOgawa,-1,V5050,29000},{Route::ShonanOgawa,-1,V5080,31800},
    {Route::ShonanOgawa,-1,V20000,63000},{Route::ShonanOgawa,-1,V5050,85500},
    {Route::EbinaKawagoe,-1,V20000,3400},{Route::EbinaKawagoe,-1,V12000,10100},{Route::EbinaKawagoe,-1,V5080,17000},{Route::EbinaKawagoe,-1,V12000,39500},
    {Route::EbinaKawagoe,-1,4,56800},{Route::EbinaKawagoe,-1,V12000,71900},
    {Route::ShonanKawagoe,-1,V20000,4200},{Route::ShonanKawagoe,-1,V12000,14200},{Route::ShonanKawagoe,-1,V12000,36700},{Route::ShonanKawagoe,-1,4,54000},
    {Route::ShonanKawagoe,-1,V12000,69100}
};
struct Meeting {
    const Passing* train=nullptr;
    double front=0.,speedKmh=0.;
};
// Interpolate between scheduled calls once per candidate. The opposing
// driver's clock never depends on frame rate or the player's speed. A late
// train can miss a double-track encounter. Waiting in a loop is deterministic
// after loading a save or moving directly to another stop.
inline double meetingTime(const data::ResolvedPath& path,const data::Service& service,double m){
    const auto& calls=service.calls;
    for(size_t i=1;i<calls.size();++i){
        const auto& from=calls[i-1];
        const auto& to=calls[i];
        const double l=path.cumulativeM[from.vertex],r=path.cumulativeM[to.vertex];
        if(m>r || r<=l)continue;
        return (from.depS-calls.front().depS)+(to.arrS-from.depS)*std::clamp((m-l)/(r-l),0.,1.);
    }
    return 0.;
}
inline Meeting position(const rail::BranchTrack& line,const Passing& e,double seconds){
    const double m=e.at(line);
    if(e.loop()){
        const auto plan=line.station(e.station);
        if(plan.roads<2 || plan.other==0 || 20.*line.cars()<e.length())return {};
        // Even at the ends of the approach, keep the entire consist clear
        // of the single line. The braking curve reaches zero speed smoothly.
        const double slack=20.*line.cars()-e.length();
        const double shift=slack*.5+(plan.tracks[plan.other]>8.?66.:37.);
        const double duration=std::max(22.,3.*shift/11.);
        const double p=std::clamp((seconds+duration*.79)/duration,0.,1.);
        const double nose=m-.5*e.length()+shift*(1.-2.*p*p*(3.-2.*p));
        return {&e,nose,3.6*12.*p*(1.-p)*shift/duration};
    }
    const double speed=line.kind()==Route::Negishi?51.:77.;
    return {&e,m-seconds*speed/3.6,speed};
}
inline Meeting encounter(const rail::BranchTrack& line,const data::ResolvedPath& path,
                         const data::Service& service,double head,uint64_t tick){
    if(!line.at(head) || service.calls.size()<2)return {};
    for(const auto& e:Traffic){
        if(e.route!=line.kind())continue;
        const double m=e.at(line);
        if(e.loop() && std::abs(m-head)>1470.)continue;
        const auto hit=position(line,e,tick/60.-meetingTime(path,service,m));
        if(!hit.train || hit.front>head+905. || hit.front+e.length()<head-318.)continue;
        if(!e.loop() && (hit.front<line.info->offset() ||
           hit.front+e.length()>path.totalLengthM ||
           (e.route==Route::Airport && hit.front+e.length()>30850.+line.info->offset())))continue;
        return hit;
    }
    return {};
}
} // namespace ot::game::expansion
