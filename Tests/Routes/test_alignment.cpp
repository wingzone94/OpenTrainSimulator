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
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
