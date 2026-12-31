#pragma once
#include "RegionalBores.h"
#include "SotetsuSites.h"
#include "Data/OTDataTypes.h"
#include "Sim/OfunaProfile.h"
#include "Metropolitan.h"
#include "PlatformSites.h"
#include "SurfaceStations.h"
#include "SobuLocal.h"
#include "BranchTerrain.h"
#include "FujisawaTurn.h"
#include "NegishiTown.h"
#include "FukuiSites.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

// Route-relative presentation only. Physics and replay retain their original
// chainage. Reference points and the distance compression are in CabRide.md.
namespace ot::rail {
#include "RegionalBearing.inl"
static_assert(std::size(SagamiAngles)==24600/25+1 && std::size(FukuiAngles)==84300/25+1,
              "Regional heading table length does not match path");
template<size_t N>
inline double regionalHeading(const int (&angles)[N],double metres){
    const double sample=std::clamp(metres/25.,0.,double(N-1));
    const size_t i=std::min(size_t(sample),N-2);
    return .001*(angles[i]+(angles[i+1]-angles[i])*(sample-i));
}
constexpr double Rad=0.01745329251994329577;
struct XY {
    double x=0,y=0;
    XY operator+(XY b) const {return {x+b.x,y+b.y};}
    XY operator-(XY b) const {return {x-b.x,y-b.y};}
    XY operator*(double k) const {return {x*k,y*k};}
    double length() const {return std::hypot(x,y);}
    double degrees() const {return std::atan2(y,x)/Rad;}
    XY normal() const {return {-y,x};}
    XY unit() const {const double n=length();return n<1.e-10?XY{1,0}:*this*(1./n);}
    XY rotate(XY basis) const {return basis*x+basis.normal()*y;}
    XY unrotate(XY basis) const {return {x*basis.x+y*basis.y,y*basis.x-x*basis.y};}
};
struct Pose {
    XY p;
    XY axis{1,0};
    XY lateral(double m) const {return p+axis.normal()*m;}
    XY local(XY v) const {return p+v.rotate(axis);}
    XY relative(XY world) const {return (world-p).unrotate(axis);}
};
#include "Relief.inl"
#include "SobuHeading.inl"
// Monotone Hermite interpolation gives continuous curvature on the
// sampled section, including the transition onto station tangents.
inline double throughTurn(double chainage) {
    const double f=std::clamp((chainage-20000.)/25.,0.,1600.);
    const int i=std::min(int(f),1599);
    const double p=f-i;
    auto slope=[](int j) {
        if(j<=0 || j>=1600)return 0.;
        const double a=SobuHeading[j]-SobuHeading[j-1];
        const double b=SobuHeading[j+1]-SobuHeading[j];
        return a*b>0.?2.*a*b/(a+b):0.;
    };
    const double a=SobuHeading[i],b=SobuHeading[i+1];
    return .01*(a+(b-a)*p*p*(3.-2.*p)+p*(1.-p)*((1.-p)*slope(i)-p*slope(i+1)));
}
struct Arc {double begin,end,change;};
// Positive headings turn right in UE. Ease curvature over the outer fifth of
// each turn. The centre arc has constant rate so a long bend reads smoothly.
inline double ramp(double t) {
    if (t<=0.)return 0.;
    if (t>=1.)return 1.;
    if (t<.2)return 3.125*t*t;
    if (t>.8)return 1.-3.125*(1.-t)*(1.-t);
    return 1.25*(t-.1);
}
inline double mix(double m,double a,double b,double from,double to) {
    return from+(to-from)*ramp((m-a)/(b-a));
}
inline constexpr Arc Peninsula[]={
    {-116,172,-31},{179,305,13},{350,585,-21},{843,1338,54},
    {1410,1940,-49},{2150,2350,12},{2485,2700,9},{2710,2820,-7},
    {2905,3055,10},{3090,3610,53},{3880,4080,-11},{4270,4560,13},
    {4680,5265,-64},{5290,5660,38},{5820,6100,-28},{6100,6260,9},
    {6550,6740,-14},{7100,7460,-22},{7850,8150,21},{8710,9190,-33},
    {10040,10255,8},{10630,10965,-18},{10980,11240,12},
    {11840,12200,36}
};
// Compressed, hand-authored sequence. The left hand platform at Kita-Kamakura
// lies between the short tunnel and the service sidings west of Ofuna.
inline constexpr Arc Kamakura[]={
    {12235,12980,60},{13010,13488,-44},{13510,13710,6},{13740,14175,-18},
    {14250,14800,31},{14860,15470,38},{15510,15640,5},{15655,16028,-36},
    {16042,16375,31},{16480,16880,-43},{17470,17820,-26},{17995,18334,30},
    {18590,19095,57},{19110,19615,-44},{19640,19960,19}
};
enum class Lining { Concrete,Brick,Mountain };
struct Tunnel {double a,b;Lining lining;const char* name;};
inline constexpr Tunnel Tunnels[]={
    {3740,5040,Lining::Concrete,"yokosuka"},
    {5080,5180,Lining::Concrete,"hemi"},
    {5680,5780,Lining::Brick,"yoshikura"},
    {6020,6210,Lining::Brick,"tanoura"},
    {6350,6510,Lining::Brick,"nagaura"},
    {6680,6780,Lining::Brick,"shikkama"},
    {6990,7085,Lining::Brick,"taura"},
    {8025,8675,Lining::Mountain,"numama"}
};
inline constexpr Tunnel NorthTunnels[]={
    {13625,14000,Lining::Mountain,"south_kamakura"},
    {16400,16625,Lining::Mountain,"north_kamakura"}
};
inline const Tunnel* bore(double m) {
    for(const auto& t:Tunnels) if(m>=t.a && m<t.b)return &t;
    for(const auto& t:NorthTunnels) if(m>=t.a && m<t.b)return &t;
    return nullptr;
}
inline bool nearBore(double m,double radius) {
    for(const auto& t:NorthTunnels) if(m>=t.a-radius && m<t.b+radius)return true;
    for(const auto& t:Tunnels) if(m>=t.a-radius && m<t.b+radius)return true;
    return false;
}
// The travel direction is Kurihama -> Zushi. Only axle routes with actual
// rail beneath them are emitted. Null endpoints are joined at a turnout.
inline bool crossingLoop(double m) {return m>=2537.5 && m<=3162.5;}
// Yokosuka has a terminal road beside a single-track tunnel approach.
// Leave a real buffer stop, never run a connecting line across its platform.
inline constexpr double YokosukaBuffer=5200.;
// The east island at Ofuna has its own 17.22 m centre. Keep both
// adjacent tracks outside the platform before joining the urban pair.
inline double ofunaParallelShift(double m) {
    return m>=19000. && m<20000.?mix(m,19558.,19970.,11.58,0.):0.;
}
inline double road2(double m) {
    if(m<=225.)return mix(m,57,225,-9.72,0.);
    if(m<2537.5)return 0.;
    if(m<2662.5)return mix(m,2537.5,2662.5,0,9.72);
    if(m<3037.5)return 9.72;
    if(m<3162.5)return mix(m,3037.5,3162.5,9.72,0);
    if(m<YokosukaBuffer)return 0.;
    if(m<5530.)return 9.72;
    if(m<5680.)return mix(m,5530,5680,9.72,8.5);
    if(m<6510.)return 8.5;
    if(m<6680.)return mix(m,6510,6680,8.5,9.72);
    if(m<7110.)return 9.72;
    if(m<7570.)return mix(m,7110,7570,9.72,4.);
    if(m<7850.)return 4.;
    if(m<8025.)return mix(m,7850,8025,4.,8.5);
    if(m<8675.)return 8.5;
    if(m<8890.)return mix(m,8675,8890,8.5,4.);
    if(m<13440.)return 4.;
    if(m<13625.)return mix(m,13440,13625,4.,8.5);
    if(m<14000.)return 8.5;
    if(m<14200.)return mix(m,14000,14200,8.5,4.);
    if(m<15000.)return 4.;
    if(m<15200.)return mix(m,15000,15200,4.,9.72);
    if(m<15570.)return 9.72;
    if(m<15765.)return mix(m,15570,15765,9.72,4.);
    if(m<16205.)return 4.;
    if(m<16400.)return mix(m,16205,16400,4.,8.5);
    if(m<16625.)return 8.5;
    if(m<16880.)return mix(m,16625,16880,8.5,4.);
    if(m<18600.)return 4.;
    if(m<19175.)return mix(m,18600,19175,4.,12.36);
    if(m<19558.)return 12.36;
    if(m<19906.)return mix(m,19558,19906,12.36,4.);
    return 4.;
}
// The two Kurihama sidings used to start their bends 75 m apart.
// They are parallel dead ends, not a turnout at the departure board.
inline double kurihamaYard(double m,int lane){
    if(lane<1 || lane>2 || m>(lane==1?125.:50.))return 0.;
    return road2(m)-4.4*lane;
}

inline bool rightPlatform(double m) {
    return (m>=2537.5 && m<=3162.5) || (m>=5200. && m<=5530.) || (m>=6775. && m<=7040.) ||
        (m>=15200 && m<=15570) || (m>=19175 && m<=19558);
}
inline bool platform(double m) {
    return (m>=-305 && m<=55) || (m>=2700 && m<=3020) || (m>=5200 && m<=5520) ||
        (m>=6780 && m<=6975) || (m>=9700 && m<=10020) || (m>=11700 && m<=12020) ||
        (m>=15200 && m<=15520) || (m>=16910 && m<=17230) || (m>=19200 && m<=19520);
}
inline bool doubleBore(const Tunnel& t) {return t.a>=5500;}
inline constexpr double Crossings[]={910,1555,5920,6280,7170,7965,9375,10055,10825,11565,12630,13272,14425,15538,15888,16201,16737,17254,17770,18116};
inline constexpr double Overpasses[]={935,8750,11615,18455};
inline bool crossing(double m,double width=8) {
    for(auto d:Crossings) if(std::abs(m-d)<width) return true;
    return false;
}
inline bool platformRightOfTravel(const std::string& id) {
    return id=="kinugasa" || id=="yokosuka" || id=="taura" || id=="kamakura" || id=="ofuna";
}


class Alignment {
    // 2.5 m arc integration. Interpolate heading independently from the chord
    // so bogie and camera motion do not step when a table entry changes.
    static constexpr double first=-500., step=2.5;
    std::vector<Pose> table;
    bool north=false,hapiRoute=false;
    int ebinaDirection=0;
    bool sagamiLocal=false;
    double offset=0.;
public:
    bool longKosugi=false;
    double surveyM(double m)const{
        if(!longKosugi || m<=30818.)return m;
        return m>=36860.?m-4810.:30818.+(m-30818.)*1232./6042.;
    }
    static XY axis(double deg) {return {std::cos(deg*Rad),std::sin(deg*Rad)};}
public:
    Metropolitan Metro;
    PlatformSites Gates;
    LocalRoads Locals;
    SurfaceStations Surface;
    BranchTerrain Branch;
    FujisawaTurn fuji;
    template<class Run>
    bool updateFujisawa(const Run& run){
        if(Branch.kind()!=BranchRoute::ShinjukuSea && Branch.kind()!=BranchRoute::SeaShinjuku)return false;
        const auto next=FujisawaTurn::read(run);
        const bool geometry=next.active!=fuji.active || next.stopM!=fuji.stopM || next.lengthM!=fuji.lengthM;
        const bool changed=geometry || next.outbound!=fuji.outbound;
        fuji=next;
        if(geometry)buildBranchTable(run.resolvedPath().totalLengthM);
        return changed;
    }
    // Cell and structure ownership is in the original increasing route axis.
    // Only the driver's frame and longitudinal car positions run in reverse.
    bool down=false;
    data::ResolvedPath scenery;
    const data::ResolvedPath& geography(const data::ResolvedPath& p)const {
        return down?scenery:p;
    }
    double location(double m)const {return down?scenery.totalLengthM-245.-m:m;}
    bool fukuiRoute()const {return hapiRoute;}
    bool sotetsuRoute()const {return ebinaDirection!=0;}
    bool fromEbina()const {return ebinaDirection>0;}
    double ebinaM(double m)const {return fromEbina()?m:24600.-m;}
    bool ebinaThrough()const {
        return Branch.kind()==BranchRoute::EbinaOgawa || Branch.kind()==BranchRoute::EbinaKawagoe;
    }
    bool ebinaOut()const{return fromEbina() || ebinaThrough();}
    // Reference point: the outbound 10-car stopping mark. The reverse
    // chart terminates at the other end of the same platform.
    double ebinaSceneM(double m)const{return ebinaOut()?m:24400.-m;}
    double ebinaSide(double m,double y)const{return ebinaOut()?y:opposite(m)-y;}
    // Yard chainage is measured outwards from Ebina in both travel directions.
    // Keep the metalwork outside the whole fan, including the widely spaced
    // platform roads. Yaw is derived from this same function for parked cars.
    static double yardOffset(double e,int road) {
        // Four Odakyu station roads around two islands, then two
        // through tracks. The sidings stay west of the whole fan.
        const double f=std::clamp((e+40.)/215.,0.,1.);
        const double u=f*f*(3.-2.*f);
        const double bend=std::max(0.,e-315.);
        const double inner=-10.-.026*std::max(0.,e)-.00125*bend*bend;
        if(road==0)return inner;
        if(road==1)return inner-9.68*(1.-u);
        if(road==2)return inner-14.02+9.68*u;
        if(road==3)return inner-23.70+19.36*u;
        return inner-29.-4.45*(road-4)+17.*u;
    }
    double yardTrack(double m,int road)const {
        return ebinaSide(m,yardOffset(ebinaSceneM(m),road));
    }
    sagami::Approach stationThroat(double m)const{return sagami::at(m,fromEbina(),sagamiLocal);}
    sagami::Plan stationPlan(int i)const{return sagami::layout(i,fromEbina(),sagamiLocal);}
    double yamatoM()const {return fromEbina()?sagamiEnd-yamatoYokohamaM:yamatoYokohamaM;}
    bool yamatoHall(double m)const{return sotetsuRoute() && m>=yamatoM()-225. && m<yamatoM()+75.;}
    template<class Visitor> void regionalBores(Visitor fn)const {
        Branch.tunnels(fn);
        if(Gates.totsuka.kind)fn(RegionBore{Gates.totsuka.mark+PlatformSites::HillFrom,
            Gates.totsuka.mark+PlatformSites::HillTo,"東戸塚付近のトンネル"});
        if(hapiRoute)for(const auto& v:FukuiBores)fn(v);
        if(sotetsuRoute())for(auto v:SagamiBores){
            if(fromEbina()){
                const double x=v.start;
                v.start=sagamiEnd-v.end;v.end=sagamiEnd-x;
            }
            fn(v);
        }
    }
    bool regionalCovered(double m)const{
        bool result=false;
        regionalBores([&](RegionBore v){result=result || v.contains(m);});
        return result;
    }
    // 0 in daylight, 1 deep inside. Two bores that meet, as they do at
    // Shin-Yokohama and Shibuya, have no mouth between them.
    double coverDepth(double m)const{
        double depth=0.;
        regionalBores([&](RegionBore v){
            if(!v.contains(m))return;
            const double in=regionalCovered(v.start-1.)?40.:m-v.start;
            const double out=regionalCovered(v.end+1.)?40.:v.end-m;
            depth=Metropolitan::smooth(std::min(in,out)/40.);
        });
        return depth;
    }
    double opposite(double m)const {
        if(Branch.at(m))return Branch.opposite(m);
        if(hapiRoute)return hokuriku::at(m).far();
        if(sotetsuRoute()){
            const double boreWidth=yamatoHallWidth(sagamiEnd-ebinaM(m));
            if(boreWidth>4.)return boreWidth;
            const auto section=stationThroat(m);
            return section.y(section.plan.other);
        }
        return Metro.opposite(m)+Gates.widening(m)+(Surface.track(m,4.)-4.);
    }
    double southTrack(double m)const {
        if(m>=20000.)return opposite(m);
        // At Yokosuka the second road ends at a buffer. Cross to the through
        // road on the north throat; do not drive through the buffer stop.
        if(m>=YokosukaBuffer && m<5675.)return road2(m)*ramp((m-5525.)/150.);
        return road2(m);
    }
    bool rightAtStop(double m)const {
        const double x=location(m);
        // Face 1 for ten cars, 3 for northern locals, 4 for sea shuttles.
        if(Branch.kind()==BranchRoute::EnoshimaSea && std::abs(x)<50.)return true;
        if(Branch.kind()==BranchRoute::EnoshimaBack && std::abs(Branch.fujisawaDistance(x))<50.)return false;
        if(fuji.active && std::abs(x-fuji.stopM)<50.)return !fuji.outbound;
        if(!fuji.active && std::abs(Branch.fujisawaDistance(x))<50.)
            return Branch.kind()==BranchRoute::EnoshimaDown || Branch.kind()==BranchRoute::EnoshimaBack ||
                   Branch.kind()==BranchRoute::ShinjukuFujisawa;
        if(sotetsuRoute())return stationThroat(x).plan.right;
        if(const auto site=Gates.here(x);site.kind)return site.kind==GateSite::FencedTwin?!down:site.right();
        if(Branch.at(x))return Branch.right(x);
        if(const auto* station=Surface.at(x);station && station->platform(x))return station->right(down);
        const auto* h=Metro.hall(x);
        if(h && h->platform(x-Metro.tokyo))return true;
        if(hapiRoute)return hokuriku::at(x).plan.right;
        if(!active())return false;
        if(!down)return rightPlatform(chainage(x));
        // The three islands below have their platform on the driver's
        // right. Yokosuka is on the common road, Ofuna on the outer island.
        return (x>=2640. && x<3010.) || (x>=6700. && x<7040.) ||
            (x>=15190. && x<15570.);
    }
    double chainage(double m) const {return m+offset;}
    double viaduct(double m)const {
        if(hapiRoute)return hokuriku::raised(m);
        if(!sotetsuRoute())return 0.;
        const double k=sagamiEnd-ebinaM(m);
        return 8.2*ramp(std::clamp(std::min(k-1900.,3800.-k)/300.,0.,1.));
    }
    double height(double m) const {
        const double z=(north?sim::ofuna::height(chainage(m)):0.)+Metro.height(m)+viaduct(m)+Branch.level(m);
        if(!fuji.active)return z;
        return z+(Branch.level(fuji.centreM())-z)*fuji.stationWeight(m);
    }
    double pitch(double m) const {return Branch.at(m)?std::atan(height(m+.5)-height(m-.5))/Rad:
        (sotetsuRoute() || hapiRoute)?std::atan(viaduct(m+.5)-viaduct(m-.5))/Rad:Metro.cut(m)?std::atan(Metro.height(m+.5)-Metro.height(m-.5))/Rad:
        north?std::atan(sim::ofuna::slope(chainage(m)))/Rad:0.;}
    double wheelHeight(double m) const {
        const double x=location(m);
        return height(x)+(down?Surface.flyover(x):0.);
    }
    double carHeight(double m,double halfBase=6.9) const {return .5*(wheelHeight(m-halfBase)+wheelHeight(m+halfBase));}
    double carPitch(double m,double halfBase=6.9) const {return std::atan2(wheelHeight(m+halfBase)-wheelHeight(m-halfBase),2*halfBase)/Rad;}
    double cabHeight(double m) const {
        return carHeight(m-10.)+10.*std::sin(carPitch(m-10.)*Rad);
    }
    bool active() const {return !table.empty();}
    bool coastal(double m) const {return !Branch.at(m) && !hapiRoute && !sotetsuRoute() && active() && chainage(m)<(north?20000.:12500.);}
    double slopeRelief(double m,double lateral) const {
        if(Branch.at(m))return Branch.relief(m,lateral);
        const double x=surveyM(chainage(m));
        if (!north || x<0. || x>60000. || (!Metro.active() && x>20000.))return -1.;
        const double sample=x/125.;
        const int i=std::min(479,int(sample)),side=lateral<0.?0:1;
        return Relief[i][side]+(sample-i)*(Relief[i+1][side]-Relief[i][side]);
    }
    bool enclosed(double m) const {return regionalCovered(m) || (coastal(m) && bore(chainage(m))) || Metro.below(m) || Gates.airportBore(m);}
    void reset(const data::ResolvedPath& servicePath,bool gallery=false,bool local=false) {
        fuji={};table.clear();hapiRoute=false;north=false;offset=0.;Metro={};Gates={};Locals={};Surface={};Branch={};scenery={};
        ebinaDirection=0;sagamiLocal=local;
        down=!gallery && sim::ofuna::towardKurihama(servicePath);
        if(down) {
            scenery.id="p_kurihama_chiba";
            for(auto e=servicePath.edgeIds.rbegin();e!=servicePath.edgeIds.rend();++e) {
                if(e->compare(0,5,"down_")!=0){down=false;scenery={};return;}
                scenery.edgeIds.push_back(e->substr(5));
            }
            scenery.vertexNodeIds.assign(servicePath.vertexNodeIds.rbegin(),servicePath.vertexNodeIds.rend());
            scenery.totalLengthM=servicePath.totalLengthM;
            for(auto p=servicePath.cumulativeM.rbegin();p!=servicePath.cumulativeM.rend();++p)
                scenery.cumulativeM.push_back(servicePath.totalLengthM-*p);
        }
        const auto& path=geography(servicePath);
        longKosugi=false;
        for(size_t i=0;i<path.edgeIds.size() && i+1<path.cumulativeM.size();++i)
            if(path.edgeIds[i]=="e_09c" && path.cumulativeM[i+1]-path.cumulativeM[i]==6400.)longKosugi=true;
        if(gallery)return;
        // The Nambu branch has five stations, fewer than any older line.
        Branch.load(path);
        if(!Branch.active() && (path.edgeIds.size()<5 || path.cumulativeM.size()<6 || path.vertexNodeIds.size()<6))return;
        if(Branch.active() && !Branch.info->offset()){
            // Keep the integrated arc length equal to the distance used by
            // the simulator. The z14 raster retains the original N02 trace.
            buildBranchTable(path.totalLengthM);
            return;
        }
        if(path.vertexNodeIds.front()=="so_ebina" || path.vertexNodeIds.front()=="so_yokohama")
            ebinaDirection=path.vertexNodeIds.front()=="so_ebina"?1:-1;
        hapiRoute=path.vertexNodeIds.front()=="hp_tsuruga";
        if(sotetsuRoute() || hapiRoute){
            // The same measured polyline is used for both directions. Taking
            // it backwards changes the sign of the turn, and removing the
            // starting azimuth only rotates the map into local coordinates.
            const double originAngle=fromEbina()?regionalHeading(SagamiAngles,24600.):0.;
            auto direction=[&](double m){
                if(hapiRoute)return regionalHeading(FukuiAngles,m);
                return regionalHeading(SagamiAngles,fromEbina()?24600.-m:m)-originAngle;
            };
            XY pos{first,0.};
            table.reserve(size_t((path.totalLengthM+1000.)/step)+1);
            for(double m=first;m<=path.totalLengthM+500.;m+=step){
                if(m>first)pos=pos+axis(direction(m-step*.5))*step;
                table.push_back({pos,axis(direction(m))});
            }
            return;
        }
        const char* nodes[]={"kurihama","kinugasa","yokosuka","taura","higashi_zushi","zushi"};
        constexpr double marks[]={0,3000,5500,7000,10000,12000};
        if (sim::ofuna::fromZushi(path)) offset=12000.;
        else for (int i=0;i<6;++i)
            if(path.vertexNodeIds[i]!=nodes[i] || std::abs(path.cumulativeM[i]-marks[i])>.01)return;
        Metro.reset(path);
        Gates.reset(path);
        Locals.reset(path);
        // An inherited branch draws its own junction, including its approach.
        Surface.reset(path,Branch.active()?Branch.inherited-500.:path.totalLengthM+1.);
        XY p{};
        double previous=0;
        north=offset>0. || (sim::ofuna::matches(path) && path.vertexNodeIds[6]=="kamakura" &&
            std::abs(path.cumulativeM[6]-15500.)<.01);
        const bool through=north && Metro.active();
        const int count=Branch.active()?int((path.totalLengthM+1000.)/step):through?(longKosugi?26200:24200):north?8200:5200;
        double anchor=0.;
        table.reserve(count+1);
        for(int i=0;i<=count;++i) {
            const double m=first+step*i;
            if(through && m>20000.) {
                const double degrees=anchor+throughTurn(surveyM(m))+(Branch.at(m)?Branch.heading(m):0.);
                p=p+axis(.5*(previous+degrees))*step;
                table.push_back({p,axis(degrees)});
                previous=degrees;
                continue;
            }
            double degrees=0;
            for(const auto& a:Peninsula) {
                if (m<a.begin)break;
                degrees+=a.change*ramp((m-a.begin)/(a.end-a.begin));
            }
            if (north && m>=12235.)for (const auto& a:Kamakura) {
                if (m<a.begin)break;
                degrees+=a.change*ramp((m-a.begin)/(a.end-a.begin));
            }
            if(through && m==20000.)anchor=degrees;
            if(i)p=p+axis(.5*(previous+degrees))*step;
            table.push_back({p,axis(degrees)});
            previous=degrees;
        }
    }
private:
    XY turnCentre;
    void buildBranchTable(double totalM){
        table.clear();
        table.reserve(size_t((totalM+1000.)/step)+1);
        XY pos{first,0.};
        const double straight=fuji.active?Branch.heading(fuji.centreM()):0.;
        const auto bearing=[&](double m){
            const double h=Branch.heading(m);
            return fuji.active?h+(straight-h)*fuji.stationWeight(m):h;
        };
        for(double m=first;m<=totalM+500.;m+=step){
            if(m>first)pos=pos+axis(bearing(m-step*.5))*step;
            table.push_back({pos,axis(bearing(m))});
        }
        if(fuji.active)turnCentre=basePose(fuji.centreM()).p;
    }
    Pose basePose(double m) const {
        if(!active())return {{m,0.},{1.,0.}};
        m=chainage(m);
        const double q=(m-first)/step;
        if(q<=0)return {table.front().p+table.front().axis*(m-first),table.front().axis};
        if(q>=double(table.size()-1)) {
            const Pose& end=table.back();
            return {end.p+end.axis*((q-double(table.size()-1))*step),end.axis};
        }
        const auto i=static_cast<size_t>(q);
        const Pose& a=table[i];const Pose& b=table[i+1];
        const double f=q-i;
        return {a.p+(b.p-a.p)*f,(a.axis+(b.axis-a.axis)*f).unit()};
    }
public:
    Pose at(double m) const {
        auto pose=basePose(m);
        // Rotate the entire active chart, including the rear bogies and
        // tile origins. A distance threshold would fold a car in two.
        if(fuji.outbound){
            pose.p=turnCentre*2.-pose.p;
            pose.axis=pose.axis*(-1.);
        }
        return pose;
    }
    XY point(double m,double y=0) const {return at(m).lateral(y);}
    int refugePhase=0; // our own train at Nihongi, see BranchTrack::ownRoad
    // The two truck centres follow the rails, even on a transition curve.
    // The rigid driver's station shares this frame with its instruments.
    Pose car(double m,double y=0,double halfBase=6.9) const {
        if(down) {
            const double r=location(m-halfBase),f=location(m+halfBase);
            const XY a=point(r,southTrack(r)-y),b=point(f,southTrack(f)-y);
            return {(a+b)*.5,(b-a).unit()};
        }
        if(fuji.outbound)m+=fuji.cabCorrectionM;
        const auto own=[&](double at){return y==0. && refugePhase?Branch.ownRoad(at,refugePhase):y;};
        const XY a=point(m-halfBase,own(m-halfBase)),b=point(m+halfBase,own(m+halfBase));
        return {(a+b)*.5,(b-a).unit()};
    }
    Pose cab(double m,double length=20.) const {
        auto a=car(m-.5*length);
        a.p=a.local({length*.5,0});
        return a;
    }
};
} // namespace ot::rail
