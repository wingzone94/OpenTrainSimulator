#include "Alignment.h"
#include "Data/OTDataValidator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    using namespace ot::rail;
    using namespace ot::data;
    int pass=0,fail=0;
    auto check=[&](bool b,const char* name) {
        std::cout<<(b?"PASS ":"FAIL ")<<name<<'\n'; (b?pass:fail)++;
    };
    std::ifstream f(OT_REPO_ROOT "/Data/Routes/yokosuka_sobu_network.json");
    std::ostringstream raw;raw<<f.rdbuf();ScenarioBundle data;std::vector<Diagnostic> diags;
    if (!loadScenarioBundleFromJson(raw.str(),data,diags))return 2;
    auto paths=validateScenarioBundle(data).resolvedPaths;
    if(paths.empty())return 3;
    Alignment line;
    line.reset({},false);
    check(!line.active() && line.point(888,4).y==4,"unknown imports stay in their own coordinates");
    auto bad=paths.front();
    bad.cumulativeM[3]+=200;
    line.reset(bad);
    check(!line.active(),"no overlay on changed chainage");
    line.reset(paths.front(),true);
    check(!line.active() && line.point(100).x==100,"flat photographic studio");
    bool same=true;
    for(const auto& path:paths) {
        line.reset(path);
        same=same && line.active() && line.coastal(12000) && !line.coastal(12500);
    }
    check(same && paths.size()==7,"all seven paths share the peninsula");
    bool smooth=true,rigid=true,stitch=true,camera=true,flat=true,road=true;
    double maxChord=0.,maxGap=0.,maxOffset=0.;
    for (int i=-550*4;i<=13000*4;++i) {
        const double m=.25*i;
        const auto a=line.at(m),b=line.at(m+.25);
        smooth=smooth && std::abs(a.axis.length()-1.)<1e-8 &&
            std::abs((b.p-a.p).length()-.25)<.00002 && (a.axis-b.axis).length()<.0014;
        XY view{-2.15,-.82};
        const auto cab=line.cab(m),car=line.car(m-10),other=line.car(m-30);
        maxGap=std::max(maxGap,(car.local({-10,0})-other.local({10,0})).length());
        maxOffset=std::max(maxOffset,(cab.p-a.p).length());
        rigid=rigid && (cab.local(view)-car.local({10+view.x,view.y})).length()<1e-7;
        camera=camera && (cab.relative(cab.local(view))-view).length()<1e-7;
        const XY left=line.point(m,-4.86);
        const XY before=line.point(m-500),after=line.point(m+500);
        stitch=stitch && ((left-before)+(before-after)-(left-after)).length()<1.e-6;
        if (m>=12500)flat=flat && (a.axis-b.axis).length()<1.e-8;
        if (m<YokosukaBuffer && m+.25>=YokosukaBuffer)
            road=road && road2(m)==0. && road2(m+.25)>9.6 && !bore(m);
        else road=road && std::abs(road2(m)-road2(m+.25))<.03;
        auto chord=(line.point(m-3.125)+line.point(m+3.125))*.5;
        maxChord=std::max(maxChord,(chord-a.p).length());
    }
    std::cout<<"max error m chord="<<maxChord<<" coupler gap="<<maxGap<<" nose="<<maxOffset<<'\n';
    check(smooth && flat,"unit speed and continuous heading into the rest of the network");
    check(rigid && camera,"camera, controls and first truck share one frame");
    check(stitch,"tile origins have no step across the seam");
    check(road,"track continuity including Yokosuka's explicit buffer stop");
    check(maxGap<.05 && maxOffset<.11,"rigid cars stay coupled and have platform clearance");
    check(maxChord<.021,"half span chord error below 21 mm");
    check(road2(0)<-9 && !road2(225) && !road2(2000),"Kurihama fan into single track");
    check(road2(2780)>9 && road2(3080)>2 && !road2(3600),"Kinugasa passing loop");
    check(!rightPlatform(0) && rightPlatform(3000) && rightPlatform(5500) &&
        rightPlatform(7000) && !rightPlatform(10000) && !rightPlatform(12000),"platform side follows footage");
    check(!line.enclosed(0) && line.enclosed(4600) && !line.enclosed(5500),"long tunnel and lit station");
    int portals=0;
    bool order=true;
    double last=0;
    for (const auto& t:Tunnels) {
        order=order && t.a>last && t.b>t.a && bore(t.a)==&t && !bore(t.b);
        ++portals;last=t.b;
        if(doubleBore(t))order=order && road2(t.a)>7 && road2(t.b)>7;
    }
    check(order && portals==8,"distinct bores and continuous clearance");
    check(line.enclosed(6720) && !line.enclosed(6820) && !line.enclosed(6989) &&
          line.enclosed(7000) && !line.enclosed(7090),"Taura platform between two portals");
    check(line.at(145).axis.y<line.at(0).axis.y && line.at(1200).axis.y>line.at(900).axis.y &&
          line.at(1900).axis.y<line.at(1500).axis.y,"departure sight lines left, right and left");
    bool clear=true;
    for(auto m:Crossings)clear=clear && !platform(m) && !nearBore(m,8);
    check(clear,"crossings lie outside platforms and tunnels");
    std::ifstream lf(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream localRaw;localRaw<<lf.rdbuf();ScenarioBundle local;
    if (!loadScenarioBundleFromJson(localRaw.str(),local,diags))return 4;
    auto localPaths=validateScenarioBundle(local).resolvedPaths;
    bool allLocal=localPaths.size()==8;
    for(const auto& path:localPaths) {
        line.reset(path);
        allLocal=allLocal && line.coastal(19500) && !line.coastal(20000);
    }
    check(allLocal,"separate all-stop geometry on all eight new routes");
    auto ofunaBranch=localPaths.back();ofunaBranch.cumulativeM.at(7)-=12;
    Alignment unknown;unknown.reset(ofunaBranch);
    check(!unknown.coastal(15500),"no Ofuna overlay at a mismatched station");
    bool northSmooth=true,adjacent=true,tileSeam=true;
    maxChord=0.;maxGap=0.;
    for (int i=12000*4;i<=20100*4;++i) {
        const double m=.25*i;
        const auto a=line.at(m),b=line.at(m+.25);
        northSmooth=northSmooth && std::abs((b.p-a.p).length()-.25)<.00002 &&
                    (a.axis-b.axis).length()<.0014;
        adjacent=adjacent && road2(m)>=3.99 && std::abs(road2(m+.25)-road2(m))<=.03;
        maxGap=std::max(maxGap,(line.car(m).local({-10,0})-line.car(m-20).local({10,0})).length());
        maxChord=std::max(maxChord,((line.point(m-3.125)+line.point(m+3.125))*.5-a.p).length());
        const double cell=std::floor(m/500.)*500.;
        tileSeam=tileSeam && ((a.p-line.point(cell))+(line.point(cell)-line.point(cell+500.))-
                 (a.p-line.point(cell+500.))).length()<1.e-6;
    }
    std::cout<<"Ofuna chord="<<maxChord<<" gap="<<maxGap<<"\n";
    check(northSmooth && tileSeam && adjacent,"Kamakura double track and tile seams");
    check(maxChord<.021 && maxGap<.05,"Ofuna chord error below 21 mm and coupler gap below 5 cm");
    check(platformRightOfTravel("kamakura") && !platformRightOfTravel("kita_kamakura") &&
        platformRightOfTravel("ofuna") && platform(15450.) && platform(17188.) && platform(19396.) &&
        road2(15450.)>9.6 && road2(19396.)>11.8,"island, side and island platform arrangement");
    check(!line.enclosed(15500.) && line.enclosed(16510.) && !line.enclosed(17210.) &&
        !line.enclosed(19500.) && line.enclosed(13780.) && !line.enclosed(14000.),
        "tunnel entrances and exits clear of stations");
    check(line.at(19400.).axis.degrees()<line.at(19200.).axis.degrees() &&
        line.at(18900.).axis.degrees()>line.at(18700.).axis.degrees(),"right approach, left curve into Ofuna");
    namespace grade=ot::sim::ofuna;
    check(grade::matches(localPaths.back()) && !grade::matches(paths.front()) && !grade::matches(ofunaBranch),
          "no grade on legacy or edited station chains");
    check(unknown.height(18620.)==0 && unknown.pitch(18920.)==0,"no grade on unknown scenery");
    check(line.height(grade::Begin)==0 && line.height(grade::Level)==0 && line.height(19500)==0,
          "level at grade limits and terminal");
    check(std::abs(line.height(grade::Crest)-10.56)<1e-8 && line.height(grade::Crest)==line.height(grade::Descent),
          "constant-height crest");
    bool elevationOk=true,eased=true;
    for(int i=180000;i<=191300;++i) {
        const double x=.1*i,g=grade::slope(x),h=grade::height(x);
        const double measured=(grade::height(x+.001)-grade::height(x-.001))/.002;
        elevationOk=elevationOk && h>=0. && h<=10.56000001 && g>=-.033 && g<=.020 &&
            std::abs(measured-g)<2e-7 && std::abs(std::tan(line.pitch(x)*Rad)-g)<1e-10;
        eased=eased && std::abs(grade::slope(x+.1)-g)<=.000041251;
    }
    check(elevationOk,"vertical position and tangent agree at every decimetre");
    check(eased,"parabolic transitions on both sides of both ramps");
    check(std::abs(std::tan(line.carPitch(19000.)*Rad)+.033)<1e-8 &&
          std::abs(line.carHeight(19000.)-grade::height(19000.))<1e-9,
          "bogies either side of the 19 km seam sit on the same grade");
    ResolvedFormation consist;
    consist.cars.resize(11);consist.totalLengthM=220.;consist.totalMassKg=385000.;
    const auto accel=[&](double m){return grade::acceleration(localPaths.back(),consist,m);};
    check(std::abs(accel(18450)+9.80665*.020)<1e-8 && std::abs(accel(19030)-9.80665*.033)<1e-8,
          "uphill retards and downhill accelerates the full 11 car train");
    check(accel(grade::Descent)<0 && accel(grade::Level)>0 && accel(grade::Level+219)>0 &&
          accel(grade::Level+220)==0 && accel(19500.)==0,"end of train clears the ramp independently of the cab");
    check(grade::acceleration(paths.front(),consist,19010.)==0. &&
          grade::acceleration(localPaths.back(),{},19010.)==0.,"legacy and empty trains receive no force");
    const double equal=accel(18780);
    consist.cars[0].massKg+=60000;consist.totalMassKg+=60000;
    check(accel(18780)>equal,"a heavier downhill car changes the integrated grade force");
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
