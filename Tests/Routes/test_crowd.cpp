// The train chooser tells crew and estimated load for every train.
#include "Crowd.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
using namespace ot;
using game::Crew;
static bool load(const char* name,data::ScenarioBundle& pack) {
    std::ifstream file(std::string(OT_REPO_ROOT)+"/Data/"+name);std::ostringstream raw;raw<<file.rdbuf();
    std::vector<data::Diagnostic> errors;return data::loadScenarioBundleFromJson(raw.str(),pack,errors);
}
#define CHECK(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<"\n";++bad;}}while(false)
int main() {
    data::ScenarioBundle pack,slice;int bad=0;
    if(!load("Routes/yokosuka_local.json",pack) || !load("Slice/kurihama_zushi_slice.json",slice))return 2;
    if(!(game::appendTokyo(pack) && game::appendChiba(pack) && game::appendDown(pack) && game::sotetsu::append(pack) &&
        game::hapi::append(pack) && game::tokyu::append(pack) && game::expansion::append(pack)))return 2;
    game::DepartureBoard board;CHECK(board.read(pack,false) && board.read(slice,true));
    std::map<Crew,int> crews;int seen=0;
    for(const auto& d:board.services) {
        ++seen;++crews[game::crewOf(d)];
        const int load=game::crowdOf(d),step=game::crowdStep(load);
        CHECK(load>=5 && load<=180 && load%5==0 && step>=1 && step<=5);
        CHECK(!game::seatsOnly(d) || load<=100);
        CHECK(std::string(game::crowdWord(d)).size()>0);
        // A limited express always has a conductor in this timetable.
        CHECK(!game::seatsOnly(d) || game::crewOf(d)==Crew::Conductor);
        CHECK(d.cars<=8 || game::crewOf(d)!=Crew::OneMan || d.serviceId.rfind("svc_b3_q",0)==0); // ten cars on the Toyoko Line
    }
    CHECK(seen==game::expansion::Last+1);
    const auto at=[&](int slot)->const game::Departure&{return board.services[size_t(board.rowFor(slot))];};
    for(const int slot:{40,41,52,57,61,68,71,83,114,115,116,130,131})CHECK(game::crewOf(at(slot))==Crew::OneMan);
    for(const int slot:{74,75,76})CHECK(game::crewOf(at(slot))==Crew::Partly);
    for(const int slot:{0,16,53,54,58,64,72,77,89,102,125,132})CHECK(game::crewOf(at(slot))==Crew::Conductor);
    // A through train keeps its own body when seen from outside.
    int visitors=0;
    for(const auto& w:game::expansion::Workings)if(w.model<=game::expansion::Guest5050 && w.model>=game::expansion::Guest233){
        ++visitors;CHECK(game::expansion::visiting(w.route));
    }
    CHECK(visitors>=8);
    // The rush hour is fuller than noon on the same line.
    CHECK(game::crowdOf(at(77))>game::crowdOf(at(79)));
    CHECK(game::crowdOf(at(133))>game::crowdOf(at(132)));
    CHECK(game::crowdOf(at(98))>game::crowdOf(at(100)));
    std::cout<<(bad?"FAIL ":"PASS ")<<seen<<" trains, one person "<<crews[Crew::OneMan]<<", partly "<<crews[Crew::Partly]<<", with conductor "<<crews[Crew::Conductor]<<"\n";
    return bad?1:0;
}
