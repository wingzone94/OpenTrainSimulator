#include "ConsistDatums.h"
#include "Headboard.h"
#include "StationNumbers.h"
#include "Transfers.h"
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
    check(headboardPage("",true)==0 && headboardPage("kimitsu",true)==0,"exhibit defaults independent of service");
    check(headboardPage("",false)==-1 && headboardPage("bve_import",false)==-1,"unassigned headboards stay dark");
    check(headboardPage("kurihama",false)==12 && headboardPage("chiba",false)==11,"separate direction rolls");
    check(headboardPage("zushi",false)==8,"113 local has separate service and destination rolls");
    int destination=1;
    for (const auto& train:data.services) {
        check(!train.calls.empty() && headboardPage(train.calls.back().nodeId,false)==destination,
              "destination resolves the correct bilingual atlas page");
        ++destination;
    }
    check(stationIcon("逗子")==5 && stationIcon("成田空港")==36,"terminal icon slots match both headboards");
    check(stationIcon("空港第２ビル")==35 && stationIcon("保土ヶ谷")==11,"variant spellings point to one icon");
    check(stationIcon("君津")==-1 && stationIcon("架空")==-1,"no invented station codes");
    check(kStationNumbers[stationIcon("東神奈川")].code=="JK13" &&
          kStationNumbers[stationIcon("亀戸")].code=="JB23","parallel services use the correct line");
    bool unpacked=true;
    for(int i=0;i<numStations;++i) {
        const auto r=iconRect(i,true);
        unpacked=unpacked && r.u>=0 && r.v>=0 && r.u+r.w<=1024 && r.v+r.h<=1024 &&
                 stationIcon(kStationNumbers[i].name)==i;
    }
    check(unpacked,"station number atlas within bounds and names unique");
    int tabs=0;
    for(int i=0;i<numStations;++i) {
        const auto& station=kStationNumbers[i];
        auto hub=stationHub(station.name);
        const bool tall=iconRect(i).h==124;
        check(tall==(!hub.empty()) && (!tall || hub.size()==3),"tab visible exactly at interchanges");
        if(tall)++tabs;
    }
    check(tabs==8 && stationHub("武蔵小杉")=="MKG" && stationHub("新橋")=="SMB" &&
          stationHub("戸塚")=="TTK" && stationHub("横浜")=="YHM" && stationHub("川崎")=="KWS" &&
          stationHub("大船")=="OFN" && stationHub("品川")=="SGW" && stationHub("東京")=="TYO",
          "seven JO interchanges and parallel Kawasaki");
    check(transferHub("横浜","JT05")=="YHM" && transferHub("横浜","KK37").empty() &&
          transferHub("新橋","A10").empty() && stationHub("千葉").empty(),"JR station tab scope");
    check(stationIcon("空港第2ビル")==35,"halfwidth and fullwidth airport digit");
    bool lineNames=true;
    for (const auto& n:data.nodes) lineNames=lineNames && stationLine(n.name,"narita_airport")[0]!=0;
    for (const auto& a:kAnchors) lineNames=lineNames && std::string_view(stationLine(a.name,"narita_airport"))==a.line;
    check(lineNames && !stationLine("架空","")[0],"all guide anchors and vertices have the correct line");
    check(std::string_view(stationLine("蘇我","kimitsu"))=="内房線" &&
          std::string_view(stationLine("蘇我","ohara"))=="外房線","shared approach follows destination");
    check(connectsSoon(true,true,400.) && connectsSoon(true,true,0.) && !connectsSoon(true,true,400.1) &&
         !connectsSoon(true,true,-.001),"transfer only in final 400m");
    check(!connectsSoon(true,false,180.) && !connectsSoon(false,true,180.),"no transfer in BVE, dwell or pause");
    const auto y=connections("yokohama","narita_airport");
    const auto t=connections("tokyo","narita_airport");
    check(y.count==8 && std::string_view(y.lines[1].code)=="JK12" && std::string_view(y.lines[7].code)=="B20",
          "Yokohama transfer includes JR and non-JR platforms");
    check(t.count==10 && std::string_view(t.lines[0].code)=="JY01" && !t.lines[9].code[0],
          "Tokyo fits on two pages and does not invent a Shinkansen number");
    check(connections("taura","zushi").count==0 && connections("kimitsu","kimitsu").count==0 &&
          connections("sodegaura","katsuura").count==0,"no panel for stations without changes");
    check(std::string_view(connections("zushi","zushi").lines[1].code)=="KK53" &&
          std::string_view(connections("narita_airport","narita_airport").lines[0].code)=="KS42",
          "last station still offers transfers");
    check(std::string_view(connections("soga","kimitsu").lines[1].name)=="外房線" &&
          std::string_view(connections("soga","kazusa_ichinomiya").lines[1].name)=="内房線",
          "Soga omits through direction");
    check(std::string_view(connections("narita","kashima_jingu").lines[1].name)=="成田線  空港方面" &&
          std::string_view(connections("narita","narita_airport").lines[1].name)=="成田線  佐原方面",
          "Narita offers only the other branch");
    bool withinPanel=true;
    for(const auto& train:data.services)for(const auto& call:train.calls) {
        const auto links=connections(call.nodeId,train.calls.back().nodeId);
        withinPanel=withinPanel && links.count>=0 && size_t(links.count)<=links.lines.size();
        for (int j=0;j<links.count;++j) {
            const auto& link=links.lines[j];
            const auto l=std::string_view(link.code).size();
            withinPanel=withinPanel && link.name[0] && (!l || l==3 || l==4) && link.rgb!=0;
        }
    }
    check(withinPanel,"all transfer labels fit ten rows, four code characters");
    const auto first=transferPage(8,239),last=transferPage(8,240);
    check(first.number==1 && first.first==0 && first.limit==4 && last.number==2 && last.first==4 &&
          last.limit==8 && transferPage(8,480).number==1,"Yokohama pages turn at four simulated seconds");
    check(transferPage(10,240).capacity==5 && transferPage(10,240).first==5 &&
          transferPage(10,240).limit==10,"five transfers on each Tokyo page");
    check(transferPage(5,0).capacity==3 && transferPage(5,240).capacity==3 &&
          transferPage(5,240).limit==5 && transferPage(5,240).first==3,"Chiba keeps the same box without a blank link");
    check(transferPage(3,481).number==1 && transferPage(3,481).total==1,"one page without an extra counter");
    bool slices=true;
    for (int count=0;count<=10;++count) {
        const auto a=transferPage(count,0),b=transferPage(count,240);
        slices=slices && a.first==0 && a.limit<=5 && a.capacity==b.capacity && b.limit==count &&
            ((count<=4 && a.limit==count && b.first==0) || (count>4 && b.first==a.limit && b.total==2));
    }
    check(slices,"each transfer appears on one and only one page");
    TransferClock clock;
    check(clock.elapsed(1,0,3,100)==0 && clock.elapsed(1,0,3,340)==240 &&
          clock.elapsed(1,0,3,340)==240,"pause and repeated draws do not turn pages");
    check(clock.elapsed(1,0,4,760)==0 && clock.elapsed(1,1,4,200)==0 &&
          clock.elapsed(2,1,4,1200)==0 && clock.elapsed(2,1,4,80)==0,"reset page on next call, restart, load and rewind");
    auto lookup=[&](const char* name){return *std::find_if(data.formations.begin(),data.formations.end(),[&](auto& x){return x.id==name;});};
    auto solve=[&](Formation form){
        ResolvedFormation out;
        if(!composeFormation(form,data.units,data.carSpecs,true,1,out,diags))std::exit(2);
        return out;
    };
    auto count=[](const ResolvedFormation& r){
        return std::count_if(r.cars.begin(),r.cars.end(),[](const auto& c){return carLayout(c).green();});
    };
    auto verifyDatums=[&](const ResolvedFormation& r){
        const auto view=renderConsist(r.cars);
        const auto n=view.size();
        check(n==r.cars.size() && view.front().nose==0 && r.totalLengthM==n*20.,"old physical odometer and stop plane");
        const bool stretchedGreen=std::any_of(view.begin(),view.end(),[](const RenderCar& a){
            return a.layout.green() && a.layout.series!=0;
        });
        check(-view.back().tail==r.totalLengthM+(stretchedGreen?1.:0.),"visual coupler length");
        bool continuity=true,access=true,mask=true;
        for(size_t i=0;i<n;++i) {
            const auto& car=view[i];
            const auto& g=car.layout.geometry();
            continuity=continuity && (!i || view[i-1].tail==car.nose) && car.nose-car.tail==g.pitch &&
                car.centre+car.halfBase()<car.nose && car.centre-car.halfBase()>car.tail;
            int blocked=0;
            for(int k=0;k<g.portals;++k){
                const float x=car.door(k);
                // All standard and subterranean platforms cover [-300,20].
                // Allow a metre of stop error at the ends.
                access=access && x-g.leaf>=-299.f && x+g.leaf<=19.f;
                if(!tauraHasPlatform(x,g.leaf))++blocked;
                else mask=mask && x-g.leaf-1>=tauraBegin && x+g.leaf+1<=tauraEnd;
            }
            if(n>=11)mask=mask && blocked==(i==0 || i>=11?g.portals:i==1?1:0);
        }
        check(continuity && access && mask,"couplers, passenger openings and Taura partial cut");
    };
    for (auto name:{"f_113_11","f_e217_11","f_e235_11"}){
        auto unit=lookup(name);
        auto r=solve(unit);
        verifyDatums(r);
        check(count(r)==2,"two Green coaches in main");
        check(carLayout(r.cars.at(6)).kind==CarKind::Green5 && carLayout(r.cars.at(7)).kind==CarKind::Green4,"cars 5 and 4");
        check(carLayout(r.cars[7]).twoDecks() && carLayout(r.cars[6]).twoDecks()==(r.cars[0].series!=TrainSeries::Series113),"Green 4/5 deck profiles");
        check(carLayout(r.cars[0]).geometry().portals==(r.cars[0].series==TrainSeries::Series113?3:4),"passenger door count");
        check(carLayout(r.cars[7]).geometry().portals==2,"Green doors");
        check(!carLayout(r.cars.front()).reverse && carLayout(r.cars.back()).reverse,"outward cab ends");
        unit.units[0].reverse=true;
        auto rev=solve(unit);
        verifyDatums(rev);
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
    verifyDatums(cut);
    verifyDatums(mixed);
    for(auto name:{"f_e217_15","f_e235_15"}) {
        auto f=lookup(name);
        verifyDatums(solve(f));
        f.units.erase(f.units.begin());
        verifyDatums(solve(f));
    }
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
