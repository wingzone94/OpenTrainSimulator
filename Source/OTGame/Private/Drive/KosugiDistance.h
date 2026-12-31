#pragma once
#include "RunningTime.h"
#include <algorithm>
namespace ot::game {
// Apply after building the derived diagrams so old tapes retain their original coordinate system.
inline bool extendKosugi(data::ScenarioBundle& pack){
    constexpr double old=1590.,length=6400.,extra=length-old;
    for(auto& edge:pack.edges){
        if(edge.id!="e_09c" && edge.id!="down_e_09c")continue;
        if(edge.lengthM==length)continue;
        if(edge.lengthM!=old)return false;
        for(auto& tile:pack.tiles)if(std::find(edge.tileIds.begin(),edge.tileIds.end(),tile.id)!=edge.tileIds.end()){
            tile.startM=std::round(tile.startM*length/old);
            tile.endM=std::round(tile.endM*length/old);
        }
        for(const auto& path:pack.paths){
            auto pos=std::find(path.edgeIds.begin(),path.edgeIds.end(),edge.id);
            if(pos==path.edgeIds.end())continue;
            const int vertex=int(pos-path.edgeIds.begin());
            double start=0.;
            for(auto i=path.edgeIds.begin();i!=pos;++i){
                const auto e=std::find_if(pack.edges.begin(),pack.edges.end(),[&](const auto& x){return x.id==*i;});
                if(e==pack.edges.end())return false;
                start+=e->lengthM;
            }
            const auto stretch=[&](double m){return m+std::clamp((m-start)/old,0.,1.)*extra;};
            for(auto& train:pack.services)if(train.pathId==path.id){
                for(auto& band:train.speedBands){
                    band.startM=stretch(band.startM);band.endM=stretch(band.endM);
                    if(band.noticeM)band.noticeM=stretch(*band.noticeM);
                }
                for(auto& call:train.calls)if(call.vertex>vertex){call.arrS+=200;call.depS+=200;}
            }
        }
        edge.lengthM=length;
    }
    return true;
}
}
