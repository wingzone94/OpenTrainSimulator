#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <set>
#include <vector>

int main() {
    using namespace ot::game;
    using namespace ot::data;
    int pass=0,fail=0;
    auto check=[&](bool ok,const char* name) {
        std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';
        (ok?pass:fail)++;
    };
    auto load=[](const char* path,ScenarioBundle& bundle) {
        std::ifstream f(path);
        std::ostringstream raw;
        raw<<f.rdbuf();
        std::vector<Diagnostic> diags;
        return loadScenarioBundleFromJson(raw.str(),bundle,diags) && validateScenarioBundle(bundle).ok;
    };
    ScenarioBundle local,slice;
    if(!load(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json",local) ||
       !load(OT_REPO_ROOT "/Data/Slice/kurihama_zushi_slice.json",slice))return 2;
    check(appendTokyo(local) && validateScenarioBundle(local).ok,"validated Zushi to Tokyo service");
    check(!appendTokyo(local),"avoid duplicate service");
    DepartureBoard board;
    check(board.read(local,false) && board.read(slice,true),"read both packaged timetables");
    check(!board.active(),"benchmarks bypass title");
    board.home(false);
    check(board.active() && !board.routes() && board.count()==3 && board.choice==0,"title has coupling and settings, no quit");
    board.move(-1);
    check(board.choice==2,"title wraps to its last entry");
    board.move(1);
    board.routesPage();
    check(board.routes() && board.selection==0 && board.current().node=="ofuna","default is Ofuna");
    const auto& first=board.current();
    check(first.series==2 && first.cars==11 && first.seconds==2340 && first.stops==9 && first.slot==8,
          "11 car E235, 39 minute trip including all nine stations");
    const char* order[]={"ofuna","narita_airport","kashima_jingu","kimitsu","tateyama",
                         "kazusa_ichinomiya","ohara","katsuura","zushi"};
    std::set<int> seen;
    for(int row=0;row<9;++row) {
        board.choose(row);
        const auto& trip=board.current();
        const auto& service=row==8?slice.services.at(0):local.services.at((row+7)%8);
        check(trip.node==order[row] && trip.origin=="久里浜" && trip.serviceId==service.id &&
              trip.slot==(row==8?0:row==0?8:row) && seen.insert(trip.slot).second &&
              size_t(trip.stops)==service.calls.size() && trip.seconds==service.calls.back().arrS-service.calls.front().depS,
              order[row]);
    }
    board.choose(9);
    const auto& tokyo=board.current();
    check(tokyo.slot==TokyoSlot && tokyo.origin=="逗子" && tokyo.node=="tokyo" &&
          tokyo.series==2 && tokyo.cars==15 && tokyo.stops==14 && tokyo.seconds==3525 &&
          seen.insert(tokyo.slot).second,"Tokyo local service");
    size_t listed=0;
    for(auto line:board.lines(0))listed+=board.trains(line).size();
    check(listed==10 && seen.size()==10,"all ten choices are listed once");
    board.choose(8);
    check(board.current().series==0 && board.current().slot==0 && board.current().seconds==1140,"113 slice");
    board.choose(4);
    check(board.current().mixed && board.current().cars==15 && std::string(board.current().corridor())=="内房線",
          "Tateyama mixed formation");
    using P=DepartureBoard::Pane;using Z=DepartureBoard::Zone;
    const int most=int(board.current().calls.size())-2;
    check(board.from==0 && board.lastStart()==most && board.current().times.size()==board.current().calls.size(),"starts at the origin");
    board.routesPage();board.pane=P::Trains;board.step(1);board.move(1);board.move(1);
    check(board.pane==P::Stations && board.from==2 && board.selection==4,"arrow keys pick a later station");
    board.move(-9);check(board.from==0,"no station before the origin");
    board.startAt(99);check(board.from==most,"the terminus is not a start");
    board.apply(board.cardHit(DepartureBoard::stationLeft+5,DepartureBoard::stationTop+4,500));
    check(board.from==most-1,"left arrow");
    board.apply(board.cardHit(500-25,DepartureBoard::stationTop+4,500));
    check(board.from==most,"right arrow");
    bool pointed=true;
    for(int i=0;i<=most;++i){
        const float x=DepartureBoard::trackInset+(500.f-2*DepartureBoard::trackInset)*i/(most+1);
        board.apply(board.cardHit(x,DepartureBoard::trackTop+5,500));
        pointed=pointed && board.from==i;
    }
    check(pointed,"point at any station on the line");
    check(board.cardHit(200,DepartureBoard::cardTop+5,500).zone==Z::None &&
          board.cardHit(-3,DepartureBoard::stationTop+4,500).zone==Z::None,"nothing else is a button");
    board.choose(5);check(board.from==0,"another train starts at its origin");board.choose(4);
    board.step(-9);check(board.pane==P::Lines,"back to the lines");
    board.home(false);board.routesPage();
    check(board.selection==4 && board.current().node=="tateyama","return to the highlighted row");
    board.home(true);
    check(board.count()==4 && board.resume && board.choice==0,"resume is first after a pause");
    board.leave();
    check(!board.active() && !board.resume,"resume dismisses the menu");
    DepartureBoard invalid;
    check(!invalid.read(slice,false) && !invalid.read(local,true),"do not confuse slice and through packs");
    slice.services.front().calls.clear();
    check(!invalid.read(slice,true),"reject an empty timetable");
    local.formations.clear();
    check(!invalid.read(local,false),"reject missing formation");
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
