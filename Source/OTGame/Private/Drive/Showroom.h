#pragma once
#include "DepartureBoard.h"
#include "TrafficPlan.h"

namespace ot::game {
// The marketing name of the train that works a departure.
inline std::string stockTitle(const Departure& d){
    constexpr const char* Families[]={"113系","E217系","E235系1000番台"};
    if(d.mixed)return "113系＋E217系";
    const auto* run=expansion::atSlot(d.slot);
    if(run && run->model!=-1)return expansion::stockName(run->model);
    if(sotetsu::active(d.serviceId))return sotetsu::Stock[sotetsu::modelOf(d.slot)];
    return d.series<3?Families[d.series]:"521系";
}
// The vehicle hall behind the title: every train the player can drive, once,
// and every train met on the way. Shown beside the list and turned by hand.
struct Showroom {
    struct Look { const char* name; float angle,radius,height; };
    inline static constexpr Look looks[]={
        {"斜め前",-.58f,2150.f,330.f},{"正面",0.f,2060.f,230.f},{"側面",-1.5708f,3420.f,245.f},{"斜め後ろ",-2.45f,2250.f,360.f}};
    static constexpr int Looks=int(std::size(looks));
    // Only the three original classes can be looked at from inside. The number
    // is the isolated body that the fleet view builds for it.
    inline static constexpr const char* bodies[]={"外観","運転台","4号車 2階席","4号車 1階席","5号車 客室"};
    inline static constexpr int groups[]={0,6,7,8,9};
    static constexpr int Bodies=int(std::size(bodies));
    static_assert(std::size(bodies)==std::size(groups));
    enum class Zone { None, Back, Driven, Passing, Row, Look, Body, Drive, Car, Before, After };
    struct Hit { Zone zone=Zone::None; int index=-1; };
    // 1280x720 layout. The list is measured from the left margin, the bar
    // under the train from the right one.
    static constexpr int width=388,backLeft=288,backTop=74,backHeight=34;
    static constexpr int tabTop=124,tabHeight=36,listTop=172,rowHeight=42,rows=11;
    static constexpr int barWidth=712,barTop=586,barHeight=46,lookWidth=96,bodyLeft=388,bodyWidth=140,driveLeft=536;
    // The strip of the formation above the bar: an arrow at each end.
    static constexpr int stripTop=536,stripHeight=38,arrowWidth=44;
    static constexpr float minRadius=1150.f,maxRadius=4900.f;

    bool passing=false;
    std::vector<int> driven; // rows of DepartureBoard::services
    std::vector<int> met;    // indices of traffic::Types
    int at[2]={0,0};
    int body=0,look=0;
    int car=0; // from the leading end
    float angle=looks[0].angle,radius=looks[0].radius,height=looks[0].height;

    void open(const DepartureBoard& board,const traffic::Sightings& seen){
        driven.clear();met.clear();
        std::vector<std::string> names;
        for(size_t i=0;i<board.services.size();++i){
            const auto& d=board.services[i];
            if(d.slot<0 || d.origin.empty() || d.mixed)continue;
            const auto name=stockTitle(d);
            if(std::find(names.begin(),names.end(),name)!=names.end())continue;
            names.push_back(name);driven.push_back(int(i));
        }
        for(int i=0;i<traffic::Count;++i)if(seen.allow(i))met.push_back(i);
        at[0]=std::clamp(at[0],0,std::max(0,int(driven.size())-1));
        at[1]=std::clamp(at[1],0,std::max(0,int(met.size())-1));
        body=car=0;aim(0);
    }
    const std::vector<int>& list()const{return passing?met:driven;}
    int row()const{return at[passing];}
    int item()const{return list().empty()?-1:list()[row()];}
    int first()const{return DepartureBoard::scroll(row(),int(list().size()),rows);}
    void aim(int i){look=(i%Looks+Looks)%Looks;angle=looks[look].angle;radius=looks[look].radius;height=looks[look].height;}
    void choose(int i){if(i<0 || i>=int(list().size()))return;if(i!=row())body=car=0;at[passing]=i;}
    void move(int delta){const int n=int(list().size());if(n)choose(((row()+delta)%n+n)%n);}
    void tab(bool other){if(passing!=other){passing=other;body=car=0;}}
    void turn(float byAngle,float byHeight,float byRadius){
        if(byAngle==0.f && byHeight==0.f && byRadius==0.f)return;
        look=-1;angle+=byAngle;
        height=std::clamp(height+byHeight,64.f,1050.f);radius=std::clamp(radius+byRadius,minRadius,maxRadius);
    }
    void step(int delta){aim(look<0?0:look+delta);}
    // One car on or back along the train. It stops at the ends, and the body
    // is seen from outside again.
    int cars(const DepartureBoard& b)const{
        if(item()<0)return 0;
        return passing?traffic::Types[item()].count:int(b.services[item()].stock.size());
    }
    void toCar(const DepartureBoard& b,int i){body=0;car=std::clamp(i,0,std::max(0,cars(b)-1));}
    void walk(const DepartureBoard& b,int delta){if(delta)toCar(b,car+delta);}
    static float carWidth(int n){return float(barWidth-2*arrowWidth)/float(std::max(1,n));}
    bool wholeTrain(const DepartureBoard& b)const{return !passing && item()>=0 && b.services[item()].series<3;}
    void nextBody(const DepartureBoard& b,int delta=1){if(wholeTrain(b))body=((body+delta)%Bodies+Bodies)%Bodies;}
    Hit hit(float x,float y)const{
        if(x<0 || x>=width)return {};
        if(x>=backLeft && y>=backTop && y<backTop+backHeight)return {Zone::Back,0};
        if(y>=tabTop && y<tabTop+tabHeight)return {x<width*.5f?Zone::Driven:Zone::Passing,0};
        if(y>=listTop && y<listTop+rows*rowHeight){
            const int i=first()+int((y-listTop)/rowHeight);
            return i<int(list().size())?Hit{Zone::Row,i}:Hit{};
        }
        return {};
    }
    Hit stripHit(float x,float y,int n)const{ // from the left end of the bar
        if(n<1 || x<0 || x>=barWidth || y<stripTop || y>=stripTop+stripHeight)return {};
        if(x<arrowWidth)return {Zone::Before,0};
        if(x>=barWidth-arrowWidth)return {Zone::After,0};
        return {Zone::Car,std::min(n-1,int((x-arrowWidth)/carWidth(n)))};
    }
    Hit barHit(float x,float y)const{ // from the left end of the bar
        if(x<0 || x>=barWidth || y<barTop || y>=barTop+barHeight)return {};
        if(x<Looks*lookWidth)return {Zone::Look,int(x/lookWidth)};
        if(x>=bodyLeft && x<bodyLeft+bodyWidth)return {Zone::Body,0};
        return x>=driveLeft?Hit{Zone::Drive,0}:Hit{};
    }
};
} // namespace ot::game
