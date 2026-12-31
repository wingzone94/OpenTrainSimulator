#pragma once
#include "JobanLocal.h"
#include "ChuoLocalSites.h"
#include "Data/OTDataTypes.h"
#include "Sobu.h"
#include "Sim/OfunaProfile.h"
#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace ot::game {
// Offsets are in the fictional, distance-compressed prototype. They must never
// be used as track chainage, arrival times, braking targets or stop events.
enum class GuideKind { Stop, Pass, Parallel };
struct GuidePoint {
    double atM;
    std::string name,line;
    GuideKind kind;
};
struct GuideAnchor {
    const char* edge;
    int metre;
    const char* name;
    const char* line;
    bool adjacent;
};
inline constexpr GuideAnchor kAnchors[]={
    {"e_07",1710,"北鎌倉","横須賀線",false},
    {"e_08",1570,"戸塚","横須賀線",false},
    {"e_08",3010,"東戸塚","横須賀線",false},
    {"e_08",4620,"保土ケ谷","横須賀線",false},
    {"e_09",680,"東神奈川","京浜東北線",true},
    {"e_09",1490,"新子安","京浜東北線",true},
    {"e_09",2350,"鶴見","京浜東北線",true},
    {"e_09",3750,"新川崎","横須賀線",false},
    {"e_09",4960,"武蔵小杉","横須賀線",false},
    {"e_09",6550,"西大井","横須賀線",false},
    {"e_09a",680,"東神奈川","京浜東北線",true},
    {"e_09a",1490,"新子安","京浜東北線",true},
    {"e_09a",2350,"鶴見","京浜東北線",true},
    {"e_10",3140,"新橋","横須賀線",false},
    {"e_11",1080,"新日本橋","総武快速線",false},
    {"e_11",2050,"馬喰町","総武快速線",false},
    {"e_11",3180,"両国","中央・総武線",true},
    {"e_12",551,"亀戸","中央・総武線",true},
    {"e_12",1310,"平井","中央・総武線",true},
    {"e_12",2015,"新小岩","総武快速線",false},
    {"e_12",2890,"小岩","中央・総武線",true},
    {"e_12",3780,"市川","総武快速線",false},
    {"e_12",4500,"本八幡","中央・総武線",true},
    {"e_12",5170,"下総中山","中央・総武線",true},
    {"e_12",5870,"西船橋","中央・総武線",true},
    {"e_13",1640,"東船橋","中央・総武線",true},
    {"e_14",1080,"幕張本郷","中央・総武線",true},
    {"e_14",1980,"幕張","中央・総武線",true},
    {"e_14",2850,"新検見川","中央・総武線",true},
    {"e_14",4330,"稲毛","総武快速線",false},
    {"e_14",5540,"西千葉","中央・総武線",true},
    {"e_ap_1",640,"東千葉","総武本線",false},
    {"e_ap_1",2090,"都賀","総武本線",false},
    {"e_ap_1",3580,"四街道","総武本線",false},
    {"e_ap_1",5360,"物井","総武本線",false},
    {"e_ap_2",3160,"酒々井","成田線",false},
    {"e_ap_3",4660,"空港第2ビル","成田線",false},
    // Signal station between the tunnels, 35.8 km from Takasaki.
    {"su_leg_7",6100,"熊ノ平","信越本線",false},
    {"st_leg_30",6100,"熊ノ平","信越本線",false},
    {"sd_leg_0",5600,"熊ノ平","信越本線",false}
};
class RouteGuide {
public:
    std::vector<GuidePoint> points;
    void build(const data::ResolvedPath& path,const data::Service& service,
               const std::map<std::string,std::string>& names) {
        points.clear();
        if (path.vertexNodeIds.size()!=path.cumulativeM.size() ||
            path.edgeIds.size()+1!=path.cumulativeM.size()) return;
        for (size_t i=0;i<path.edgeIds.size();++i) {
            const auto& id=path.edgeIds[i];
            std::string_view source(id);
            const bool reverse=source.substr(0,5)=="down_";
            if(reverse)source.remove_prefix(5);
            const auto* leg=rapidLeg(source);
            const std::string_view edge=leg?std::string_view(leg->source):source;
            const size_t first=points.size();
            for (const auto& p:kAnchors) {
                const int local=p.metre-(leg?leg->offset:0);
                if(edge==p.edge && local>0 && path.cumulativeM[i]+local<path.cumulativeM[i+1]){
                    // The southbound cab starts at the opposite stop board.
                    // Align adjacent station notices with the visible platforms.
                    const double board=reverse && p.adjacent && edge=="e_14" && sim::ofuna::towardKurihama(path)?
                        245.:0.;
                    points.push_back({reverse?path.cumulativeM[i+1]-local-board:path.cumulativeM[i]+local,p.name,p.line,p.adjacent?GuideKind::Parallel:GuideKind::Pass});
                }
            }
            if(reverse)std::reverse(points.begin()+first,points.end());
            const bool inbound=service.id=="svc_b3_jn_rapid_e231";
            if(inbound || service.id=="svc_b3_jk_rapid_e231"){
                for(const auto& station:joban::stations){
                    const double mark=inbound?39600.-station.centre:station.centre;
                    if(mark>path.cumulativeM[i] && mark<path.cumulativeM[i+1])
                        points.push_back({mark,station.name,"常磐線",GuideKind::Pass});
                }
                std::sort(points.begin()+first,points.end(),[](const auto& a,const auto& b){return a.atM<b.atM;});
            }
            auto name=names.find(path.vertexNodeIds[i+1]);
            if (name==names.end()) continue;
            const bool stop=std::any_of(service.calls.begin(),service.calls.end(),[&](const auto& c){return size_t(c.vertex)==i+1;});
            if(!stop && chuo::localOnly(path.vertexNodeIds[i+1]))
                points.push_back({path.cumulativeM[i+1],name->second,"中央・総武線各駅停車",GuideKind::Parallel});
            else points.push_back({path.cumulativeM[i+1],name->second,"",stop?GuideKind::Stop:GuideKind::Pass});
        }
    }
    const GuidePoint* next(double m) const {
        auto it=std::upper_bound(points.begin(),points.end(),m,[](double a,const GuidePoint& b){return a<b.atM;});
        return it==points.end()?nullptr:&*it;
    }
};
} // namespace ot::game
