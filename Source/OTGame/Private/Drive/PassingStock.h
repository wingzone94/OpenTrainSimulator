#pragma once
#include "CarLayout.h"
#include "TrafficPlan.h"
#include <iterator>

namespace ot::traffic {
// The trains met on the way share the sculpted bodies of the PhotoFleet set.
// Formation, timing and coupler pitch stay those of the family in TrafficPlan.
struct NewerStock {
    const char* mesh="";
    const char* board="";
    bool middle=false,collector=false,leadLeaf=false,idle=false;
    game::CarGeometry end{},mid{};
};
#include "PassingStock.inl"
inline const NewerStock* newer(int family) {
    return family>=0 && family<Count && Newer[family].mesh[0]?&Newer[family]:nullptr;
}
enum Piece:int { PEnd,PRear,PIdle,PMid,PPan,PLeaf,PLeafEnd,PBoard,Pieces };
inline constexpr const char* PieceNames[]={"End","Rear","Idle","Mid","Pan","Leaf","LeafEnd","Board"};
// Two sets coupled nose to nose show no lamps at the joint.
inline bool joint(int family,int index) {
    const auto r=role(family,index);
    return (r==Rear && index+1<Types[family].count) || (r==Front && index>0);
}
inline Piece piece(int family,int index,bool down) {
    const auto& item=Newer[family];
    const auto r=role(family,index);
    if(r==Front || r==Rear)return item.idle && joint(family,index)?PIdle:r==Rear?PRear:PEnd;
    int gear=0;
    visitRoof(family,index,down,[&](RoofPart){++gear;});
    return item.collector && (gear || !item.middle)?PPan:PMid;
}
// Green cars of the suburban E231 have no sculpted body yet.
inline bool olderShell(int family,int index) {return role(family,index)==Double;}
}
