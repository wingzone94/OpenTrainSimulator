#pragma once
#include "BranchServices.h"
#include "TrainWeather.h"
#include <vector>
#include <array>
#include <algorithm>
#include <string>
#include <string_view>

namespace ot::game {
// The display destination may be beyond the last drivable station.
inline const char* passengerClass(int slot,const std::string& id,std::string_view serviceClass) {
    if(slot>=sotetsu::First && sotetsu::active(id))return sotetsu::Types[sotetsu::kindOf(slot)];
    if(const auto* run=expansion::working(id)){
        if(run->route==expansion::Route::Negishi)return "各駅停車";
        if(run->route==expansion::Route::Airport)return "快速";
        return "普通";
    }
    if(hapi::active(id))return slot==hapi::Rapid?"快速":"普通";
    if(serviceClass=="local_yokosuka")return "各駅停車";
    return serviceClass=="yokosuka_sobu_rapid" || serviceClass.substr(0,6)=="rapid_"?"快速":"普通";
}
// Slot is the existing Switch() / replay bundle index. This is the menu order
// only. Train, stop and journey time fields are read from the validated pack.
struct Departure {
    int slot=-1,series=0,cars=0,stops=0,seconds=0;
    bool mixed=false;
    int departure=0;
    std::string serviceId,origin,end,node,serviceClass;
    const char* kind()const{return passengerClass(slot,serviceId,serviceClass);}
    const char* destination()const{
        const auto* run=expansion::working(serviceId);
        return run?run->destination:end.c_str();
    }
    const char* corridor() const {
        if (const auto* c=expansion::serviceInfo(serviceId))return c->name;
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
    void home(bool resumable) {resume=resumable;choice=0;page=Page::Title;byRoute=false;open=-1;}
    int field=0,open=-1,option=0;
    EOTWeather forecast=EOTWeather::Clear;
    // Canvas and pointer share the same coordinates in the 1280x720 layout.
    static constexpr int top(int i){return 150+i*77;}
    static constexpr int height=49;
    static constexpr int listTop(int i){return top(i)+height+4;}
    static constexpr int rowHeight=39;
    static constexpr int startTop=535;
    static constexpr int startHeight=56;
    static constexpr int backTop=603;
    static constexpr int backHeight=42;
    bool hasThrough()const{return services.size()>=sotetsu::ThroughLast+1;}
    bool expanded()const{return services.size()==expansion::Last+1;}
    int mainRow(int i)const{
        return expanded() && i>=sotetsu::First?rowFor(expansion::AirportSlot+i-sotetsu::First):i;
    }
    int line()const {
        const int slot=current().slot;
        if(expansion::unoRow(slot)>=0)return 6;
        if(slot<sotetsu::First || slot>=expansion::AirportSlot)return 0;
        if(slot>=expansion::NegishiSlot)return 5;
        if(slot>=expansion::GotembaSlot)return 4;
        return hapi::active(current().serviceId)?3:1+sotetsu::direction(slot);
    }
    // The timetable has stable slot identifiers. Build views over these rows
    // instead of re-numbering saves or reconstructing trains from filters.
    bool byRoute=false;
    enum RouteGroup { East, BosoUchi, BosoSoto, Kashima, Airport, Abiko, Sagami, Fukui, Gotenba, Negishi, Uno, Groups };
    inline static constexpr const char* names[Groups]={"横須賀線・総武快速線","内房線直通","外房線直通","鹿島線直通",
        "成田空港方面","成田線　我孫子 → 成田","相鉄本線","ハピラインふくい","御殿場線","根岸線","宇野みなと線"};
    static RouteGroup routeOf(const Departure& d){
        if(expansion::unoRow(d.slot)>=0)return Uno;
        if(d.slot==expansion::AbikoSlot)return Abiko;
        if(d.slot==expansion::AirportSlot || d.node=="narita_airport")return Airport;
        if(d.slot>=expansion::NegishiSlot)return Negishi;
        if(d.slot>=expansion::GotembaSlot)return Gotenba;
        if(hapi::active(d.serviceId))return Fukui;
        if(sotetsu::active(d.serviceId))return Sagami;
        if(d.node=="kashima_jingu" || d.origin=="鹿島神宮")return Kashima;
        if(d.node=="kimitsu" || d.node=="tateyama" || d.origin=="君津" || d.origin=="館山")return BosoUchi;
        if(d.node=="kazusa_ichinomiya" || d.node=="ohara" || d.origin=="上総一ノ宮" || d.origin=="大原" ||
            std::string_view(d.corridor())=="外房線")return BosoSoto;
        return East;
    }
    int rows(RouteGroup g)const{
        return int(std::count_if(services.begin(),services.end(),[&](const Departure& d){return d.slot>=0 && routeOf(d)==g;}));
    }
    int groupCount()const{
        int n=0;
        for(int i=0;i<Groups;++i)n+=rows(RouteGroup(i))>0;
        return n;
    }
    RouteGroup groupAt(int optionRow)const{
        for(int i=0;i<Groups;++i)if(rows(RouteGroup(i))>0 && optionRow--==0)return RouteGroup(i);
        return East;
    }
    int tripAt(RouteGroup g,int position)const {
        for(size_t i=0;i<services.size();++i)if(services[i].slot>=0 && routeOf(services[i])==g && position--==0)return int(i);
        return selection;
    }
    // The right-hand train and the details follow the highlighted row.
    // They are read-only until Enter or a click commits the choice.
    const Departure& preview()const{
        if(byRoute && open==0){
            auto g=groupAt(option);
            if(g!=routeOf(current()))return services[tripAt(g,0)];
        }
        if(byRoute && open==1)return services[tripAt(routeOf(current()),option)];
        return current();
    }
    void pickRoute(EOTWeather previous){
        routesPage(previous);byRoute=true;open=0;option=value(0);
    }
    int weatherField()const{return byRoute?2:line()?3:2;}
    int fields()const{return weatherField()+2;}
    int hitField(float x,float y)const{
        if(x<0 || x>=456)return -1;
        for(int i=0;i<fields()-1;++i)if(y>=top(i) && y<top(i)+height)return i;
        return y>=startTop && y<startTop+startHeight?fields()-1:-1;
    }
    int hitOption(float x,float y)const{
        if(open<0 || x<0 || x>=456 || y<listTop(open) || y>=listTop(open)+visibleOptions()*rowHeight)return -1;
        return firstOption()+int((y-listTop(open))/rowHeight);
    }
    int options(int f)const {
        if(f==weatherField())return weather::Count;
        if(byRoute)return f==0?groupCount():rows(routeOf(current()));
        if(f==0)return expanded()?7:services.size()>hapi::Rapid?4:3;
        if(line()==6)return f==1?1:expansion::UnoChoices;
        if(line()==4)return f==1?1:3;
        if(line()==5)return f==1?3:value(1)==2?2:1;
        if(line()==3)return f==1?2:1;
        if(!line())return sotetsu::First+(expanded()?2:0);
        if(f==1)return 4;
        return hasThrough() && value(1)==0?sotetsu::StockCount:sotetsu::RegularStocks;
    }
    int value(int f)const {
        if(f==weatherField())return weather::row(forecast);
        if(byRoute){
            const auto g=routeOf(current());
            if(f==0){
                int k=0;
                for(int i=0;i<int(g);++i)k+=rows(RouteGroup(i))>0;
                return k;
            }
            int k=0;
            for(int i=0;i<selection;++i)k+=services[i].slot>=0 && routeOf(services[i])==g;
            return k;
        }
        if(f==0)return line();
        const int slot=current().slot;
        if(!line())return slot>=expansion::AirportSlot?sotetsu::First+slot-expansion::AirportSlot:selection;
        if(line()==6)return f==1?0:expansion::unoRow(slot);
        if(line()==4)return f==1?0:slot-expansion::GotembaSlot;
        if(line()==5)return f==1?std::min(2,slot-expansion::NegishiSlot):std::max(0,slot-expansion::NegishiSlot-2);
        if(line()==3)return f==1?current().slot-hapi::First:0;
        return f==1?sotetsu::kindOf(current().slot):sotetsu::modelOf(current().slot);
    }
    int visibleOptions()const{return open<0?0:std::min(open==0?7:6,options(open));}
    int firstOption()const{return open<0?0:std::clamp(option-2,0,options(open)-visibleOptions());}
    void selectOption(int i) {
        if(open<0 || open>=fields()-1 || i<0 || i>=options(open))return;
        if(open==weatherField()){forecast=weather::Choices[i].kind;open=-1;return;}
        if(byRoute){
            if(open==0){
                const auto next=groupAt(i);
                if(next!=routeOf(current()))selection=tripAt(next,0);
                field=open=1;option=value(1);
            }else{
                selection=tripAt(routeOf(current()),i);
                open=-1;field=weatherField();
            }
            return;
        }
        if(open==0) {
            if(i!=line()){
                if(i>=4)selection=rowFor(expansion::selection(i,0,0));
                else if((i==1 || i==2) && sotetsu::through(current().slot))
                    selection=rowFor(sotetsu::slotOf(i-1,0,value(2)));
                else selection=rowFor(i==0?ChibaSlot:i==3?hapi::First:sotetsu::slotOf(i-1,0,0));
            }
        } else if(line()==3){if(open==1)selection=rowFor(hapi::First+i);}
        else if(!line())selection=mainRow(i);
        else if(line()>=4){
            const int run=open==1?i:value(1);
            const int model=open==2?i:line()==5 && run<2?0:value(2);
            selection=rowFor(expansion::selection(line(),run,model));
        }
        else {
            const int kind=open==1?i:value(1);
            int model=open==2?i:value(2);
            if(kind!=0 && model>=sotetsu::RegularStocks)model=0;
            selection=rowFor(sotetsu::slotOf(line()-1,kind,model));
        }
        open=-1;
    }
    void routesPage(EOTWeather previous=EOTWeather::Clear){
        byRoute=false;page=Page::Routes;field=0;open=-1;forecast=previous;
    }
    void leave(){page=Page::Drive;resume=false;byRoute=false;}
    bool read(const data::ScenarioBundle& bundle,bool branch) {
        const auto n=bundle.services.size();
        if (branch?n!=1:(n!=TokyoSlot && n!=TokyoSlot+ChibaCount && n!=DownSlot+DownCount-1 && n!=hapi::Rapid && n!=sotetsu::ThroughLast && n!=expansion::Last && n!=sotetsu::First+sotetsu::Count-1))return false;
        if (!branch) {services.resize(n+1);selection=std::min(selection,int(n));}
        for (size_t i=0;i<bundle.services.size();++i) {
            const auto& service=bundle.services[i];
            if (service.calls.empty())return false;
            Departure d;
            d.slot=branch?0:int(i)+1;
            d.serviceId=service.id;
            d.serviceClass=service.serviceClass;
            d.stops=int(service.calls.size());
            d.departure=int(service.calls.front().depS);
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
            if (!d.cars || d.seconds<=0 || d.origin.empty() || d.end.empty() || d.series<0 || d.series>int(data::TrainSeries::Series227_500_L))return false;
            // Keep the slice at 8 and Tokyo last so Up from Ofuna stays Tokyo.
            const int row=branch?8:d.slot>=sotetsu::First?d.slot:d.slot==8?0:d.slot==TokyoSlot?std::min(int(n),sotetsu::First-1):
                          d.slot>=ChibaSlot?d.slot-1:d.slot;
            services[row]=d;
        }
        return true;
    }
};
} // namespace ot::game
