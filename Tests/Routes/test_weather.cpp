#include "DepartureBoard.h"
#include "MenuPath.h"
#include "Data/OTDataValidator.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#define REQUIRE(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";return 1;}}while(false)
namespace sky=ot::weather;
using namespace ot::game;
static bool load(const char* name,ot::data::ScenarioBundle& b){
    std::ifstream file(std::string(OT_REPO_ROOT)+"/Data/"+name);
    std::ostringstream text;text<<file.rdbuf();
    std::vector<ot::data::Diagnostic> errors;
    return ot::data::loadScenarioBundleFromJson(text.str(),b,errors) && ot::data::validateScenarioBundle(b).ok;
}
using Menu=DepartureBoard;
static bool same(const Menu::Hit& h,Menu::Zone z,int i){return h.zone==z && h.index==i;}
static bool click(DepartureBoard& board,Menu::Zone zone,int i){
    if(zone==Menu::Zone::Line){
        const float y=Menu::listTop+(i-board.firstLine()+.5f)*Menu::lineHeight;
        return same(board.hit(20,y),zone,i) && !board.apply(board.hit(Menu::lineWidth-1.f,y)) && board.lineRow()==i;
    }
    if(zone==Menu::Zone::Train){
        const float y=Menu::listTop+(i-board.firstTrain()+.5f)*Menu::trainHeight;
        return same(board.hit(Menu::trainLeft,y),zone,i) && !board.apply(board.hit(Menu::width-1.f,y)) && board.trainRow()==i;
    }
    const float x=(i+.5f)*Menu::weatherWidth,y=Menu::weatherTop+1.f;
    return same(board.hit(x,y),zone,i) && !board.apply(board.hit(x,y)) && sky::row(board.forecast)==i;
}
int main(int argc,char** argv){
    ot::data::ScenarioBundle pack,slice;
    REQUIRE(load("Routes/yokosuka_local.json",pack)&&load("Slice/kurihama_zushi_slice.json",slice));
    REQUIRE(appendTokyo(pack)&&appendChiba(pack)&&appendDown(pack)&&sotetsu::append(pack));
    REQUIRE(hapi::append(pack)&&tokyu::append(pack)&&expansion::append(pack));
    REQUIRE(ot::data::validateScenarioBundle(pack).ok);
    DepartureBoard board;
    REQUIRE(board.read(pack,false)&&board.read(slice,true)&&board.expanded());
    board.home(false);board.routesPage();
    REQUIRE(board.forecast==EOTWeather::Clear);
    const char* labels[]={"晴れ","雨","雷雨","曇り","雪"};
    const int id[]={0,2,3,1,4};
    EOTWeather current=EOTWeather::Clear;
    for(int k=0;k<sky::Count;++k){
        REQUIRE(sky::row(current)==k && sky::fromId(id[k])==current);
        REQUIRE(std::string(sky::get(current).label)==labels[k]);
        current=sky::next(current);
    }
    REQUIRE(current==EOTWeather::Clear && sky::fromId(-1)==current && sky::fromId(5)==current);
    REQUIRE(sky::fromId(1)==EOTWeather::Cloudy && sky::fromId(2)==EOTWeather::Rain);
    std::ofstream csv;
    if(argc>1){
        csv.open(argv[1]);REQUIRE(csv.good());
        csv<<"\xEF\xBB\xBF"<<"内部順,ダイヤ,路線,種別,始発,行き先,乗務終了,天気,天気ID,車両,両数,停車駅数,所要秒,路線欄,列車欄,車両欄\n";
    }
    std::set<int> found;
    int options=0;
    for(int n=0;n<int(board.lines().size());++n) {
        // A row outside the window is reached by the visible edge first.
        for(int guard=0;guard<20 && board.lineRow()!=n;++guard)
            REQUIRE(click(board,Menu::Zone::Line,std::clamp(n,board.firstLine(),board.firstLine()+Menu::lineRows-1)));
        const auto line=board.lines()[n];
        REQUIRE(board.line()==line);
        const auto list=board.trains(line);
        for(int run=0;run<int(list.size());++run) {
            for(int guard=0;guard<40 && board.trainRow()!=run;++guard)
                REQUIRE(click(board,Menu::Zone::Train,std::clamp(run,board.firstTrain(),board.firstTrain()+Menu::trainRows-1)));
            {
                REQUIRE(board.selection==list[run]);
                const auto& trip=board.current();
                const auto slot=trip.slot;
                const std::string kind=trip.kind(),destination=trip.destination();
                REQUIRE(!destination.empty()&&found.insert(slot).second);
                REQUIRE(trip.calls.size()==size_t(trip.stops) && trip.calls.front()==trip.origin && trip.calls.back()==trip.end);
                REQUIRE(same(board.hit(Menu::startLeft,Menu::startTop),Menu::Zone::Start,0));
                REQUIRE(board.hit(Menu::width-1.f,Menu::startTop+Menu::startHeight).zone==Menu::Zone::None);
                REQUIRE(board.hit(-1,200).zone==Menu::Zone::None && board.hit(Menu::width,200).zone==Menu::Zone::None);
                if(line==Menu::Sagami)REQUIRE(kind==sotetsu::Types[sotetsu::kindOf(slot)]);
                if(line==Menu::Fukui)REQUIRE(kind==(slot==hapi::Rapid?"快速":"普通")&&destination==(slot==hapi::Rapid?"福井":"大聖寺"));
                if(line==Menu::SotokyuTokyu)REQUIRE(kind=="急行"&&destination=="小川町");
                if(line==Menu::SotokyuJr)REQUIRE(kind=="各駅停車"&&destination=="川越");
                if(line>=Menu::Takasaki&&line<=Menu::Shinetsu){
                    const char* end[]={"高崎","軽井沢","長野","直江津","直江津"};
                    const bool asama=expansion::atSlot(slot)->model==ot::game::expansion::stock(ot::data::TrainSeries::Series189);
                    REQUIRE(destination==end[line-Menu::Takasaki]&&kind==(asama?"特急":"普通"));
                }
                if(line==Menu::Uno)REQUIRE(kind=="普通"&&destination==(slot>=80?"岡山":"宇野"));
                if(line==Menu::Gotenba)REQUIRE(kind=="普通"&&destination=="沼津");
                if(line==Menu::Negishi)REQUIRE(kind=="各駅停車"&&destination!="横浜"&&trip.end=="横浜");
                else REQUIRE(destination==trip.end);
                if(line==Menu::Airport)REQUIRE(kind=="快速"&&destination=="成田空港");
                if(line==Menu::Abiko)REQUIRE(kind=="普通"&&destination=="成田");
                std::string train;
                if(const auto* job=expansion::atSlot(slot);job&&job->model>=0)train=expansion::Drivers[job->model].name;
                else if(line==Menu::Sagami)train=sotetsu::Stock[sotetsu::modelOf(slot)];
                else if(line==Menu::Fukui)train="521系";
                else train=trip.mixed?"113系＋E217系":trip.series==0?"113系":trip.series==1?"E217系":"E235系1000番台";
                for(int k=0;k<5;k++) {
                    REQUIRE(click(board,Menu::Zone::Weather,k));
                    REQUIRE(board.current().slot==slot&&board.line()==line);
                    REQUIRE(board.forecast==sky::fromId(id[k])&&kind==board.current().kind()&&destination==board.current().destination());
                    if(csv.is_open())csv<<slot<<","<<trip.serviceId<<","<<trip.corridor()<<","<<kind<<","<<trip.origin<<","<<destination<<","<<trip.end
                         <<","<<labels[k]<<","<<id[k]<<","<<train<<","<<trip.cars<<","<<trip.stops<<","<<trip.seconds<<","<<int(line)<<","<<run<<"\n";
                    options++;
                }
            }
        }
    }
    REQUIRE(board.lines(0).size()==size_t(Menu::Groups)&&found.size()==84&&options==420);
    // Every train can be reached with the keys alone, from any other one.
    size_t inAreas=0;
    for(int a=1;a<Menu::Areas;++a)inAreas+=board.lines(a).size();
    REQUIRE(inAreas==size_t(Menu::Groups));
    board.routesPage(EOTWeather::Rain);
    int presses=0,longest=0;
    for(int k=0;k<84;++k){
        const int goal=(k*37+5)%84;
        int used=0;
        for(auto step=menuStep(board,goal);step!=MenuStep::There;step=menuStep(board,goal)){
            if(step==MenuStep::Left)board.pane=Menu::Pane::Lines;
            else if(step==MenuStep::Right)board.pane=Menu::Pane::Trains;
            else board.move(step==MenuStep::Down?1:-1);
            REQUIRE(++used<40);
        }
        REQUIRE(board.current().slot==goal && board.pane==Menu::Pane::Trains);
        presses+=used;longest=std::max(longest,used);
        board.pane=Menu::Pane::Lines;
    }
    std::cout<<"keys "<<double(presses)/84<<" average, "<<longest<<" at most\n";
    REQUIRE(board.forecast==EOTWeather::Rain);
    board.pick(64);
    for(int a=0;a<Menu::Areas;++a){
        board.chooseArea(a);
        const auto shown=board.lines();
        REQUIRE(std::find(shown.begin(),shown.end(),board.line())!=shown.end());
        REQUIRE(same(board.hit((a+.5f)*Menu::width/Menu::Areas,Menu::areaTop+3.f),Menu::Zone::Area,a));
    }
    // A line remembers the train last looked at.
    board.pick(80);board.chooseLine(Menu::Negishi);board.chooseLine(Menu::Uno);
    REQUIRE(board.current().slot==80);
    board.changeWeather(-1);REQUIRE(board.forecast==EOTWeather::Clear);
    board.changeWeather(1);
    REQUIRE(board.hit(Menu::backLeft+5.f,Menu::backTop+5.f).zone==Menu::Zone::Back);
    board.home(true);board.routesPage(EOTWeather::Rain);
    REQUIRE(board.forecast==EOTWeather::Rain && board.current().slot==80);
    int lights=0,sounds=0;
    float lastLight=0.f,lastSound=0.f;
    for(int tick=0;tick<71*60;tick++) {
        const double t=tick/60.;
        const auto s=sky::stormAt(EOTWeather::Thunderstorm,t,false);
        REQUIRE(s.light>=0.f&&s.light<=.91f&&s.rumble>=0.f&&s.rumble<=.91f);
        REQUIRE(std::abs(s.light-lastLight)<.07f);
        if(!lastLight&&s.light>0.f)++lights;
        if(!lastSound&&s.rumble>0.f)++sounds;
        lastLight=s.light;lastSound=s.rumble;
        for(const auto& w:sky::Choices){
            const auto enclosed=sky::stormAt(w.kind,t,true);
            REQUIRE(!enclosed.light&&!enclosed.rumble);
            if(w.kind!=EOTWeather::Thunderstorm) {
                const auto normal=sky::stormAt(w.kind,t,false);
                REQUIRE(!normal.light&&!normal.rumble);
            }
        }
    }
    REQUIRE(lights==3&&sounds==3);
    REQUIRE(sky::stormAt(EOTWeather::Thunderstorm,6.4,false).light>.7f);
    REQUIRE(!sky::stormAt(EOTWeather::Thunderstorm,6.4,false).rumble);
    REQUIRE(sky::stormAt(EOTWeather::Thunderstorm,8.,false).rumble>.7f);
    REQUIRE(!sky::stormAt(EOTWeather::Thunderstorm,std::numeric_limits<double>::quiet_NaN(),false).light);
    for(const auto& w:sky::Choices) {
        const bool fall=w.kind==EOTWeather::Rain||w.kind==EOTWeather::Thunderstorm||w.kind==EOTWeather::Snow;
        REQUIRE(sky::visible(w.kind,false,true)==fall);
        REQUIRE(!sky::visible(w.kind,true,true)&&!sky::visible(w.kind,false,false));
        REQUIRE(w.wet>=0.f&&w.wet<=1.f&&w.fog>0.f);
        if(!fall)continue;
        for(int i=0;i<sky::BatchSize;++i)for(double sec:{0.,.25,5.,340.,7261.}) {
            const auto p=sky::particle(w.kind,i,sec,sec*20.);
            REQUIRE(p.x>3.f&&p.x<28.f&&p.y>-11.f&&p.y<11.f&&p.z>=.59f&&p.z<12.01f);
            REQUIRE(p.width>0.f&&p.length>0.f);
            REQUIRE((p.length<.1f)==(w.kind==EOTWeather::Snow));
        }
    }
    std::cout<<"PASS "<<found.size()<<" services x 5 weather types, "<<options<<" selections, pointer hits, cancel/resume, 3 distant lightning/thunder events, tunnel suppression and particle bounds.\n";
    return 0;
}
