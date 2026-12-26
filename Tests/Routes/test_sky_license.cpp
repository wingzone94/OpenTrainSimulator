// The game picks the weather until one section has been driven.
#include "DepartureBoard.h"
#include <iostream>
#include <map>
#include <set>
using namespace ot;using namespace ot::weather;using Board=game::DepartureBoard;
#define CHECK(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<"\n";++bad;}}while(false)
int main() {
    int bad=0;
    License none,some;
    CHECK(none.count()==0 && License::all().count()==Count);
    some.owned=License::bit(EOTWeather::Rain)|License::bit(EOTWeather::Blizzard);CHECK(some.count()==2);
    License full=none;CHECK(full.unlock() && !full.unlock() && full.count()==Count);
    License stored;CHECK(stored.load(full.encode()) && !stored.unlock());
    License back;CHECK(back.load(some.encode()) && back.owned==some.owned);
    CHECK(back.load("OpenTrain weather 1\r\nsnow\r\nunknown\r\n") && back.owned==License::bit(EOTWeather::Snow));
    const auto kept=back.owned;CHECK(!back.load("") && !back.load("other\nsnow\n") && back.owned==kept);
    // The draw reaches every weather, clear and cloudy most of all.
    std::map<EOTWeather,int> seen;for(int i=0;i<=5000;++i)++seen[draw(i/5000.)];
    CHECK(int(seen.size())==Count && seen[EOTWeather::Clear]>seen[EOTWeather::Rain] && seen[EOTWeather::Typhoon]<200);
    CHECK(draw(-3.)==draw(0.) && draw(0./0.)==draw(0.));
    // Unlocked: W reaches all ten and the pick of the game.
    {Board all;all.guide(full,EOTWeather::Snow);std::set<int> turn;for(int i=0;i<=Count;++i){all.changeWeather(1);turn.insert(all.automatic?-1:int(all.forecast));}CHECK(int(turn.size())==Count+1 && all.automatic);}
    // A list with nothing in it turns only to the pick of the game.
    Board b;b.guide(none,EOTWeather::Fog);b.routesPage(EOTWeather::Clear);
    CHECK(b.automatic && b.forecast==EOTWeather::Fog);
    b.changeWeather(1);CHECK(b.automatic && b.forecast==EOTWeather::Fog && b.refused==row(EOTWeather::Fog));
    for(int i=0;i<Count;++i){b.apply(b.cardHit(Board::weatherX(i,500.f),Board::weatherY(i),500.f));CHECK(b.automatic && b.forecast==EOTWeather::Fog && b.refused==i);}
    // Two weathers: W goes round both and the pick of the game.
    b.guide(some,EOTWeather::Snow);std::set<int> turn;
    for(int i=0;i<3;++i){b.changeWeather(1);turn.insert(b.automatic?-1:int(b.forecast));CHECK(b.refused<0);}
    CHECK(turn==(std::set<int>{-1,int(EOTWeather::Rain),int(EOTWeather::Blizzard)}) && b.automatic && b.forecast==EOTWeather::Snow);
    b.changeWeather(-1);CHECK(!b.automatic && b.forecast==EOTWeather::Blizzard);
    const auto pick=b.cardHit(40.f,Board::weatherTop+Board::weatherRow+10.f,500.f);
    CHECK(pick.zone==Board::Zone::Weather && pick.index==Count);b.apply(pick);CHECK(b.automatic && b.forecast==EOTWeather::Snow);
    b.takeWeather(row(EOTWeather::Rain));b.routesPage(EOTWeather::Rain);CHECK(!b.automatic && b.forecast==EOTWeather::Rain);
    CHECK(nextOwned(EOTWeather::Rain,some)==EOTWeather::Blizzard && nextOwned(EOTWeather::Blizzard,some)==EOTWeather::Rain);
    CHECK(nextOwned(EOTWeather::Fog,none)==EOTWeather::Fog);
    // Without guidance every check chooses freely and the button is not there.
    Board free;CHECK(free.open(EOTWeather::Typhoon) && free.cardHit(40.f,Board::weatherTop+Board::weatherRow+10.f,500.f).zone==Board::Zone::None);
    // Sections: a stop in one weather counts, a change or a jump does not.
    Section run;uint64_t t=0;const auto rain=EOTWeather::Rain,snow=EOTWeather::Snow;
    const auto step=[&](size_t stops,EOTWeather w,uint64_t dt=2){t+=dt;return run.update(1,t,stops,w);};
    CHECK(!step(0,rain) && !step(0,rain) && step(1,rain) && !step(1,rain) && step(2,rain));
    CHECK(!step(2,snow) && !step(3,snow) && !step(3,snow) && step(4,snow));
    CHECK(!step(5,snow,40000) && step(6,snow));
    CHECK(!step(9,snow) && step(10,snow));
    CHECK(!run.update(2,0,1,snow) && !run.update(2,2,1,snow) && run.update(2,4,2,snow));
    std::cout<<(bad?"FAIL ":"PASS ")<<"weather license\n";
    return bad?1:0;
}
