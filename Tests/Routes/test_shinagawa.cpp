// CPU audit of renderer placement before UE transforms, clipping and streaming.
// Build through CMake: ShinagawaGeometry.inl comes from BuildLandscape.inl.
#include "DepartureBoard.h"
#include "ConsistDatums.h"
#include "Data/OTDataValidator.h"
#include "RouteRestrictions.h"
#include "KosugiDistance.h"
#include "Data/OTDigest.h"
#include "RunSession.h"
#include "GroundLevel.h"
#include "BranchTerrain.h"
#include "Alignment.h"
#include "KanagawaTraffic.h"
#include "RiverSpan.h"
#include "SobuRivers.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <string_view>
#include <vector>

namespace {
using namespace ot;
#define VERIFY(x) do { if(!(x)){std::cerr<<"Shinagawa "<<__LINE__<<" "<<#x<<'\n';return false;} }while(false)
enum Channel {TC_Track,TC_WayTrack,TC_Platform,TC_Shelter,TC_Viaduct,TC_Bench,TC_Gantry,
    TC_Sheet,TC_Glass,TC_TownOffice10,TC_TownOffice22,TC_TownOffice6,Count};
struct Scale3 {float X=1,Y=1,Z=1;};
struct Piece {
    double a,b,y0,y1;
    Scale3 scale{};
    Scale3 GetScale3D()const{return scale;}
    void SetScale3D(Scale3 s){scale=s;}
};
struct List:std::vector<Piece>{Piece& Last(){return back();}};
struct Cell {List Instances[Count];};

// Reproduce ResolveTileAssetId and IsTileTube for the geographical tile.
bool tube(const data::ScenarioBundle& pack,const data::ResolvedPath& path,double sample){
    for(size_t k=0;k<path.edgeIds.size();++k){
        if(sample<path.cumulativeM[k] || sample>=path.cumulativeM[k+1])continue;
        const auto* leg=game::rapidLeg(path.edgeIds[k]);
        const std::string_view key=leg?std::string_view(leg->source):std::string_view(path.edgeIds[k]);
        const double x=sample-path.cumulativeM[k]+(leg?leg->offset:0);
        for(const auto& e:pack.edges)if(e.id==key)
            for(const auto& tid:e.tileIds)for(const auto& cell:pack.tiles)if(cell.id==tid){
                if(x>=cell.startM && x<cell.endM && !cell.assetId.empty()){
                    const std::string_view asset=cell.assetId;
                    const auto has=[&](std::string_view q){return asset.find(q)!=std::string_view::npos;};
                    const bool station=asset.size()>=8 && asset.substr(asset.size()-8)=="_station";
                    return has("tunnel") && !station &&
                        (has("_tunnel_tunnel") || (!has("urban_tunnel") && !has("airport_")));
                }
                break;
            }
    }
    return false; // zone_tail_ext
}

// A panel lies on a straight chord even where the centreline curves.
// Intersect its axis and edges with the normal at the sample location.
struct Section {double centre,half;};
Section project(const rail::Alignment& line,const rail::Pose& frame,const Piece& p,double half){
    const auto a=frame.relative(line.point(p.a,p.y0)),b=frame.relative(line.point(p.b,p.y1));
    const double slope=(b.y-a.y)/(b.x-a.x);
    return {a.y-a.x*slope,half*p.scale.Y*std::hypot(1.,slope)};
}

bool station(const data::ScenarioBundle& pack,const data::ResolvedPath& real,int slot,
             const std::string& service,rail::Alignment& Line){
    const auto& Path=Line.geography(real);
    const auto it=std::find(Path.vertexNodeIds.begin(),Path.vertexNodeIds.end(),"shinagawa");
    VERIFY(it!=Path.vertexNodeIds.end());
    const auto& Id=*it;
    const double mark=Path.cumulativeM[size_t(it-Path.vertexNodeIds.begin())];
    const double TileStartM=500.*std::floor(mark/500.),Rel=mark-TileStartM;
    VERIFY(Rel>=300. && Rel+20.<=500.);
    VERIFY(!Line.Branch.at(TileStartM+250.) && !Line.Gates.airportBore(TileStartM));
    VERIFY(!Line.Surface.at(mark) && !Line.sotetsuRoute() && !Line.fukuiRoute());
    const bool bGallery=false,InFukui=false,Short=false,Terminal=false;
    const bool Cutting=Line.Metro.corridor(TileStartM);
    const bool Tunnel=!Cutting && tube(pack,Path,TileStartM+1.);
    const auto* SurfaceCell=Line.Surface.at(TileStartM+250.,250.);
    const bool Spread=Line.Gates.nearShin(TileStartM+250.) || SurfaceCell;
    using Span=rail::RiverSpan;
    const auto Area=traffic::area(Path,TileStartM+250.);
    const traffic::City City(Path);
    const double Yoko=TileStartM-City.yokohama,Kosugi=TileStartM-City.kosugi;
    const bool Main=City.active();
    const double RiverM=City.kosugi+Span::center;
    const bool RiverCell=Main && RiverM>=TileStartM && RiverM<TileStartM+500.;
    rail::SobuRivers Sobu;
    if(!Tunnel && !Cutting)Sobu.find(Path,[](double m){return m;});
    const auto* Stream=Sobu.near(TileStartM,TileStartM+500.);
    const auto OnTruss=[&](double m){return Stream && Stream->truss && Stream->crossing(m);};
    VERIFY(Main && !Tunnel && !RiverCell && !Stream && Yoko>4400. && Kosugi>=Span::joined);
    Cell Slot;
    auto Place=[](auto...){};
    auto Chord=[&](int channel,double a,double b,double y0,double y1,double,double,
                   float=0.f,bool=false,bool=false,float=1.f,double=0.){
        Slot.Instances[channel].push_back({a,b,y0,y1});
    };
#include "ShinagawaGeometry.inl"
    VERIFY(Parallel && Length==16 && Slot.Instances[TC_Platform].size()==64);
    // Outermost concrete coping in Tools/RailArt/scenery.py::platform.
    constexpr double lip=3.033+.253*.5;
    double minGap=1000.,minLip=1000.,maxShift=0.,chordDrift=0.;
    const double first=mark-300.,last=mark+20.;
    for(int n=0;n<=1280;++n){
        const double m=first+.25*n;
        const auto frame=Line.at(m);
        std::vector<double> axes;
        std::vector<Section> slabs;
        for(int channel:{TC_Track,TC_WayTrack,TC_Platform}){
            for(const auto& p:Slot.Instances[channel]){
                if(m<p.a || m>=p.b)continue;
                const auto s=project(Line,frame,p,lip);
                VERIFY(std::isfinite(s.centre) && std::isfinite(s.half));
                if(channel==TC_Platform)slabs.push_back(s);
                else axes.push_back(s.centre);
            }
        }
        // Include the last panel's closed end without double counting joins.
        if(m==last){
            for(int channel:{TC_Track,TC_WayTrack,TC_Platform})
                for(const auto& p:Slot.Instances[channel])if(p.b==last){
                    const auto s=project(Line,frame,p,lip);
                    if(channel==TC_Platform)slabs.push_back(s);
                    else axes.push_back(s.centre);
                }
        }
        VERIFY(axes.size()==9 && slabs.size()==4);
        std::sort(axes.begin(),axes.end());
        for(size_t i=1;i<axes.size();++i)minGap=std::min(minGap,axes[i]-axes[i-1]);
        for(int i=0;i<2;++i){
            const double base=10.5+4.*i;
            const double lane=Line.Surface.track(m,base)+Line.Gates.widening(m)+Line.Locals.shift(m,base);
            maxShift=std::max(maxShift,std::abs(lane-base));
            chordDrift=std::max(chordDrift,std::abs(axes[7+i]-lane));
        }
        for(const auto& slab:slabs)for(double y:axes)
            minLip=std::min(minLip,std::abs(y-slab.centre)-slab.half);
        if(m==mark){
            std::cout<<slot<<'\t'<<service<<'\t'<<(Line.down?"down":"up")<<'\t'<<mark<<'\t';
            for(double y:axes)std::cout<<y<<' ';
        }
    }
    std::cout<<'\t'<<maxShift<<'\t'<<chordDrift<<'\t'<<minGap<<'\t'<<minLip<<std::endl;
    // Regression thresholds, not safety or real-world clearance certification.
    VERIFY(minGap>=3.49 && minLip>=1.60 && chordDrift<.10);
    return true;
}

bool audit(){
    const std::string root=OT_REPO_ROOT;
    std::ifstream mesh(root+"/Tools/RailArt/scenery.py");
    std::ostringstream source;source<<mesh.rdbuf();
    VERIFY(mesh && source.str().find("m.box(0,3.033*s,1.239,20,.253,.217,'concrete')")!=std::string::npos);
    std::ifstream input(root+"/Data/Routes/yokosuka_local.json");
    std::ostringstream raw;raw<<input.rdbuf();
    auto pack=std::make_shared<data::ScenarioBundle>();
    std::vector<data::Diagnostic> errors;
    VERIFY(input && data::loadScenarioBundleFromJson(raw.str(),*pack,errors));
    VERIFY(game::appendTokyo(*pack) && game::appendChiba(*pack) && game::appendDown(*pack));
    VERIFY(game::sotetsu::append(*pack) && game::hapi::append(*pack) && game::tokyu::append(*pack));
    VERIFY(game::expansion::append(*pack) && game::extendKosugi(*pack));
    for(auto& trip:pack->services)VERIFY(game::applyRestrictions(*pack,trip));
    game::DepartureBoard board;
    VERIFY(board.read(*pack,false));
    const auto digest=data::sha256Hex(raw.str()+"/shinagawa");
    std::set<int> checked;
    const std::set<int> expected{1,2,3,4,5,6,7,9,10,11,12,13,14,15,62};
    std::cout<<std::fixed<<std::setprecision(6)
             <<"slot\tservice\tdirection\tstation_m\taxes_m\tmax_parallel_shift_m\tchord_drift_m\tmin_gap_m\tmin_platform_edge_m\n";
    for(const auto& row:board.services){
        if(!expected.count(row.slot))continue;
        VERIFY(checked.insert(row.slot).second);
        auto run=game::RunSession::start(pack,digest,row.serviceId,"shinagawa");
        VERIFY(run);
        const auto& path=run->state().resolvedPath();
        rail::Alignment line;line.reset(path,false,false);
        if(!station(*pack,path,row.slot,row.serviceId,line)){
            std::cerr<<"slot "<<row.slot<<" "<<row.serviceId<<'\n';
            return false;
        }
    }
    VERIFY(checked==expected);
    return true;
}
} // namespace
int main(){return audit()?0:1;}
