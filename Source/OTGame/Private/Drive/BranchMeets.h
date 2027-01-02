#pragma once
#include "BranchStock.h"
#include "BranchServices.h"
#include "BranchTrack.h"
#include "CarLayout.h"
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
// Goods trains: one engine and a row of equal wagons. Engine lengths and the
// wagons' are published figures. The number of wagons is a round choice below
// the longest trains filmed (22 container wagons, 17 tank wagons).
struct Freight {const char* engine;double engineM;const char* wagon;double wagonM;int wagons;};
inline constexpr Freight Freights[]={
    {"F210",18.2,"Koki",20.4,20},{"F210",18.2,"Taki",13.57,16},{"F510",19.8,"Koki",20.4,20},
    {"H200",25.,"Taki",13.57,17},{"H200",25.,"Koki",20.4,16},{"F64",18.6,"Koki",20.4,14},
};
constexpr int Boxes210=V5080+1,Tanks210=Boxes210+1,Boxes510=Boxes210+2,Tanks200=Boxes210+3,Boxes200=Boxes210+4,Boxes64=Boxes210+5;
inline const Freight* goods(int model){return model>=Boxes210 && model<Boxes210+int(std::size(Freights))?&Freights[model-Boxes210]:nullptr;}
enum class MeetEra {Any,Current,Earlier};
struct Passing {
    Route route;
    int station;
    int model;
    int trackM; // on a continuous double line: centre of encounter, local m
    MeetEra era=MeetEra::Any;
    constexpr bool loop()const{return trackM==0;}
    // The E131 met between Abiko and Narita runs as a three-car set. The set the
    // player drives and the ones met towards Chiba keep two cars.
    constexpr bool abikoE131()const{return route==Route::Abiko && model>=0 && model<StockCount && Drivers[model].series==data::TrainSeries::SeriesE131_0;}
    int cars()const{if(abikoE131())return 3;if(const auto* g=goods(model))return 1+g->wagons;if(const auto* v=visitor(model))return v->cars;return model==MSE?6:model==RSE?7:Drivers[model].cars;}
    double pitch(int i)const{
        if(greens(i))return TokaidoGreen.pitch;
        if(model<StockCount)return carPitch(Drivers[model],i);
        if(visitor(model))return 20.;
        if(const auto* g=goods(model))return i?g->wagonM:g->engineM;
        const bool end=i==0 || i+1==cars();
        if(model==MSE)return i==cars()-1?20.22:20.;
        return end?20.9:i==3 || i==4?20.25:20.;
    }
    double length()const{
        double sum=0.;
        for(int i=0;i<cars();++i)sum+=pitch(i);
        return sum;
    }
    // The 321 arriving from the west leads with powered cab car 7.
    bool powered321Cab(bool priorContent=false)const{
        return !priorContent && model==stock(data::TrainSeries::Series321) && route==Route::TokaidoKansai;
    }
    const char* maker()const{return visitor(model)?"RSO_":"RSO_B3";}
    const char* mesh(int piece=0)const{if(const auto* g=goods(model))return piece==Front?g->engine:g->wagon;if(const auto* v=visitor(model))return v->mesh;return model==MSE?"MSE":model==RSE?"RSE":Drivers[model].mesh;}
    // These are fixed local encounters, including those seen by the
    // Musashino-go on the shared track. Never copy the player's destination.
    const char* coastalBoard()const{
        if(model<0 || model>=StockCount)return "";
        const auto series=Drivers[model].series;
        const int dir=coastalDirection(route,series);
        if(!dir)return "";
        using T=data::TrainSeries;
        if(series==T::Series205_Musashino || series==T::Series209_Musashino || series==T::SeriesE231_Musashino){
            if(dir>0)return "Fuchu";
            if(route==Route::PilotZ8)return "Tokyo";
            if(route==Route::PilotZD)return "Makuhari";
            return "Nishi";
        }
        return dir>0?"Soga":"Tokyo";
    }
    const char* coastalBadge()const{
        return model==stock(data::TrainSeries::SeriesE233_5000)?"K5L":mesh();
    }
    const char* board(bool priorContent=false)const {
        if(!priorContent && *coastalBoard())return coastalBoard();
        if(visitor(model))return route==Route::ToyokoDown?"Shibuya":route==Route::ToyokoUp?"Motomachi":route==Route::MeguroDown?"Meguro":route==Route::MeguroUp?"Hiyoshi":"Inland";
        if(model>=StockCount || pilot(route) || fixedBoard(model))return "";
        if(route==Route::TokaidoEast)return "Tokyo";
        if(const char* sign=citySign(route,"",Drivers[model].series,true);*sign)return sign;
        return route==Route::Airport?"Chiba":route==Route::UnoUp?"Board":"Return";
    }
    // Tokyo-bound E231 and E233: car 10 leads, so car 5 comes before car 4.
    bool greens(int i)const{return tokaidoGreen(model) && (i==5 || i==6);}
    enum Piece{Front,Middle,Power,Tail,DoubleDeck,Green4=7,Green5=8,GreenDoor=9,Idle=10,SparePower,Pieces};
    bool sunrise()const{return model==stock(data::TrainSeries::Series285);}
    // These cooked bodies reuse two otherwise unused instance slots on the
    // seven-car 285. No extra components are allocated on any other route.
    const char* doubleDeckRole()const{return sunrise()?"Deluxe":"Upper";}
    const char* extraPowerRole()const{return sunrise()?"Nobi":"PanSpare";}
    bool reverseSleeperCoach(int i,bool priorContent=false)const{
        return !priorContent && sunrise() && sunriseCoachReversed(i,route==Route::TokaidoEast);
    }
    bool m600()const{return model==stock(data::TrainSeries::Odakyu60000);}
    // Opposing traffic runs towards Odawara on the player's up route.
    M600Body opposingM600(int i)const{return m600Body(i,route==Route::OdakyuUp);}
    Piece part(int i,bool priorContent=false)const{
        if(!i)return Front;
        if(i+1==cars())return Tail;
        if(!priorContent && sunrise()){
            // The opposing train on Tokyo -> Atami leads with car 7.
            switch(sunriseNumber(i,route==Route::TokaidoEast)){
            case 3:return Power;
            case 4:return DoubleDeck;
            case 5:return SparePower;
            default:return Middle;
            }
        }
        if(const auto* g=goods(model))return g->wagonM<20.?Middle:i%7==4?DoubleDeck:i%3==0?Power:Middle;
        // Only fixed sets appear here. Honda portions use carLayout().
        if(!priorContent && model>=0 && model<StockCount){
            const auto series=Drivers[model].series;
            const int direction=coastalDirection(route,series);
            if(direction){
                const int number=direction<0?i+1:cars()-i;
                if(!(Drivers[model].pantographs&(1<<(number-1))))return Middle;
                return series==data::TrainSeries::SeriesE233_5000 && number==5?SparePower:Power;
            }
        }
        if(m600() && !priorContent){
            const auto body=opposingM600(i);
            return body.joint?Idle:body.collector?Power:Middle;
        }
        if(greens(i))return i==6?Green4:Green5;
        if(model==stock(data::TrainSeries::Series201_Yamatoji) && (route==Route::PilotZI || route==Route::PilotZJ))
            return yamatojiCollector(i,route==Route::PilotZJ)?Power:Middle;
        // Westbound Tozai visitors lead with real car 10 (unitNumber 1).
        if(tokaidoGreen(model) || (model>=0 && model<StockCount && (route==Route::TozaiThrough || route==Route::ToyoThrough)))
            return (Drivers[model].pantographs&(1<<i))!=0?Power:Middle;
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
        return loop()?line.mark(station)-10.*line.cars():line.inherited+trackM;
    }
};
// Store each pair against the actual corridor, including the reversed
// station list. Invalid references fail at compile time in the table below.
constexpr Passing regionalMeet(Route r,data::TrainSeries series,std::string_view a,std::string_view b,MeetEra era){
    const auto& c=Pilots[int(r)-int(Route::PilotZ0)];
    for(int i=0;i+1<c.count;++i){
        if(b.empty()){
            if(i && a==c.stops[i].name)return {r,i,stock(series),0,era};
        }else if((a==c.stops[i].name && b==c.stops[i+1].name) ||
                 (b==c.stops[i].name && a==c.stops[i+1].name)){
            return {r,i,stock(series),(c.stops[i].m+c.stops[i+1].m)/2,era};
        }
    }
    return {r,-1,-1,-1,era};
}
inline MeetEra regionalEra(const Working* w){
    if(!w || w->model<0 || w->model>=StockCount)return MeetEra::Any;
    using T=data::TrainSeries;
    switch(Drivers[w->model].series){
        case T::Series103_Keiyo:case T::Series201_Keiyo:case T::Series205_Keiyo:
        case T::Series205_Musashino:case T::Series201_Yamatoji:case T::SeriesKiHa52:
        case T::Series475:case T::Series413:case T::Series415_800:case T::Series485:
        case T::Series489:case T::SeriesEF81_24:return MeetEra::Earlier;
        default:return MeetEra::Current;
    }
}
// These are encounter points, not a claim that this rolling stock shares
// today's timetable. Each passing track remains clear of the player's path.
// The two Odakyu trains are absent from Drivers and all selectable services.
inline constexpr Passing Traffic[]={
    {Route::Gotemba,1,0,0},{Route::Gotemba,4,stock(data::TrainSeries::SeriesE231_1000),0},
    {Route::Gotemba,6,MSE,0},{Route::Gotemba,8,2,0},
    {Route::Gotemba,10,0,0},{Route::Gotemba,12,stock(data::TrainSeries::SeriesE233_3000),0},
    {Route::Gotemba,14,RSE,0},{Route::Gotemba,16,1,0},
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
    {Route::AsamaUp,-1,16,5200},{Route::AsamaUp,-1,12,33500},{Route::AsamaUp,-1,13,68500},{Route::AsamaUp,-1,16,98000},
    {Route::Usui,-1,12,12600},{Route::Usui,-1,16,35300},
    {Route::Shinano,-1,11,9600},{Route::Shinano,-1,14,31200},{Route::Shinano,-1,12,52700},{Route::Shinano,-1,16,69400},
    {Route::Myoko,-1,11,2300},{Route::Myoko,7,14,0},{Route::Myoko,11,15,0},
    {Route::Shinetsu,-1,13,31800},{Route::Shinetsu,-1,13,88400},{Route::Shinetsu,-1,16,136700},{Route::Shinetsu,-1,11,174000},{Route::Shinetsu,63,15,0},
    {Route::EbinaOgawa,-1,V20000,3400},{Route::EbinaOgawa,-1,V12000,10100},{Route::EbinaOgawa,-1,V3020,17000},{Route::EbinaOgawa,-1,V5050,31800},
    {Route::EbinaOgawa,-1,V5080,34600},{Route::EbinaOgawa,-1,V5050,42500},{Route::EbinaOgawa,-1,V20000,66000},{Route::EbinaOgawa,-1,V5050,88500},
    {Route::ShonanOgawa,-1,V20000,4200},{Route::ShonanOgawa,-1,V3020,14200},{Route::ShonanOgawa,-1,V5050,29000},{Route::ShonanOgawa,-1,V5080,31800},
    {Route::EbinaOgawa,-1,stock(data::TrainSeries::Tokyu5050_Renewal),38600},{Route::ShonanOgawa,-1,stock(data::TrainSeries::Tokyu5050_Renewal),35800},
    {Route::ShonanOgawa,-1,V20000,63000},{Route::ShonanOgawa,-1,V5050,85500},
    {Route::EbinaKawagoe,-1,V20000,3400},{Route::EbinaKawagoe,-1,V12000,10100},{Route::EbinaKawagoe,-1,V5080,17000},{Route::EbinaKawagoe,-1,V12000,39500},
    {Route::EbinaKawagoe,-1,4,56800},{Route::EbinaKawagoe,-1,V12000,71900},
    {Route::ShonanKawagoe,-1,V20000,4200},{Route::ShonanKawagoe,-1,V12000,14200},{Route::ShonanKawagoe,-1,V12000,36700},{Route::ShonanKawagoe,-1,4,54000},
    {Route::ShonanKawagoe,-1,V12000,69100},
    // Limited expresses, on the sections where the real ones run.
    {Route::TokaidoEast,-1,stock(data::TrainSeries::Series373),71000},
    {Route::TokaidoEast,-1,stock(data::TrainSeries::Series285),94500},
    {Route::TokaidoNagoya,-1,stock(data::TrainSeries::SeriesHC85),129000},
    {Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series383),160000},
    {Route::TokaidoKansai,-1,stock(data::TrainSeries::SeriesHOT7000),139500},
    {Route::TokaidoKansai,-1,stock(data::TrainSeries::SeriesHC85),88500},
    {Route::TokaidoEast,-1,stock(data::TrainSeries::Series211_3000),9200},{Route::TokaidoEast,-1,stock(data::TrainSeries::Series113_Shonan),24300},{Route::TokaidoEast,-1,stock(data::TrainSeries::SeriesE257_2000),43500},{Route::TokaidoEast,-1,stock(data::TrainSeries::Series215),61000},{Route::TokaidoEast,-1,stock(data::TrainSeries::Series185),79500},{Route::TokaidoEast,-1,stock(data::TrainSeries::Series211_3000),96800},
    {Route::TokaidoEast,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),16300},{Route::TokaidoEast,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),52600},{Route::TokaidoEast,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),86900},
    {Route::TokaidoShizuoka,-1,stock(data::TrainSeries::Series211_5000),21500},{Route::TokaidoShizuoka,-1,stock(data::TrainSeries::Series313_5000),47800},{Route::TokaidoShizuoka,-1,stock(data::TrainSeries::Series115_Shonan),71000},{Route::TokaidoShizuoka,-1,stock(data::TrainSeries::Series211_5000),94000},{Route::TokaidoShizuoka,-1,stock(data::TrainSeries::Series313_3000),121000},{Route::TokaidoShizuoka,-1,stock(data::TrainSeries::Series313_5000),140500},
    {Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series311),19200},{Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series313_5000),57000},{Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series211_5000),88000},{Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series313_5000),112500},{Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series311),145000},{Route::TokaidoNagoya,-1,stock(data::TrainSeries::Series313_5000),171000},
    {Route::TokaidoKansai,-1,stock(data::TrainSeries::Series223_2000),17500},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series225_0),43000},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series221),61200},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series321),79000},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series207),97000},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series223_2000),117000},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series321),131500},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series225_0),147000},{Route::TokaidoKansai,-1,stock(data::TrainSeries::Series113_Kansai),181000},
    {Route::SanyoHimeji,-1,Uno115,12800},{Route::SanyoHimeji,-1,stock(data::TrainSeries::Series223_2000),34500},{Route::SanyoHimeji,-1,Uno113,68000},
    {Route::SanyoOkayama,-1,Uno113,21500},{Route::SanyoOkayama,-1,Uno115,55000},{Route::SanyoOkayama,-1,Uno227,101500},{Route::SanyoOkayama,-1,Uno227,142500},
    {Route::SanyoHiroshima,-1,Uno227,17000},{Route::SanyoHiroshima,-1,Uno115,58000},{Route::SanyoHiroshima,-1,Uno115,111500},{Route::SanyoHiroshima,-1,Uno115,165000},{Route::SanyoHiroshima,-1,Uno115,208500},
    {Route::TsurumiMain,-1,stock(data::TrainSeries::SeriesE131_1000),1200},{Route::TsurumiMain,-1,stock(data::TrainSeries::SeriesE131_1000),4000},
    {Route::TsurumiSea,-1,stock(data::TrainSeries::SeriesE131_1000),2050},
    {Route::SagamiLine,3,stock(data::TrainSeries::SeriesE131_500),0},{Route::SagamiLine,7,stock(data::TrainSeries::SeriesE131_500),0},{Route::SagamiLine,11,stock(data::TrainSeries::SeriesE131_500),0},{Route::SagamiLine,14,stock(data::TrainSeries::SeriesE131_500),0},
    {Route::KoseiLine,-1,stock(data::TrainSeries::Series223_2000),13500},{Route::KoseiLine,-1,stock(data::TrainSeries::Series113_Kansai),31500},{Route::KoseiLine,-1,stock(data::TrainSeries::Series225_0),48500},{Route::KoseiLine,-1,stock(data::TrainSeries::Series221),64500},
    {Route::YamatojiLine,-1,stock(data::TrainSeries::Series221),6500},{Route::YamatojiLine,-1,stock(data::TrainSeries::Series113_Kansai),16500},{Route::YamatojiLine,-1,stock(data::TrainSeries::Series221),27500},{Route::YamatojiLine,-1,stock(data::TrainSeries::Series207),36000},
    {Route::JohokuLine,-1,stock(data::TrainSeries::SeriesKiHa11_300),5600},
    {Route::FreightFujisawa,-1,4,2300},{Route::FreightFujisawa,-1,V12000,14600},{Route::FreightFujisawa,-1,stock(data::TrainSeries::Series215),25200},{Route::FreightFujisawa,-1,stock(data::TrainSeries::Series185),43800},{Route::FreightFujisawa,-1,stock(data::TrainSeries::Series211_3000),50200},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::SeriesE233_1000),5200},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::Series209_500_Keihin),17300},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::SeriesE233_1000),29800},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::SeriesE233_1000),39700},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::Series209_500_Keihin),52600},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::SeriesE233_1000),63500},
    {Route::KeihinTohoku,-1,stock(data::TrainSeries::Series209_500_Keihin),74300},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::SeriesE233_1000),5200},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::Series209_500_Keihin),17300},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::Series209_Keihin),29800},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::SeriesE233_1000),39700},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::Series209_500_Keihin),52600},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::SeriesE233_1000),63500},
    {Route::KeihinRefresh,-1,stock(data::TrainSeries::Series209_500_Keihin),74300},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::SeriesE233_1000),4900},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::Series209_500_Keihin),16500},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::SeriesE233_1000),28400},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::SeriesE233_1000),41700},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::Series209_500_Keihin),52300},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::SeriesE233_1000),63900},
    {Route::KeihinNorth,-1,stock(data::TrainSeries::SeriesE233_1000),75500},
    {Route::YamanoteOuter,-1,stock(data::TrainSeries::SeriesE235_0),3900},
    {Route::YamanoteOuter,-1,stock(data::TrainSeries::SeriesE231_500),12600},
    {Route::YamanoteOuter,-1,stock(data::TrainSeries::SeriesE235_0),21500},
    {Route::YamanoteOuter,-1,stock(data::TrainSeries::Series205_Yamanote),29300},
    {Route::YamanoteInner,-1,stock(data::TrainSeries::SeriesE231_500),3900},
    {Route::YamanoteInner,-1,stock(data::TrainSeries::SeriesE231_500),12600},
    {Route::YamanoteInner,-1,stock(data::TrainSeries::SeriesE231_500),21500},
    {Route::YamanoteInner,-1,stock(data::TrainSeries::Series205_Yamanote),29300},
    {Route::YamanoteRefresh,-1,stock(data::TrainSeries::SeriesE231_500),3900},
    {Route::YamanoteRefresh,-1,stock(data::TrainSeries::SeriesE231_500),12600},
    {Route::YamanoteRefresh,-1,stock(data::TrainSeries::SeriesE231_500),21500},
    {Route::YamanoteRefresh,-1,stock(data::TrainSeries::Series205_Yamanote),29300},
    {Route::YokohamaLine,-1,stock(data::TrainSeries::SeriesE233_6000),5600},
    {Route::YokohamaLine,-1,stock(data::TrainSeries::Series205_Yokohama),16300},
    {Route::YokohamaLine,-1,stock(data::TrainSeries::SeriesE233_6000),27100},
    {Route::YokohamaLine,-1,stock(data::TrainSeries::SeriesE233_6000),38600},
    {Route::ChuoRapid,-1,stock(data::TrainSeries::SeriesE233_0),5200},
    {Route::ChuoRapid,-1,stock(data::TrainSeries::Series201),19200},
    {Route::ChuoRapid,-1,stock(data::TrainSeries::SeriesE353),29900},
    {Route::ChuoRapid,-1,stock(data::TrainSeries::SeriesE233_0),40200},
    {Route::ChuoRapid,-1,stock(data::TrainSeries::SeriesE257_0),50300},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::SeriesE233_0),12200},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::Series201),36700},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::Series211_Nagano),72300},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::SeriesE257_0),104700},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::Series115_Nagano),142300},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::SeriesE353),182000},
    {Route::ChuoExpress,-1,stock(data::TrainSeries::Series211_Nagano),228300},
    {Route::ChuoEast,-1,stock(data::TrainSeries::SeriesE131_200),19200},
    {Route::ChuoEast,-1,stock(data::TrainSeries::SeriesE353),39700},
    {Route::ChuoEast,-1,stock(data::TrainSeries::Series115_Nagano),57300},
    {Route::ChuoEast,-1,stock(data::TrainSeries::SeriesE257_0),74300},
    {Route::ChuoKofu,-1,stock(data::TrainSeries::Series211_Nagano),8200},
    {Route::ChuoKofu,-1,stock(data::TrainSeries::SeriesE353),30300},
    {Route::ChuoKofu,-1,stock(data::TrainSeries::Series115_Nagano),51200},
    {Route::ChuoKofu,-1,stock(data::TrainSeries::SeriesE257_0),82300},
    {Route::ShinonoiLine,-1,stock(data::TrainSeries::Series211_Nagano),5300},
    {Route::ShinonoiLine,-1,stock(data::TrainSeries::Series383),24300},
    {Route::ShinonoiLine,-1,stock(data::TrainSeries::Series115_Nagano),71800},
    {Route::ChuoWest,-1,stock(data::TrainSeries::Series315_3000),5800},
    {Route::ChuoWest,-1,stock(data::TrainSeries::Series313_5000),21900},
    {Route::ChuoWest,-1,stock(data::TrainSeries::Series383),47700},
    {Route::ChuoWest,-1,stock(data::TrainSeries::Series315_3000),70300},
    {Route::ChuoKiso,-1,stock(data::TrainSeries::Series383),6200},
    {Route::ChuoKiso,-1,stock(data::TrainSeries::Series313_3000),49700},
    {Route::ChuoKiso,-1,stock(data::TrainSeries::Series315_3000),88700},
    {Route::OmeLine,-1,stock(data::TrainSeries::SeriesE233_0),4400},
    {Route::OmeLine,-1,stock(data::TrainSeries::Series201),11900},
    {Route::OkutamaLine,4,stock(data::TrainSeries::SeriesE233_0_Four),0},
    {Route::OkutamaLine,9,stock(data::TrainSeries::SeriesE233_0_Four),0},
    {Route::ChuoLocal,-1,stock(data::TrainSeries::SeriesE231_0),5900},
    {Route::ChuoLocal,-1,stock(data::TrainSeries::SeriesE235_Sobu),18600},
    {Route::ChuoLocal,-1,stock(data::TrainSeries::Series209_500),33300},
    {Route::ChuoLocal,-1,stock(data::TrainSeries::SeriesE231_900),48300},
    {Route::TozaiThrough,-1,stock(data::TrainSeries::SeriesE231_800),5900},
    {Route::TozaiThrough,-1,stock(data::TrainSeries::Metro15000),17300},
    {Route::TozaiThrough,-1,stock(data::TrainSeries::Metro05),27300},
    {Route::TozaiThrough,-1,stock(data::TrainSeries::Metro07),37300},
    {Route::ToyoThrough,-1,stock(data::TrainSeries::SeriesE231_800),5900},
    {Route::ToyoThrough,-1,stock(data::TrainSeries::Metro15000),17300},
    {Route::ToyoThrough,-1,stock(data::TrainSeries::Metro05),27300},
    {Route::ToyoThrough,-1,stock(data::TrainSeries::Metro07),37300},
    {Route::ToyoThrough,-1,stock(data::TrainSeries::Toyo2000),46500},
    {Route::NambuBranch,2,stock(data::TrainSeries::SeriesE127_0),0},
    {Route::SagamiHachioji,3,stock(data::TrainSeries::SeriesE131_500),0},
    {Route::SagamiHachioji,7,stock(data::TrainSeries::SeriesE131_500),0},
    {Route::SagamiHachioji,11,stock(data::TrainSeries::SeriesE131_500),0},
    {Route::SagamiHachioji,14,stock(data::TrainSeries::SeriesE131_500),0},
    {Route::OgakiUp,-1,stock(data::TrainSeries::Series311),8300},
    {Route::OgakiUp,-1,stock(data::TrainSeries::Series223_2000),25200},
    {Route::MeguroDown,-1,V3020,3000},{Route::MeguroDown,-1,V5080,5900},{Route::MeguroDown,-1,V3020,9900},
    {Route::MeguroUp,-1,V5080,2200},{Route::MeguroUp,-1,V3020,6100},{Route::MeguroUp,-1,V5080,9500},
    {Route::ToyokoDown,-1,stock(data::TrainSeries::Metro17000),8000},{Route::ToyokoDown,-1,stock(data::TrainSeries::Tobu50070),14900},{Route::ToyokoDown,-1,stock(data::TrainSeries::Seibu40000),18200},
    {Route::ToyokoUp,-1,stock(data::TrainSeries::Seibu6000),9400},{Route::ToyokoUp,-1,stock(data::TrainSeries::Tokyu5050),14000},{Route::ToyokoUp,-1,stock(data::TrainSeries::Metro10000),20800},
    {Route::ToyokoDown,-1,V5050,4800},{Route::ToyokoDown,-1,V5050,11500},{Route::ToyokoDown,-1,stock(data::TrainSeries::Tokyu5050_Renewal),16700},{Route::ToyokoDown,-1,stock(data::TrainSeries::Tobu9000),21800},
    {Route::ToyokoOldDown,-1,stock(data::TrainSeries::Tokyu5050_Renewal),4800},{Route::ToyokoOldDown,-1,stock(data::TrainSeries::Tokyu5050),11500},{Route::ToyokoOldDown,-1,stock(data::TrainSeries::Tokyu5050_Renewal),16700},{Route::ToyokoOldDown,-1,stock(data::TrainSeries::Tokyu5050_Renewal),21600},
    {Route::ToyokoOldUp,-1,stock(data::TrainSeries::Tokyu5050_Renewal),4700},{Route::ToyokoOldUp,-1,stock(data::TrainSeries::Tokyu5050),9800},{Route::ToyokoOldUp,-1,stock(data::TrainSeries::Tokyu5050_Renewal),15000},{Route::ToyokoOldUp,-1,stock(data::TrainSeries::Tokyu5050_Renewal),21500},
    {Route::ToyokoUp,-1,V5050,6700},{Route::ToyokoUp,-1,stock(data::TrainSeries::Tokyu5050_Renewal),11700},{Route::ToyokoUp,-1,stock(data::TrainSeries::Metro17000_8),17000},{Route::ToyokoUp,-1,V5050,23500},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu4000),4200},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu4000),15300},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu60000),26800},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu4000),38700},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu4000),52400},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu4000),66300},
    {Route::OdakyuDown,-1,stock(data::TrainSeries::Odakyu60000),76500},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu4000),6900},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu60000),17200},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu4000),30500},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu4000),43600},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu60000),55900},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu4000),67700},
    {Route::OdakyuUp,-1,stock(data::TrainSeries::Odakyu4000),77800},
    {Route::EnoshimaDown,-1,stock(data::TrainSeries::Odakyu3000),4100},
    {Route::EnoshimaDown,-1,stock(data::TrainSeries::Odakyu3000),12400},
    {Route::EnoshimaDown,-1,stock(data::TrainSeries::Odakyu3000),19300},
    {Route::EnoshimaUp,-1,stock(data::TrainSeries::Odakyu3000),3700},
    {Route::EnoshimaUp,-1,stock(data::TrainSeries::Odakyu3000),10900},
    {Route::EnoshimaUp,-1,stock(data::TrainSeries::Odakyu3000),18800},
    {Route::EnoshimaSea,-1,stock(data::TrainSeries::Odakyu3000),2300},
    {Route::EnoshimaBack,-1,stock(data::TrainSeries::Odakyu3000),2200},
    {Route::TamaDown,-1,stock(data::TrainSeries::Odakyu4000),3300},
    {Route::TamaDown,-1,stock(data::TrainSeries::Odakyu4000),8100},
    {Route::TamaUp,-1,stock(data::TrainSeries::Odakyu4000),2600},
    {Route::TamaUp,-1,stock(data::TrainSeries::Odakyu4000),7400},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::Metro16000),3900},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::SeriesE233_2000),11300},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::Metro16000),17900},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::Odakyu4000),25100},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::SeriesE233_2000),33900},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::Metro16000),42300},
    {Route::ChiyodaJoban,-1,stock(data::TrainSeries::SeriesE233_2000),49800},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::SeriesE233_2000),4700},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::Metro16000),11700},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::Odakyu4000),20400},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::SeriesE233_2000),28400},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::Metro16000),35700},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::Metro16000),43200},
    {Route::JobanChiyoda,-1,stock(data::TrainSeries::SeriesE233_2000),49900},
    {Route::JobanDown,-1,stock(data::TrainSeries::SeriesE231_Joban),7300},
    {Route::JobanDown,-1,Boxes510,15400},
    {Route::JobanDown,-1,stock(data::TrainSeries::SeriesE231_Joban),23600},
    {Route::JobanDown,-1,stock(data::TrainSeries::SeriesE231_Joban),34500},
    {Route::JobanUp,-1,stock(data::TrainSeries::SeriesE231_Joban),5200},
    {Route::JobanUp,-1,stock(data::TrainSeries::SeriesE231_Joban),16100},
    {Route::JobanUp,-1,Boxes510,24200},
    {Route::JobanUp,-1,stock(data::TrainSeries::SeriesE231_Joban),32400},
    {Route::ShonanShinjuku,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),6900},
    {Route::ShonanShinjuku,-1,Boxes210,24300},
    {Route::ShonanShinjuku,-1,Tanks200,36600},
    {Route::ShonanShinjuku,-1,Boxes210,47900},
    {Route::ShonanShinjuku,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),59400},
    {Route::ShonanShinjuku,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),75200},
    {Route::ShonanShinjuku,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),84200},
    {Route::ShonanShinjukuUp,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),4500},
    {Route::ShonanShinjukuUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),18400},
    {Route::ShonanShinjukuUp,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),29500},
    {Route::ShonanShinjukuUp,-1,Boxes210,40300},
    {Route::ShonanShinjukuUp,-1,Tanks200,52600},
    {Route::ShonanShinjukuUp,-1,Boxes210,64000},
    {Route::ShonanShinjukuUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),81800},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),4300},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),12700},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::SeriesE257_2000),24100},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),35300},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::Series251),48900},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),61500},
    {Route::ShonanTokyo,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),75900},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),4600},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),18200},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),30400},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::Series183),43600},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::SeriesE257_2000),55200},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),66500},
    {Route::ShonanTokyoUp,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),78200},
    {Route::ShonanSobuUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),4600},
    {Route::ShonanSobuUp,-1,stock(data::TrainSeries::SeriesE233_3000_Ten),18200},
    {Route::ShonanSobuUp,-1,stock(data::TrainSeries::SeriesE231_1000_Ten),30400},
    {Route::ShonanSobuUp,-1,Boxes210,40300},
    {Route::ShonanSobuUp,-1,Tanks200,52600},
    {Route::ShonanSobuUp,-1,Boxes210,64000},
    // Goods trains, only where they share these tracks today or did until lately.
    // East of Odawara the Tokaido Line has separate goods tracks.
    {Route::EbinaKawagoe,-1,Boxes210,24500},{Route::EbinaKawagoe,-1,Boxes210,30200},{Route::EbinaKawagoe,-1,Tanks200,33800},
    {Route::ShonanKawagoe,-1,Boxes210,21700},{Route::ShonanKawagoe,-1,Boxes210,27400},{Route::ShonanKawagoe,-1,Tanks200,31000},
    {Route::FreightFujisawa,-1,Tanks200,20500},{Route::FreightFujisawa,-1,Boxes210,29800},{Route::FreightFujisawa,-1,Boxes210,37500},
    {Route::TokaidoEast,-1,Boxes210,91500},{Route::TokaidoEast,-1,Boxes210,101500},
    {Route::TokaidoShizuoka,-1,Boxes210,12500},{Route::TokaidoShizuoka,-1,Boxes210,33500},{Route::TokaidoShizuoka,-1,Boxes210,59000},{Route::TokaidoShizuoka,-1,Boxes210,83500},{Route::TokaidoShizuoka,-1,Boxes210,107500},{Route::TokaidoShizuoka,-1,Boxes210,130500},{Route::TokaidoShizuoka,-1,Boxes210,146500},
    {Route::TokaidoNagoya,-1,Boxes210,9000},{Route::TokaidoNagoya,-1,Boxes210,38500},{Route::TokaidoNagoya,-1,Boxes210,68000},{Route::TokaidoNagoya,-1,Boxes210,99000},{Route::TokaidoNagoya,-1,Boxes210,122500},{Route::TokaidoNagoya,-1,Boxes510,137500},{Route::TokaidoNagoya,-1,Boxes510,151000},{Route::TokaidoNagoya,-1,Boxes210,165500},{Route::TokaidoNagoya,-1,Boxes210,180000},
    {Route::TokaidoKansai,-1,Boxes210,8500},{Route::TokaidoKansai,-1,Boxes210,30500},{Route::TokaidoKansai,-1,Boxes210,52500},{Route::TokaidoKansai,-1,Boxes510,73500},{Route::TokaidoKansai,-1,Boxes210,92500},{Route::TokaidoKansai,-1,Boxes210,123500},{Route::TokaidoKansai,-1,Boxes210,158000},{Route::TokaidoKansai,-1,Boxes210,171500},{Route::TokaidoKansai,-1,Boxes210,190500},
    {Route::SanyoHimeji,-1,Boxes210,22500},{Route::SanyoHimeji,-1,Boxes210,50000},{Route::SanyoHimeji,-1,Boxes210,78500},
    {Route::SanyoOkayama,-1,Boxes210,10500},{Route::SanyoOkayama,-1,Boxes210,37500},{Route::SanyoOkayama,-1,Boxes210,75500},{Route::SanyoOkayama,-1,Boxes210,119500},{Route::SanyoOkayama,-1,Boxes210,151500},
    {Route::SanyoHiroshima,-1,Boxes210,36500},{Route::SanyoHiroshima,-1,Boxes210,86000},{Route::SanyoHiroshima,-1,Boxes210,138500},{Route::SanyoHiroshima,-1,Boxes210,187500},
    {Route::KoseiLine,-1,Boxes510,22000},{Route::KoseiLine,-1,Boxes510,40500},{Route::KoseiLine,-1,Boxes510,57000},{Route::KoseiLine,-1,Boxes510,72000},
    {Route::Takasaki,-1,Tanks200,41500},{Route::Takasaki,-1,Boxes210,73500},{Route::Takasaki,-1,Tanks210,96000},
    {Route::Shinetsu,-1,Tanks200,41500},{Route::Shinetsu,-1,Boxes210,73500},{Route::Shinetsu,-1,Tanks210,96000},{Route::Shinetsu,-1,Tanks200,198500},
    {Route::AsamaUp,-1,Tanks210,50500},{Route::AsamaUp,-1,Tanks200,81500},{Route::AsamaUp,-1,Boxes210,109000},
    {Route::Shinano,-1,Tanks200,60800},
    {Route::Negishi,-1,Tanks200,17000},
    {Route::KeihinTohoku,-1,Tanks200,65100},
    {Route::KeihinRefresh,-1,Tanks200,65100},
    {Route::KeihinNorth,-1,Tanks200,18700},
    {Route::YokohamaLine,-1,Tanks200,22000},{Route::YokohamaLine,-1,Tanks200,33000},
    {Route::ChuoRapid,-1,Tanks200,45200},
    {Route::ChuoExpress,-1,Tanks200,45200},{Route::ChuoExpress,-1,Tanks200,88500},{Route::ChuoExpress,-1,Boxes200,122000},{Route::ChuoExpress,-1,Tanks200,160500},{Route::ChuoExpress,-1,Boxes200,192000},{Route::ChuoExpress,-1,Tanks200,215000},
    {Route::ChuoEast,-1,Tanks200,9000},{Route::ChuoEast,-1,Boxes200,30500},{Route::ChuoEast,-1,Tanks200,49000},{Route::ChuoEast,-1,Tanks200,66000},
    {Route::ChuoKofu,-1,Tanks200,18500},{Route::ChuoKofu,-1,Boxes200,41000},{Route::ChuoKofu,-1,Tanks200,91500},
    {Route::ShinonoiLine,-1,Boxes64,9500},
    {Route::ChuoWest,-1,Tanks200,14000},{Route::ChuoWest,-1,Boxes64,33500},{Route::ChuoWest,-1,Tanks200,59000},
    {Route::ChuoKiso,-1,Boxes64,15000},{Route::ChuoKiso,-1,Tanks200,43500},{Route::ChuoKiso,-1,Boxes64,70000},
    {Route::Airport,-1,Boxes210,10300},{Route::Airport,-1,Boxes210,20000},
    {Route::OgakiUp,-1,Boxes510,13500},{Route::OgakiUp,-1,Boxes210,31000},
#include "ThroughMeets.inl"
#include "RegionalMeets.inl"
};
static_assert([]{
    for(const auto& e:Traffic)if(pilot(e.route) &&
        (e.station<0 || e.model<0 || e.model>=StockCount || e.trackM<0 ||
         (!e.loop() && pilotLeg(e.route,e.trackM).single)))return false;
    return true;
}(),"regional meet outside station loop or double track");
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
    // Trains that crossed before a run taken over partway are long gone.
    if(!calls.empty() && m<path.cumulativeM[calls.front().vertex])return -1.e6;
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
        // Keep the whole train on the straight, parallel platform road.
        const double shift=pilot(e.route)?std::min(24.,.5*slack):slack*.5+(plan.tracks[plan.other]>8.?66.:37.);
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
    const MeetEra era=pilot(line.kind())?regionalEra(working(service.id)):MeetEra::Any;
    for(const auto& e:Traffic){
        if(e.route!=line.kind() || (e.era!=MeetEra::Any && e.era!=era))continue;
        const double m=e.at(line);
        if(e.loop() && std::abs(m-head)>1470.)continue;
        const auto hit=position(line,e,tick/60.-meetingTime(path,service,m));
        if(!hit.train || hit.front>head+905. || hit.front+e.length()<head-318.)continue;
        if(!e.loop() && (hit.front<line.inherited ||
           hit.front+e.length()>path.totalLengthM ||
           (e.route==Route::Airport && hit.front+e.length()>30850.+line.inherited)))continue;
        // If the player is late or early the clock-based meeting can
        // drift. Never let either end cross a junction or a single throat.
        if(pilot(e.route) && !e.loop() && (hit.front<line.mark(e.station)+300. ||
           hit.front+e.length()>line.mark(e.station+1)-500.))continue;
        // The generated opposing road does not run through the Fujisawa
        // buffer stops. A complete approaching set must fit on its own leg.
        if(e.route==Route::ShinjukuSea || e.route==Route::SeaShinjuku || fujisawaRapid(e.route)){
            const double terminal=e.route==Route::FujisawaShinjuku?0.:
                e.route==Route::SeaShinjuku?4500.:55400.;
            if(m<terminal ? (hit.front+e.length()>terminal-400. || head>=terminal)
                          : (hit.front<terminal+200. || head<terminal))continue;
        }
        return hit;
    }
    return {};
}
} // namespace ot::game::expansion
