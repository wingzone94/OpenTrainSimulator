#include "Showroom.h"
#include "DeparturePreview.h"
#include <cmath>
#include "PauseMenu.h"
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
    // Project the front 1.5 m of the vehicle onto the 1280 x 720 board.
    // A short cab and a long sleeper use the same coupler-relative frame.
    for(bool practice:{false,true})for(float roof:{430.f,505.f}){
        const auto f=DeparturePreview::frame(practice,roof);
        const double rad=std::acos(-1.)/180.,a=f.yaw*rad,b=f.pitch*rad;
        const double lens=640./std::tan(f.fov*rad*.5);
        bool clear=true;
        for(double nose:{815.,1000.,1083.5})for(double x:{nose-150.,nose+12.})
            for(double y:{-170.,170.})for(double z:{21.,25.+roof}){
                const double dx=nose+f.back-x,dy=f.side-y,dz=z-f.height;
                const double forward=dx*std::cos(a)+dy*std::sin(a);
                const double depth=forward*std::cos(b)-dz*std::sin(b);
                const double u=640.+lens*(dy*std::cos(a)-dx*std::sin(a))/depth;
                const double v=360.-lens*(dz*std::cos(b)+forward*std::sin(b))/depth;
                clear=clear && depth>0 && u>710 && u<1240 && v>8 &&
                    v<(practice?DepartureBoard::taskTop:DepartureBoard::cardTop)-8;
            }
        check(clear,practice?"preview clears coupling shortcut":"preview clears settings card");
    }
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
    check(board.active() && !board.routes() && board.count()==5 && board.choice==0,"title has five entries, no quit");
    board.move(-1);
    check(board.choice==4 && board.entry(4)==ot::game::DepartureBoard::Entry::Settings,"title wraps to its last entry");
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
    board.pane=P::Stations;board.startAt(0);
    {
        // The route map: each station answers where it is drawn, and the arrows reach all of them.
        const auto halts=board.halts();const int n=int(halts.size());
        bool own=n>1,fits=true;
        for(int i=0;i<n;++i){
            if(halts[i].call>=0)board.startAt(halts[i].call);
            const int first=board.mapFirst(board.mapIndex(halts),n);
            if(i<first || i>=first+board.mapColumns(n))continue;
            const auto p=DepartureBoard::haltAt(i-first,n);
            fits=fits && p.x>=20 && p.x<=DepartureBoard::width-20 && p.y>DepartureBoard::listTop && p.y+35<650;
            const auto hit=board.hit(p.x,p.y);
            const bool may=halts[i].call>=0 && halts[i].call<=board.lastStart();
            own=own && (may?hit.zone==Z::Station && hit.index==halts[i].call:hit.zone==Z::None);
        }
        check(own && fits,"stations of the map answer to their own place");
        std::set<int> visited{0};
        board.startAt(0);
        for(int k=0;k<200;++k){board.mapMove(1,0);visited.insert(board.from);}
        check(int(visited.size())==board.lastStart()+1,"the arrows run along the whole line");
        const int far=board.from;board.mapMove(0,-1);check(n<=7 || board.from<far,"and from row to row");
        board.startAt(0);
    }
    board.step(-9);check(board.pane==P::Companies && board.stage()==0,"back to the companies");
    board.home(false);board.routesPage();
    check(board.selection==4 && board.current().node=="tateyama","return to the highlighted row");
    board.home(true);
    check(board.count()==6 && board.resume && board.choice==0,"resume is first after a pause");
    {
        using E=DepartureBoard::Entry;
        board.nudge(0,1);check(board.entry(board.choice)==E::Routes,"down from resume to the timetable");
        board.nudge(0,1);check(board.entry(board.choice)==E::Showroom,"then to the vehicle hall");
        board.nudge(1,0);check(board.entry(board.choice)==E::Coupling,"right to the coupling game");
        board.nudge(0,1);check(board.entry(board.choice)==E::Settings,"down to the settings");
        board.nudge(0,1);check(board.choice==0,"and round to the top");
        board.nudge(0,-1);board.nudge(1,0);check(board.entry(board.choice)==E::Settings,"up and right reaches settings");
        {
            using namespace ot::pause;
            // Every row once, the old numbers, and no overlap of the areas.
            int row=Resume,sum=0;bool own=true;
            for(int i=0;i<RowCount;++i){
                sum|=1<<row;own=own && indexOf(row)==i;
                const float y=rowTop(i)+Panel::RowH*.5f;
                const auto name=touch(Panel::ListX+30,y),less=touch(Panel::ValueX+16,y),more=touch(Panel::ListX+Panel::ListW-24,y);
                own=own && name.row==row && !name.delta && less.row==row && more.row==row &&
                    less.delta==(Items[i].value?-1:0) && more.delta==(Items[i].value?1:0);
                if(i)own=own && rowTop(i)>=rowTop(i-1)+Panel::RowH;
                row=step(row,1);
            }
            check(sum==(1<<RowCount)-1 && row==Resume && own,"pause rows in groups, each with its own area");
            check(step(Resume,-1)==Quit && step(Quit,1)==Resume && rowTop(RowCount-1)+Panel::RowH<=Panel::HintY,"up from the top reaches the end");
            check(touch(Panel::ListX+30,headTop(1)+3).row<0 && touch(-5,200).row<0 && touch(100,Panel::HintY+5).row<0,"headings are not buttons");
            check(Items[indexOf(3)].row==Automatic && Items[indexOf(5)].row==Map && Quit==8,"row numbers are unchanged");
        }
        bool cards=true;
        for(int i=0;i<board.count();++i){const auto c=board.card(i);cards=cards && board.cardAt(c.x+3,c.y+3)==i && board.cardAt(c.x+c.w-3,c.y+c.h-3)==i;}
        check(cards && board.cardAt(-5,300)<0 && board.cardAt(600,300)<0,"each card answers to its own area");
        Showroom hall;ot::traffic::Sightings seen;
        hall.open(board,seen);
        std::set<std::string> names;
        for(int i:hall.driven)names.insert(stockTitle(board.services[i]));
        check(!hall.driven.empty() && names.size()==hall.driven.size(),"the hall shows each class once");
        check(int(hall.met.size())==seen.total(),"trains not met yet stay out of the hall");
        const int total=int(hall.driven.size());
        hall.move(-1);check(hall.row()==total-1,"the hall list wraps");
        hall.tab(true);check(hall.item()==hall.met.front() && !hall.wholeTrain(board),"the second list keeps its own place");
        const auto pick=hall.hit(20,Showroom::listTop+5);
        check(pick.zone==Showroom::Zone::Row && pick.index==hall.first(),"point at a train");
        {
            Showroom walk;walk.open(board,seen);bool every=true,strip=true;
            for(int i=0;i<int(walk.driven.size());++i){
                walk.choose(i);
                const auto& d=board.services[walk.item()];
                const int n=walk.cars(board);
                every=every && n==d.cars && walk.car==0;
                for(int k=0;k<n+3;++k)walk.walk(board,1);
                every=every && walk.car==n-1;
                for(int k=0;k<n;++k){
                    const auto at=walk.stripHit(Showroom::arrowWidth+(k+.5f)*Showroom::carWidth(n),Showroom::stripTop+4,n);
                    strip=strip && at.zone==Showroom::Zone::Car && at.index==k;
                }
                walk.walk(board,-1);every=every && walk.car==std::max(0,n-2);
            }
            check(every,"walk along every formation, car by car, and stop at its ends");
            check(strip && walk.stripHit(3,Showroom::stripTop+4,10).zone==Showroom::Zone::Before &&
                walk.stripHit(Showroom::barWidth-3,Showroom::stripTop+4,10).zone==Showroom::Zone::After &&
                Showroom::stripTop+Showroom::stripHeight<=Showroom::barTop,"each car of the strip answers to its own area");
            walk.choose(0);check(walk.car==0,"another class starts at its leading car");
            walk.tab(true);walk.walk(board,1);check(walk.cars(board)<2 || walk.car==1,"the trains met can be walked along as well");
        }
        hall.step(1);check(hall.look==1 && hall.angle==0.f,"turn to the front");
        hall.turn(.1f,9999.f,-9999.f);
        check(hall.look<0 && hall.height==1050.f && hall.radius==Showroom::minRadius,"free view keeps its limits");
    }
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
