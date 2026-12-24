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
        if(expansion::sotokyu(run->route))return expansion::sotokyuJr(run->route)?"各駅停車":"急行";
        return expansion::express(*run)?"特急":"普通";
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
    std::vector<std::string> calls; // station names in order
    std::vector<int> times; // departure at each, the arrival at the last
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
    // One screen: areas along the top, lines on the left, the trains of the
    // highlighted line beside them. Nothing has to be opened or closed.
    enum class Pane { Lines, Trains, Stations };
    enum class Zone { None, Area, Line, Train, Weather, Start, Back, Earlier, Later, Station };
    struct Hit { Zone zone=Zone::None; int index=-1; };
    enum RouteGroup { East, Negishi, BosoUchi, BosoSoto, Kashima, Airport, Abiko, Sagami, SotokyuTokyu, SotokyuJr,
        Takasaki, Usui, Shinano, Myoko, Shinetsu, Gotenba, Fukui, Uno, Groups };
    struct LineInfo { const char* name; const char* span; int area; unsigned rgb; };
    inline static constexpr LineInfo info[Groups]={
        {"横須賀線・総武快速線","久里浜・逗子 ⇔ 東京・千葉",1,0x1069b4},
        {"根岸線","大船 → 横浜",1,0x00a7e3},
        {"内房線直通","横須賀線 ⇔ 君津・館山",2,0x00a0d2},
        {"外房線直通","横須賀線 ⇔ 上総一ノ宮・大原・勝浦",2,0xdb4028},
        {"鹿島線直通","横須賀線 ⇔ 鹿島神宮",2,0xb06a34},
        {"成田空港方面","久里浜 → 成田空港",2,0x2f9e54},
        {"成田線　我孫子支線","我孫子 → 成田",2,0x36ae6c},
        {"相鉄本線","海老名 ⇔ 横浜",3,0x2b5fa8},
        {"相鉄・東急直通線","海老名・湘南台 → 小川町",3,0xd8345f},
        {"相鉄・JR直通線","海老名・湘南台 → 川越",3,0x12a07f},
        {"高崎線","上野 → 高崎",4,0xee7b1a},
        {"信越本線","高崎 → 軽井沢",4,0x7d9a3a},
        {"信越本線（しなの鉄道線）","軽井沢 → 長野",4,0xc3383b},
        {"信越本線（えちごトキめき鉄道線）","長野 → 直江津",4,0x3a6fc0},
        {"特急あさま","上野 → 直江津",4,0xb0893a},
        {"御殿場線","国府津 → 沼津",5,0xef6b20},
        {"ハピラインふくい","敦賀 → 福井・大聖寺",5,0xd65a8c},
        {"宇野みなと線","岡山 ⇔ 宇野",5,0x45b9d7}};
    inline static constexpr const char* areas[]={"すべて","東京・神奈川","千葉","相鉄直通","信越","東海・西日本"};
    static constexpr int Areas=int(std::size(areas));
    // Canvas and pointer share these coordinates in the 1280x720 layout.
    static constexpr int width=620,areaTop=116,areaHeight=34,listTop=162;
    static constexpr int lineWidth=250,lineHeight=48,lineRows=8;
    static constexpr int trainLeft=262,trainHeight=64,trainRows=6;
    static constexpr int weatherTop=562,weatherHeight=42,weatherWidth=67;
    static constexpr int startLeft=350,startTop=558,startHeight=50;
    static constexpr int backLeft=520,backTop=74,backHeight=34;
    // The card of the selected train hangs on the right edge of the window.
    static constexpr int cardTop=462,cardHeight=176,stationTop=524,stationHeight=32,stationLeft=84,arrow=38;
    static constexpr int trackTop=560,trackHeight=24,trackInset=30;

    Page page=Page::Drive;
    Pane pane=Pane::Lines;
    std::vector<Departure> services=std::vector<Departure>(TokyoSlot+1);
    int choice=0,selection=0,area=0;
    int from=0; // call at which the player takes over
    bool resume=false;
    EOTWeather forecast=EOTWeather::Clear;
    // The last train looked at on each line, by slot.
    std::array<int,Groups> remembered=fresh();
    static std::array<int,Groups> fresh(){std::array<int,Groups> a{};a.fill(-1);return a;}

    int rowFor(int slot) const {
        for(size_t i=0;i<services.size();++i)if(services[i].slot==slot)return int(i);
        return 0;
    }
    int count() const {return resume?4:3;}
    bool routes() const {return page==Page::Routes;}
    bool active() const {return page!=Page::Drive;}
    bool expanded()const{return services.size()==expansion::Last+1;}
    const Departure& current() const {return services[selection];}
    void home(bool resumable) {resume=resumable;choice=0;page=Page::Title;}
    void routesPage(EOTWeather previous=EOTWeather::Clear){page=Page::Routes;pane=Pane::Lines;area=0;forecast=previous;}
    void leave(){page=Page::Drive;resume=false;}

    static RouteGroup routeOf(const Departure& d){
        if(const auto* run=expansion::atSlot(d.slot)){
            using R=expansion::Route;
            if(expansion::sotokyu(run->route))return expansion::sotokyuJr(run->route)?SotokyuJr:SotokyuTokyu;
            switch(run->route){
                case R::Uno:case R::UnoUp:return Uno;
                case R::Abiko:return Abiko;
                case R::Airport:return Airport;
                case R::Negishi:return Negishi;
                case R::Gotemba:return Gotenba;
                case R::Takasaki:return Takasaki;
                case R::Usui:return Usui;
                case R::Shinano:return Shinano;
                case R::Myoko:return Myoko;
                case R::Shinetsu:return Shinetsu;
                default:break;
            }
        }
        if(hapi::active(d.serviceId))return Fukui;
        if(sotetsu::active(d.serviceId))return Sagami;
        if(d.node=="narita_airport")return Airport;
        if(d.node=="kashima_jingu" || d.origin=="鹿島神宮")return Kashima;
        if(d.node=="kimitsu" || d.node=="tateyama" || d.origin=="君津" || d.origin=="館山")return BosoUchi;
        if(d.node=="kazusa_ichinomiya" || d.node=="ohara" || d.origin=="上総一ノ宮" || d.origin=="大原" ||
            std::string_view(d.corridor())=="外房線")return BosoSoto;
        return East;
    }
    RouteGroup line()const{return routeOf(current());}
    // Rows into services: one direction after the other, then by time.
    std::vector<int> trains(RouteGroup g)const{
        std::vector<int> rows;
        for(size_t i=0;i<services.size();++i)if(services[i].slot>=0 && !services[i].origin.empty() && routeOf(services[i])==g)rows.push_back(int(i));
        std::vector<std::string> first;
        for(int row:rows)if(std::find(first.begin(),first.end(),services[row].origin)==first.end())first.push_back(services[row].origin);
        const auto way=[&](int row){return std::find(first.begin(),first.end(),services[row].origin)-first.begin();};
        std::stable_sort(rows.begin(),rows.end(),[&](int a,int b){
            return way(a)!=way(b)?way(a)<way(b):services[a].departure<services[b].departure;
        });
        return rows;
    }
    std::vector<RouteGroup> lines(int within)const{
        std::array<bool,Groups> any{};
        for(const auto& d:services)if(d.slot>=0 && !d.origin.empty())any[routeOf(d)]=true;
        std::vector<RouteGroup> out;
        for(int i=0;i<Groups;++i)if(any[i] && (!within || info[i].area==within))out.push_back(RouteGroup(i));
        return out;
    }
    std::vector<RouteGroup> lines()const{return lines(area);}
    template<class List,class Item> static int place(const List& list,Item item){
        const auto it=std::find(list.begin(),list.end(),item);
        return it==list.end()?0:int(it-list.begin());
    }
    int lineRow()const{return place(lines(),line());}
    int trainRow()const{return place(trains(line()),selection);}
    static int scroll(int at,int total,int shown){return std::clamp(at-shown/2,0,std::max(0,total-shown));}
    int firstLine()const{return scroll(lineRow(),int(lines().size()),lineRows);}
    int firstTrain()const{return scroll(trainRow(),int(trains(line()).size()),trainRows);}

    void choose(int row){
        if(row<0 || row>=int(services.size()) || services[row].slot<0)return;
        if(row!=selection)from=0;
        selection=row;remembered[line()]=services[row].slot;
    }
    void pick(int slot){choose(rowFor(slot));if(area && info[line()].area!=area)area=0;pane=Pane::Trains;}
    void chooseLine(RouteGroup g){
        if(g==line())return;
        const auto rows=trains(g);
        if(rows.empty())return;
        int row=rows.front();
        for(int i:rows)if(services[i].slot==remembered[g])row=i;
        choose(row);
    }
    void chooseArea(int next){
        area=(next%Areas+Areas)%Areas;pane=Pane::Lines;
        const auto list=lines();
        if(!list.empty() && std::find(list.begin(),list.end(),line())==list.end())chooseLine(list.front());
    }
    // Every stop except the last one.
    int lastStart()const{return std::max(0,int(current().calls.size())-2);}
    void startAt(int call){from=std::clamp(call,0,lastStart());}
    void step(int delta){pane=Pane(std::clamp(int(pane)+delta,0,int(Pane::Stations)));}
    void changeWeather(int delta){forecast=weather::Choices[(weather::row(forecast)+weather::Count+delta)%weather::Count].kind;}
    void move(int delta) {
        if(!routes()){choice=(choice+count()+delta)%count();return;}
        if(pane==Pane::Lines){
            const auto list=lines();const int n=int(list.size());
            if(n)chooseLine(list[((lineRow()+delta)%n+n)%n]);
        }else if(pane==Pane::Stations)startAt(from+delta);
        else{
            const auto list=trains(line());const int n=int(list.size());
            if(n)choose(list[((trainRow()+delta)%n+n)%n]);
        }
    }
    Hit hit(float x,float y)const{
        if(x>=backLeft && x<width && y>=backTop && y<backTop+backHeight)return {Zone::Back,0};
        if(x<0 || x>=width)return {};
        if(y>=areaTop && y<areaTop+areaHeight)return {Zone::Area,std::min(Areas-1,int(x*Areas/width))};
        if(y>=listTop && x<lineWidth && y<listTop+lineRows*lineHeight){
            const int i=firstLine()+int((y-listTop)/lineHeight);
            return i<int(lines().size())?Hit{Zone::Line,i}:Hit{};
        }
        if(y>=listTop && x>=trainLeft && y<listTop+trainRows*trainHeight){
            const int i=firstTrain()+int((y-listTop)/trainHeight);
            return i<int(trains(line()).size())?Hit{Zone::Train,i}:Hit{};
        }
        if(y>=weatherTop && y<weatherTop+weatherHeight && x<weatherWidth*weather::Count)return {Zone::Weather,int(x/weatherWidth)};
        if(y>=startTop && y<startTop+startHeight && x>=startLeft)return {Zone::Start,0};
        return {};
    }
    // The card, measured from its own left edge.
    Hit cardHit(float x,float y,float cardWidth)const{
        if(x<0 || x>=cardWidth)return {};
        if(y>=stationTop && y<stationTop+stationHeight){
            if(x>=stationLeft && x<stationLeft+arrow)return {Zone::Earlier,0};
            if(x>=cardWidth-20-arrow && x<cardWidth-20)return {Zone::Later,0};
            if(x>=stationLeft && x<cardWidth-20)return {Zone::Station,from};
        }
        const int legs=int(current().calls.size())-1;
        if(legs>0 && y>=trackTop && y<trackTop+trackHeight)
            return {Zone::Station,std::clamp(int((x-trackInset)/(cardWidth-2*trackInset)*legs+.5f),0,lastStart())};
        return {};
    }
    // True when the pointer asks for a departure. Back is left to the caller.
    bool apply(const Hit& h){
        if(h.zone==Zone::Area)chooseArea(h.index);
        else if(h.zone==Zone::Line){pane=Pane::Lines;chooseLine(lines()[h.index]);}
        else if(h.zone==Zone::Train){pane=Pane::Trains;choose(trains(line())[h.index]);}
        else if(h.zone==Zone::Earlier || h.zone==Zone::Later){pane=Pane::Stations;startAt(from+(h.zone==Zone::Later?1:-1));}
        else if(h.zone==Zone::Station){pane=Pane::Stations;startAt(h.index);}
        else if(h.zone==Zone::Weather)forecast=weather::Choices[h.index].kind;
        return h.zone==Zone::Start;
    }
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
            for(const auto& call:service.calls)for(const auto& node:bundle.nodes)if(node.id==call.nodeId){
                d.calls.push_back(node.name);d.times.push_back(int(d.calls.size()<service.calls.size()?call.depS:call.arrS));break;}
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
            if (!d.cars || d.seconds<=0 || d.origin.empty() || d.end.empty() || d.series<0 || d.series>=int(data::TrainSeries::Count))return false;
            // Keep the slice at 8 and Tokyo last so Up from Ofuna stays Tokyo.
            const int row=branch?8:d.slot>=sotetsu::First?d.slot:d.slot==8?0:d.slot==TokyoSlot?std::min(int(n),sotetsu::First-1):
                          d.slot>=ChibaSlot?d.slot-1:d.slot;
            services[row]=d;
        }
        return true;
    }
};
// Shared by the drawing and the pointer. Both work in layout units.
inline float cardWidth(float window,float right){
    const float left=window-right;
    return std::min(520.f,right-(left+DepartureBoard::width+22.f+18.f));
}
} // namespace ot::game
