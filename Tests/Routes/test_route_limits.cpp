#include "Data/OTDataValidator.h"
#include "DownService.h"
#include "RouteRestrictions.h"
#include "RouteSignals.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <iostream>
#include <cstdlib>
using namespace ot;
#define VERIFY(x) do{if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(false)
int main(){
    std::ifstream in(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<in.rdbuf();
    data::ScenarioBundle pack;
    std::vector<data::Diagnostic> errors;
    VERIFY(data::loadScenarioBundleFromJson(raw.str(),pack,errors));
    VERIFY(game::appendTokyo(pack) && game::appendChiba(pack) && game::appendDown(pack));
    for(auto& s:pack.services)VERIFY(game::applyRestrictions(pack,s));
    VERIFY(data::validateScenarioBundle(pack).ok);
    int count=0;
    for(const auto& s:pack.services){
        const bool down=s.pathId=="p_chiba_kurihama";
        if(!down && s.pathId!="p_kurihama_chiba")continue;
        ++count;
        double pos=0;
        for(const auto& b:s.speedBands){
            VERIFY(b.startM==pos && b.endM>b.startM);
            if(b.noticeM)VERIFY(*b.noticeM>=0 && *b.noticeM<b.startM);
            pos=b.endM;
        }
        VERIFY(pos==60000.);
        auto speed=[&](double m){
            for(const auto& b:s.speedBands)if(m>=b.startM && m<b.endM)return int(std::round(b.limitMps*3.6));
            return -1;
        };
        VERIFY(speed(down?54500.:0.)==65);
        VERIFY(speed(down?40500.:5500.)==95);
        VERIFY(speed(down?17000.:38500.)==100);
        VERIFY(speed(down?0.:43000.)==120);
        if(down){
            VERIFY(speed(47088.9)==95 && speed(47089.)==55 && speed(48000.)==95);
        }else VERIFY(speed(12666.)==95 && speed(19500.)==120);
        sim::Snapshot snap;
        snap.callIndex=down?21:4;
        VERIFY(!game::zushiReleased(snap,s));
        ++snap.callIndex;
        snap.phase=sim::RunPhase::Stopped;
        VERIFY(game::zushiReleased(snap,s));
        using Lamp=game::RouteLamp;
        VERIFY(game::routeLamp(down,down?11717.:12038.,false,false)==Lamp::Red);
        VERIFY(game::routeLamp(down,down?11717.:12038.,false,true)==Lamp::Green);
        VERIFY(game::routeLamp(down,down?12666.:11517.,false,false)==Lamp::Yellow);
        VERIFY(game::routeLamp(down,11717.,true,true)==Lamp::Red);
    }
    VERIFY(count==6);
    sim::Snapshot s;
    s.phase=sim::RunPhase::Running;
    s.limitMps=95./3.6;
    s.speedMps=27.;
    VERIFY(game::restrictionBrake(s));
    s.speedMps=25.;
    s.notice=sim::SpeedNotice{1000.,55./3.6};
    VERIFY(!game::restrictionBrake(s));
    s.pathM=900.;
    VERIFY(game::restrictionBrake(s));
    s.speedMps=15.;
    VERIFY(!game::restrictionBrake(s));
    s.phase=sim::RunPhase::Joining;
    s.speedMps=28.;
    VERIFY(!game::restrictionBrake(s));
    std::cout<<"PASS 6 through services\n";
}
