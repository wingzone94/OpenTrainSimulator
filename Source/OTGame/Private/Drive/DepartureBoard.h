#pragma once
#include "Tokyu.h"
#include <vector>
#include <array>
#include <algorithm>
#include <string>
#include <string_view>

namespace ot::game {
// Slot is the existing Switch() / replay bundle index. This is the menu order
// only. Train, stop and journey time fields are read from the validated pack.
struct Departure {
    int slot=-1,series=0,cars=0,stops=0,seconds=0;
    bool mixed=false;
    std::string serviceId,origin,end,node;
    const char* corridor() const {
        if (hapi::active(serviceId))return "ハピラインふくい";
        if (sotetsu::active(serviceId))return "相鉄本線";
        if (node=="chiba")return "総武快速";
        if (node=="narita_airport")return "成田線";
        if (node=="kashima_jingu")return "鹿島線";
        if (node=="kimitsu" || node=="tateyama")return "内房線";
        if (node=="kurihama")return "横須賀線";
        if (node=="ofuna" || node=="zushi" || node=="tokyo")return "横須賀線";
        return "外房線";
    }
};
struct DepartureBoard {
    enum class Page { Drive, Title, Routes };
    Page page=Page::Drive;
    std::vector<Departure> services=std::vector<Departure>(TokyoSlot+1);
    int rowFor(int slot) const {
        for(size_t i=0;i<services.size();++i)if(services[i].slot==slot)return int(i);
        return 0;
    }
    int choice=0,selection=0;
    bool resume=false;
    int count() const {return resume?4:3;}
    bool routes() const {return page==Page::Routes;}
    bool active() const {return page!=Page::Drive;}
    const Departure& current() const {return services[selection];}
    void move(int delta) {
        auto& row=routes()?selection:choice;
        const int n=routes()?int(services.size()):count();
        row=(row+n+delta)%n;
    }
    void home(bool resumable) {resume=resumable;choice=0;page=Page::Title;}
    int field=0,open=-1,option=0;
    bool hasThrough()const{return services.size()==sotetsu::ThroughLast+1;}
    int line()const {
        const int slot=current().slot;
        if(slot<sotetsu::First)return 0;
        return hapi::active(current().serviceId)?3:1+sotetsu::direction(slot);
    }
    int fields()const{return line()?4:3;}
    int options(int f)const {
        if(f==0)return services.size()>hapi::Rapid?4:3;
        if(line()==3)return f==1?2:1;
        if(!line())return sotetsu::First;
        if(f==1)return 4;
        return hasThrough() && value(1)==0?sotetsu::StockCount:sotetsu::RegularStocks;
    }
    int value(int f)const {
        if(f==0)return line();
        if(!line())return selection;
        if(line()==3)return f==1?current().slot-hapi::First:0;
        return f==1?sotetsu::kindOf(current().slot):sotetsu::modelOf(current().slot);
    }
    int firstOption()const{return open<0?0:std::clamp(option-2,0,std::max(0,options(open)-6));}
    void selectOption(int i) {
        if(open<0 || i<0 || i>=options(open))return;
        if(open==0) {
            if(i!=line()){
                if((i==1 || i==2) && sotetsu::through(current().slot))
                    selection=rowFor(sotetsu::slotOf(i-1,0,value(2)));
                else selection=rowFor(i==0?ChibaSlot:i==3?hapi::First:sotetsu::slotOf(i-1,0,0));
            }
        } else if(line()==3){if(open==1)selection=rowFor(hapi::First+i);}
        else if(!line())selection=i;
        else {
            const int kind=open==1?i:value(1);
            int model=open==2?i:value(2);
            if(kind!=0 && model>=sotetsu::RegularStocks)model=0;
            selection=rowFor(sotetsu::slotOf(line()-1,kind,model));
        }
        open=-1;
    }
    void routesPage(){page=Page::Routes;field=0;open=-1;}
    void leave(){page=Page::Drive;resume=false;}
    bool read(const data::ScenarioBundle& bundle,bool branch) {
        const auto n=bundle.services.size();
        if (branch?n!=1:(n!=TokyoSlot && n!=TokyoSlot+ChibaCount && n!=DownSlot+DownCount-1 && n!=hapi::Rapid && n!=sotetsu::ThroughLast && n!=sotetsu::First+sotetsu::Count-1))return false;
        if (!branch) {services.resize(n+1);selection=std::min(selection,int(n));}
        for (size_t i=0;i<bundle.services.size();++i) {
            const auto& service=bundle.services[i];
            if (service.calls.empty())return false;
            Departure d;
            d.slot=branch?0:int(i)+1;
            d.serviceId=service.id;
            d.stops=int(service.calls.size());
            d.seconds=int(service.calls.back().arrS-service.calls.front().depS);
            d.node=service.calls.back().nodeId;
            for (const auto& node:bundle.nodes) {
                if (node.id==service.calls.front().nodeId)d.origin=node.name;
                if (node.id==d.node)d.end=node.name;
            }
            for (const auto& group:bundle.formations) if (group.id==service.formationId) {
                for (const auto& ref:group.units) {
                    const auto unit=std::find_if(bundle.units.begin(),bundle.units.end(),
                        [&](const auto& car){return car.id==ref.unitId;});
                    if(unit==bundle.units.end())return false;
                    if (!d.cars)d.series=int(unit->series);
                    else d.mixed=d.mixed || int(unit->series)!=d.series;
                    d.cars+=int(unit->carIds.size());
                }
            }
            if (!d.cars || d.seconds<=0 || d.origin.empty() || d.end.empty() || d.series<0 || d.series>int(data::TrainSeries::Tokyu5080))return false;
            // Keep the slice at 8 and Tokyo last so Up from Ofuna stays Tokyo.
            const int row=branch?8:d.slot>=sotetsu::First?d.slot:d.slot==8?0:d.slot==TokyoSlot?std::min(int(n),sotetsu::First-1):
                          d.slot>=ChibaSlot?d.slot-1:d.slot;
            services[row]=d;
        }
        return true;
    }
};
} // namespace ot::game
