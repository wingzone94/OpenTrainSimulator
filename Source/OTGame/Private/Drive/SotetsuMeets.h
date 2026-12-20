#pragma once
#include "Sotetsu.h"
namespace ot::game::sotetsu {
struct PassingStock {const char* mesh;const char* name;int cars;};
inline constexpr PassingStock Roster[]={
    {"T3020","東急3020系",8},{"T50504000","東急5050系4000番台",10},
    {"T3000","東急3000系",8},{"T3000R","東急3000系 リニューアル",8},
    {"T5080","東急5080系",8},{"S11000","相鉄11000系",10},
    {"S8000","相鉄8000系",10},{"S9000","相鉄9000系",10},{"S10000","相鉄10000系",10}
};
struct Crossing {int chainage,stock,kmh;};
// Game traffic, chainages referenced to Yokohama. Tokyu stays west of Nishiya.
inline constexpr Crossing Crossings[]={
    {1450,8,56},{4650,6,63},{8650,0,65},{10400,2,68},{12700,1,73},
    {14800,7,70},{16600,4,65},{18900,3,72},{22200,5,67}
};
inline double passTime(const data::Service& train,double m){
    const auto& calls=train.calls;
    for(size_t i=1;i<calls.size();++i){
        const bool west=calls.front().nodeId=="so_yokohama";
        auto at=[west](int64_t v){return west?Stops[v].m:24600-Stops[17-v].m;};
        const double x0=at(calls[i-1].vertex),x1=at(calls[i].vertex);
        if(m<=x1)return calls[i-1].depS+(calls[i].arrS-calls[i-1].depS)*(m-x0)/(x1-x0)-calls.front().depS;
    }
    return -1;
}
inline double position(const data::Service& train,const Crossing& c,double seconds){
    const double x=train.calls.front().nodeId=="so_yokohama"?c.chainage:24600-c.chainage;
    return x+(passTime(train,x)-seconds)*c.kmh/3.6;
}
}
