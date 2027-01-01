#pragma once
#include "MasterController.h"
#include "BranchStock.h"
#include "BranchLines.h"
#include "Sim/CouplingApproach.h"
#include <array>

namespace ot::game {
template<size_t N> constexpr int yokokawaStop(const expansion::Stop (&stops)[N]){
    for(size_t i=0;i<N;++i)if(std::string_view(stops[i].id)=="se_yokokawa")return int(i);
    return -1;
}
// A closed exercise at Chayamachi, Kozu, Gotemba, Yokokawa or Okayama. The timetable, service formation,
// position, save/replay stream and automatic driver are never advanced.
struct UnoCoupling {
    using Approach=sim::CouplingApproach;
    using Result=Approach::Result;
    enum class Page { Closed, Select, Ready, ApproachRun, Pause, ResultCard };
    enum class View { Front, Side };
    static constexpr std::array<int,3> types{{expansion::Uno113,expansion::Uno115,expansion::Uno227}};
    static constexpr int combinations=int(types.size()*types.size());
    // Fictional extra work on two specific trains only. No train may
    // inherit a task just because the user selected a similar model.
    // Two EF63 as one shunting consist. Not a timetabled driver's unit.
    static constexpr int Banker=1000,bankers=2;
    static constexpr double bankerPitch=18.44;
    struct Task {
        const char* id;
        int stop,approach,parked;
        double m;
    };
    static constexpr int usui=yokokawaStop(expansion::UsuiStops),through=yokokawaStop(expansion::ShinetsuStops);
    static constexpr int upFoot=yokokawaStop(expansion::AsamaUpStops);
    static_assert(usui>0 && through>0 && upFoot==1);
    static constexpr int g189=expansion::stock(data::TrainSeries::Series189);
    static constexpr int g115=expansion::stock(data::TrainSeries::Series115_Nagano);
    static constexpr int g313=expansion::stock(data::TrainSeries::Series313_3000);
    static constexpr int g211=expansion::stock(data::TrainSeries::Series211_5000);
    static constexpr int sunrise=expansion::stock(data::TrainSeries::Series285);
    static constexpr int okayama=6;
    static constexpr int terminal=int(std::size(expansion::SanyoHimejiStops))-1;
    static_assert(std::string_view(expansion::SanyoHimejiStops[terminal].id)=="tm_okayama");
    static constexpr std::array<Task,7> tasks{{
        {"svc_b3_gt_numazu_313",0,g313,g211,expansion::GotembaStops[0].m},
        {"svc_b3_gt_numazu_211",10,g211,g313,expansion::GotembaStops[10].m},
        // Bank engines buffer up to the rear of the standing train.
        {"svc_b3_su_karuizawa_189",usui,Banker,g189,expansion::UsuiStops[usui].m},
        {"svc_b3_su_karuizawa_115",usui,Banker,g115,expansion::UsuiStops[usui].m},
        {"svc_b3_st_naoetsu_189",through,Banker,g189,expansion::ShinetsuStops[through].m},
        // Up trains take their engines at Karuizawa, on the front.
        {"svc_b3_sd_ueno_189",0,Banker,g189,0.},
        // Reuse the existing down-line scenery. The closed exercise faces
        // back towards Himeji, approaching Seto car 8 with Izumo car 7.
        {"svc_b3_te_sunrise_285",terminal,sunrise,sunrise,expansion::SanyoHimejiStops[terminal].m},
    }};
    static constexpr int total=combinations+int(tasks.size());
    static int task(std::string_view id){
        for(int i=0;i<int(tasks.size());++i)if(tasks[i].id==id)return i;
        return -1;
    }
    static int atStation(std::string_view id,size_t vertex,double pathM,double speed){
        const int t=task(id);
        if(t<0 || size_t(tasks[t].stop)!=vertex || !std::isfinite(pathM) || !std::isfinite(speed))return -1;
        const double stop=tasks[t].m;
        return std::abs(pathM-stop)<=5. && std::abs(speed)<.001?t:-1;
    }
    int event=-1;
    bool onBranch()const{return event>=0 && event<int(tasks.size());}
    static constexpr int cars(int model){return model==Banker?bankers:expansion::Drivers[model].cars;}
    static constexpr const char* site(int t){return t==okayama?"岡山":t==0?"国府津":t==1?"御殿場":t==5?"軽井沢":"横川";}
    static constexpr bool isYokokawa(int t){return t>=2 && t<okayama;}
    // Bank engine work, at either end of Usui Pass.
    bool atYokokawa()const{return isYokokawa(event);}
    bool atOkayama()const{return event==okayama;}
    bool fromAhead()const{return event==5 || atOkayama();}
    static double length(int model){
        if(model==Banker)return bankerPitch*bankers;
        double sum=0.;
        for(int i=0;i<cars(model);++i)sum+=expansion::carPitch(expansion::Drivers[model],i);
        return sum;
    }
    // Set back each body so that the coupler heads meet on the common plane.
    static constexpr double reach(int model){return model==sunrise?setbackM*21.67/20.:model==Banker?.07:model==g189?-.33:model==g115?.022:setbackM;}
    double location()const{
        // The waiting train keeps its stopping place; its last coach is coupled.
        if(atOkayama())return tasks[event].m-length(waitingModel());
        if(fromAhead())return tasks[event].m;
        if(atYokokawa())return tasks[event].m-20.*cars(tasks[event].parked);
        // Place the coupling faces inside the platform, allowing the
        // parked unit to extend towards Numazu. Driving coordinates stay put.
        return onBranch()?tasks[event].m-23.:stationM;
    }
    static constexpr double stationM=expansion::UnoStops[7].m-23.;
    // In regionalPilots.js the metal face is at +9.964 m, while the
    // legacy coach pitch is 20 m. Mate the sockets, not the car shells.
    static constexpr double setbackM=.036;
    Page page=Page::Closed;
    View view=View::Front;
    int moving=0,standing=2,field=0;
    Approach motion;
    MasterController lever;
    double carry=0.;
    std::array<int,total> best{};
    bool newBest=false,cab=false;
    bool active()const{return page!=Page::Closed;}
    bool selecting()const{return page==Page::Select;}
    bool driving()const{return page==Page::Ready || page==Page::ApproachRun;}
    bool ended()const{return page==Page::ResultCard;}
    bool paused()const{return page==Page::Pause;}
    int pair()const{return onBranch()?combinations+event:moving*3+standing;}
    int movingModel()const{return onBranch()?tasks[event].approach:types[moving];}
    int waitingModel()const{return onBranch()?tasks[event].parked:types[standing];}
    int joinedCars()const{return motion.result==Result::Joined?
        cars(movingModel())+cars(waitingModel()):0;}
    int rounds()const{return atOkayama()?1:atYokokawa()?okayama-2:onBranch()?2:combinations;}
    int cleared()const{
        const auto first=best.begin()+(atOkayama()?combinations+okayama:atYokokawa()?combinations+2:onBranch()?combinations:0);
        return int(std::count_if(first,first+rounds(),[](int x){return x>0;}));
    }
    bool startTask(int t){
        if(active() || t<0 || t>=int(tasks.size()))return false;
        resetRound();event=t;cab=false;view=atOkayama()?View::Side:View::Front;page=Page::Ready;
        return true;
    }
    int centimetres()const{return (motion.gap+(Approach::unitsPerMetre/100)-1)/(Approach::unitsPerMetre/100);}
    int tenths()const{return (Approach::duration-motion.ticks+5)/6;}
    // Cosmetic, outside the fixed approach timer and the scoring system.
    double finishSeconds=0.;
    bool hasPassage()const{
        if(!ended() || motion.result!=Result::Joined)return false;
        if(atOkayama())return movingModel()==sunrise && waitingModel()==sunrise;
        return (movingModel()==expansion::Uno113 || movingModel()==expansion::Uno115) &&
            (waitingModel()==expansion::Uno113 || waitingModel()==expansion::Uno115);
    }
    void afterContact(double seconds){
        if(!hasPassage() || !std::isfinite(seconds) || seconds<=0.)return;
        finishSeconds=std::min(1.3,finishSeconds+std::min(seconds,.25));
    }
    float passage()const{
        if(!hasPassage())return 0.f;
        const float u=std::clamp(float((finishSeconds-.21)/.95),0.f,1.f);
        return u*u*(3.f-2.f*u);
    }
    void select(){
        event=-1;page=Page::Select;field=0;cab=false;
        resetRound();
    }
    void close(){resetRound();event=-1;page=Page::Closed;}
    void resetRound(){finishSeconds=0.;motion=Approach{};lever.release();carry=0.;newBest=false;}
    void start(){
        if(!selecting() && !ended() && !paused())return;
        resetRound();
        page=Page::Ready;
    }
    void cycleView(){cab=false;view=view==View::Front?View::Side:View::Front;}
    void choose(int row,int value){
        if(!selecting() || value<0 || value>2 || row<0 || row>2 || (row==2 && value==2))return;
        field=row;
        if(!row)moving=value;
        else if(row==1)standing=value;
        else view=View(value);
    }
    void menu(int y,int x){
        if(!selecting())return;
        field=(field+y+3)%3;
        if(x && field==2)cycleView();
        else if(x)choose(field,((field?standing:moving)+3+x)%3);
    }
    void pause(){
        if(!driving())return;
        lever.release();page=Page::Pause;
    }
    void resume(){if(paused())page=motion.ticks?Page::ApproachRun:Page::Ready;}
    // Apply detents on the input edge even if there is no simulation step.
    // A stalled frame cannot consume the entire challenge on resume.
    void drive(double seconds,bool up,bool down,int wheel=0){
        if(!driving())return;
        if(!std::isfinite(seconds) || seconds<0. || seconds>.5){pause();return;}
        const auto out=lever.detents(up,down,wheel,true,0.,0.);
        if(page==Page::Ready && !(out.power>0.))return;
        page=Page::ApproachRun;
        carry+=seconds*60.;
        while(carry+1.e-9>=1. && page==Page::ApproachRun){
            carry=std::max(0.,carry-1.);
            motion.step(out.power,out.brake);
            if(motion.result!=Result::Closing){
                page=Page::ResultCard;lever.release();carry=0.;
                auto& record=best[pair()];
                newBest=motion.score()>record;
                record=std::max(record,motion.score());
            }
        }
    }
};
}
