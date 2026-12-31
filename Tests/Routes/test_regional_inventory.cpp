#include "DepartureBoard.h"
#include "Data/OTDataValidator.h"
#include "RouteRestrictions.h"
#include "KosugiDistance.h"
#include "Transfers.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <set>
using namespace ot;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<std::endl;return 1;} } while(false)
int main(){
    game::DepartureBoard board;
    std::set<std::string> paths,services;
    std::set<int> slots;
    size_t withTransfers=0,calls=0;
    for(bool slice:{false,true}){
        std::ifstream f(std::string(OT_REPO_ROOT)+(slice?"/Data/Slice/kurihama_zushi_slice.json":"/Data/Routes/yokosuka_local.json"));
        std::ostringstream raw;raw<<f.rdbuf();
        data::ScenarioBundle pack;
        std::vector<data::Diagnostic> errors;
        CHECK(f && data::loadScenarioBundleFromJson(raw.str(),pack,errors));
        if(!slice){
            CHECK(game::appendTokyo(pack)&&game::appendChiba(pack)&&game::appendDown(pack));
            CHECK(game::sotetsu::append(pack)&&game::hapi::append(pack)&&game::tokyu::append(pack));
            CHECK(game::expansion::append(pack)&&game::extendKosugi(pack));
        }
        for(auto& trip:pack.services)CHECK(game::applyRestrictions(pack,trip));
        CHECK(data::validateScenarioBundle(pack).ok && board.read(pack,slice));
        for(const auto& t:pack.services){
            CHECK(services.insert(t.id).second);
            paths.insert(t.pathId);
            const auto row=std::find_if(board.services.begin(),board.services.end(),[&](const auto& x){return x.serviceId==t.id;});
            CHECK(row!=board.services.end() && slots.insert(row->slot).second);
            const auto& d=*row;
            const auto group=game::DepartureBoard::routeOf(d);
            int changes=0;
            CHECK(t.calls.size()==d.calls.size() && t.calls.size()>=2);
            for(size_t i=1;i<t.calls.size();++i){
                const auto& c=t.calls[i];
                CHECK(c.vertex>t.calls[i-1].vertex && c.arrS>=t.calls[i-1].depS);
                if(game::connections(c.nodeId,t.calls.back().nodeId,t.id).count)++changes;
            }
            calls+=t.calls.size();
            if(changes)++withTransfers;
            std::cout<<d.slot<<'\t'<<t.pathId<<'\t'<<t.id<<'\t'<<game::DepartureBoard::info[group].name
                <<'\t'<<d.calls.front()<<'\t'<<d.calls.back()<<'\t'<<t.formationId<<'\t'<<d.cars
                <<'\t'<<d.kind()<<'\t'<<t.calls.size()<<'\t'<<changes<<'\n';
        }
    }
    std::cerr<<paths.size()<<" paths "<<services.size()<<" services "<<calls<<" calls "<<withTransfers<<" services with interchanges\n";
    CHECK(services.size()==game::expansion::Last+1 && *slots.begin()==0 && *slots.rbegin()==game::expansion::Last);
}
