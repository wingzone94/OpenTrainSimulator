#include "Hapi.h"
#include "SotetsuMeets.h"
#include "ConsistDatums.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <sstream>
#include <set>
#include <iostream>
#define REQUIRE(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;}}while(false)
int main(){
    using namespace ot;
    namespace so=game::sotetsu;
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<file.rdbuf();
    data::ScenarioBundle b;
    std::vector<data::Diagnostic> errors;
    REQUIRE(data::loadScenarioBundleFromJson(raw.str(),b,errors));
    REQUIRE(game::appendTokyo(b)&&game::appendChiba(b)&&game::appendDown(b));
    REQUIRE(so::append(b)&&game::hapi::append(b));
    REQUIRE(data::validateScenarioBundle(b).ok);
    int tested=0;
    for(const auto& s:b.services)if(so::active(s.id)){
        std::set<int> types;
        for(const auto& c:so::Crossings){
            REQUIRE(c.stock>=0 && c.stock<9 && types.insert(c.stock).second);
            REQUIRE(c.stock>=5 || c.chainage>6900);
            const auto x=s.calls.front().nodeId=="so_yokohama"?c.chainage:24600-c.chainage;
            double t=so::passTime(s,x);
            REQUIRE(t>0 && t<s.calls.back().arrS);
            REQUIRE(std::abs(so::position(s,c,t)-x)<.00001);
            REQUIRE(so::position(s,c,t+1)<x);
        }
        REQUIRE(types.size()==9);
        ++tested;
    }
    REQUIRE(tested==24);
    REQUIRE(b.units.back().carIds==std::vector<std::string>({"c_hp521","c_hp520"}));
    data::PhysicalCar motor{},trailer{};
    motor.series=trailer.series=data::TrainSeries::Series521;
    motor.unitNumber=2;trailer.unitNumber=1;
    motor.carSpecId="c_hp521";trailer.carSpecId="c_hp520";
    auto cars=game::renderConsist({motor,trailer});
    REQUIRE(cars.size()==2 && !cars[0].layout.reverse && cars[1].layout.reverse);
    REQUIRE(!cars[0].layout.collector && cars[1].layout.collector);
    REQUIRE(std::abs(cars[1].tail+40.2)<.001);
    for(auto& car:cars){
        const auto& g=car.layout.geometry();
        REQUIRE(car.layout.hf01 && g.portals==3);
        for(int k=0;k<3;++k){
            REQUIRE(car.door(k)>car.tail+1.3 && car.door(k)<car.nose-1.3);
            REQUIRE(std::abs(game::leafCenter(g,k,1,1)-game::leafCenter(g,k,1,0)-.65)<.001);
        }
    }
}
