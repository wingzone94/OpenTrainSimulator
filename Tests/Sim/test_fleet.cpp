#include "CarLayout.h"
#include "HudLayout.h"
#include "RouteGuide.h"
#include "Data/OTDataValidator.h"
#include "Sim/OTHudModel.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>
using namespace ot::data;
using namespace ot::game;
int main(){
    int ok=0,bad=0;
    auto check=[&](bool b,const char* label){
        if (b) ++ok;else ++bad;
        std::cout<<(b?"PASS ":"FAIL ")<<label<<"\n";
    };
    std::ifstream f(OT_REPO_ROOT "/Data/Routes/yokosuka_sobu_network.json");
    std::ostringstream raw;raw<<f.rdbuf();ScenarioBundle data;std::vector<Diagnostic> diags;
    if (!loadScenarioBundleFromJson(raw.str(),data,diags))return 2;
    auto lookup=[&](const char* name){return *std::find_if(data.formations.begin(),data.formations.end(),[&](auto& x){return x.id==name;});};
    auto solve=[&](Formation form){
        ResolvedFormation out;
        if(!composeFormation(form,data.units,data.carSpecs,true,1,out,diags))std::exit(2);
        return out;
    };
    auto count=[](const ResolvedFormation& r){
        return std::count_if(r.cars.begin(),r.cars.end(),[](const auto& c){return carLayout(c).green();});
    };
    for (auto name:{"f_113_11","f_e217_11","f_e235_11"}){
        auto unit=lookup(name);
        auto r=solve(unit);
        check(count(r)==2,"two Green coaches in main");
        check(carLayout(r.cars.at(6)).kind==CarKind::Green5 && carLayout(r.cars.at(7)).kind==CarKind::Green4,"cars 5 and 4");
        check(carLayout(r.cars[7]).twoDecks() && carLayout(r.cars[6]).twoDecks()==(r.cars[0].series!=TrainSeries::Series113),"Green 4/5 deck profiles");
        check(carLayout(r.cars[0]).geometry().portals==(r.cars[0].series==TrainSeries::Series113?3:4),"passenger door count");
        check(carLayout(r.cars[7]).geometry().portals==2,"Green doors");
        check(!carLayout(r.cars.front()).reverse && carLayout(r.cars.back()).reverse,"outward cab ends");
        unit.units[0].reverse=true;
        auto rev=solve(unit);
        check(carLayout(rev.cars[3]).kind==CarKind::Green4 && carLayout(rev.cars[4]).kind==CarKind::Green5,"numbers survive reversal");
        check(!carLayout(rev.cars.front()).reverse && carLayout(rev.cars.back()).reverse,"reversed cab orientation");
    }
    auto pair=lookup("f_mix_15");
    const auto mixed=solve(pair);
    check(mixed.cars.size()==15 && count(mixed)==2,"no extra Green car in an extension");
    check(carLayout(mixed.cars[10]).reverse && !carLayout(mixed.cars[11]).reverse,"coupled ends face each other");
    check(carLayout(mixed.cars[11]).series==1 && carLayout(mixed.cars[10]).series==0,"separate series in mixed consist");
    pair.units.erase(pair.units.begin());const auto cut=solve(pair);
    check(cut.cars.size()==4 && count(cut)==0,"Kisarazu extension only");
    auto g=carLayout(mixed.cars.front()).geometry();
    check(std::abs(leafCenter(g,1,1,0)-leafCenter(g,1,-1,0)-g.leaf)<.001,"closed door");
    check(std::abs(leafCenter(g,1,1,1)-leafCenter(g,1,-1,1)-g.leaf*3)<.001,"open door");
    HudPreference p;
    check(p.position(1280,348,22)==910,"upper right default");
    p.open();p.toggle();
    check(p.position(1280,348,22,true)==466 && p.position(1280,348,22)==910,"draft only");
    p.open();check(p.draft==p.active,"cancel");
    p.toggle();p.apply();check(p.active==HudLocation::CenterPill,"commit pill");
    p.load(99);check(p.active==HudLocation::TopRight,"invalid persisted choice");
    check(scheduledSeconds(240,0,1)==43440,"noon service clock");
    check(scheduledSeconds(14400,0,3)==0,"midnight rollover");
    check(scheduledSeconds(86780,86110,0)==380,"absolute schedule preserved");
    const auto& s=data.services[0];
    const auto val=validateScenarioBundle(data);
    ot::sim::Snapshot snap;
    const auto h=ot::sim::buildHudDisplay(snap,s,val.resolvedPaths.at(0),{});
    check(h.nextArrivalS==s.calls.at(1).arrS,"scheduled next arrival");
    snap.callIndex=s.calls.size()-1;
    check(!ot::sim::buildHudDisplay(snap,s,val.resolvedPaths.at(0),{}).nextArrivalS,"no fabricated arrival at terminal");
    std::map<std::string,std::string> names;
    for (const auto& n:data.nodes) names[n.id]=n.name;
    RouteGuide guide;
    guide.build(val.resolvedPaths.at(0),s,names);
    const auto& points=guide.points;
    auto locate=[&](const std::string& name) {
        return std::find_if(points.begin(),points.end(),[&](const GuidePoint& x){return x.name==name;});
    };
    auto sequence=[&](std::vector<std::string> list) {
        auto pos=locate(list.front());
        for(const auto& name:list) {
            if(pos==points.end() || pos->name!=name)return false;
            ++pos;
        }
        return true;
    };
    check(std::is_sorted(points.begin(),points.end(),[](const auto& a,const auto& b){return a.atM<b.atM;}),"ordered guide");
    check(sequence({"横浜","東神奈川","新子安","鶴見","川崎","新川崎","蒲田","武蔵小杉","大森","西大井","大井町","品川"}),"Yokohama to Shinagawa");
    check(sequence({"馬喰町","両国","錦糸町","亀戸","平井","新小岩","小岩","市川","本八幡","下総中山","西船橋","船橋"}),"Bakurocho to Funabashi");
    check(sequence({"船橋","東船橋","津田沼","幕張本郷","幕張","新検見川","稲毛","西千葉","千葉"}),"Funabashi to Chiba");
    check(sequence({"千葉","東千葉","都賀","四街道","物井","佐倉","酒々井","成田"}),"Sobu and Narita lines");
    check(locate("平井")!=points.end() && locate("平井")->kind==GuideKind::Parallel && locate("平井")->line=="中央・総武線","local line is a guide point");
    check(locate("物井")!=points.end() && locate("物井")->kind==GuideKind::Pass,"Monoi does not create a stop");
    check(locate("横浜")!=points.end() && guide.next(locate("横浜")->atM) && guide.next(locate("横浜")->atM)->name=="東神奈川","boundary advances exactly once");
    check(!guide.next(val.resolvedPaths.at(0).cumulativeM.back()),"no guide beyond terminus");
    const auto& coast=data.services.at(2);
    const auto& cp=*std::find_if(val.resolvedPaths.begin(),val.resolvedPaths.end(),[&](const ResolvedPath& q){
        return q.vertexNodeIds.back()==coast.calls.back().nodeId;});
    guide.build(cp,coast,names);
    check(locate("物井")==points.end() && locate("酒々井")==points.end() && locate("木更津")!=points.end(),"Kimitsu clears Narita branch");
    std::cout<<ok<<" passed, "<<bad<<" failed\n";
    return bad?1:0;
}
