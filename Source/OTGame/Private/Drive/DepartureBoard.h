#pragma once
#include "TokyoService.h"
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
        if (node=="narita_airport")return "成田線";
        if (node=="kashima_jingu")return "鹿島線";
        if (node=="kimitsu" || node=="tateyama")return "内房線";
        if (node=="ofuna" || node=="zushi" || node=="tokyo")return "横須賀線";
        return "外房線";
    }
};
struct DepartureBoard {
    enum class Page { Drive, Title, Routes };
    Page page=Page::Drive;
    std::array<Departure,TokyoSlot+1> services{};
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
    void routesPage(){page=Page::Routes;}
    void leave(){page=Page::Drive;resume=false;}
    bool read(const data::ScenarioBundle& bundle,bool branch) {
        if(bundle.services.size()!=(branch?1u:9u)) return false;
        for (size_t i=0;i<bundle.services.size();++i) {
            const auto& service=bundle.services[i];
            if (service.calls.empty())return false;
            Departure d;
            d.slot=branch?0:int(i)+1;
            d.serviceId=service.id;
            d.stops=int(service.calls.size());
            d.seconds=int(service.calls.back().arrS-service.calls.front().depS);
            d.node=service.calls.back().nodeId;
            for (const auto& n:bundle.nodes) {
                if (n.id==service.calls.front().nodeId)d.origin=n.name;
                if (n.id==d.node)d.end=n.name;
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
            if (!d.cars || d.seconds<=0 || d.origin.empty() || d.end.empty() || d.series<0 || d.series>2)return false;
            services[branch?8:d.slot==8?0:d.slot]=d;
        }
        return true;
    }
};
} // namespace ot::game
