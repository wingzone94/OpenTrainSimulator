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
enum Piece:int { PEnd,PRear,PIdle,PMid,PPan,PLeaf,PLeafEnd,PBoard,PDeluxe,PNobi,PGreen4,PGreen5,PGreenDoor,Pieces };
inline constexpr const char* PieceNames[]={"End","Rear","Idle","Mid","Pan","Leaf","LeafEnd","Board","Deluxe","Nobi","Green4","Green5","GreenDoor"};
// Two sets coupled nose to nose show no lamps at the joint.
inline bool joint(int family,int index) {
    const auto r=role(family,index);
    return (r==Rear && index+1<Types[family].count) || (r==Front && index>0);
}
// The oncoming Sunrise heads for Tokyo when the player's train is down.
// carPose already turns rear cabs, including the inward-facing dark cab.
inline bool reverseSleeperCoach(int family,int index,bool down,bool priorContent=false){
    return !priorContent && family==Sunrise && game::expansion::sunriseCoachReversed(index%7,down);
}
inline Piece piece(int family,int index,bool down,bool priorContent=false) {
    const auto& item=Newer[family];
    const auto r=role(family,index);
    if(r==Front || r==Rear)return item.idle && joint(family,index)?PIdle:r==Rear?PRear:PEnd;
    if(family==Sunrise && !priorContent){
        switch(shell(family,index,down)){
        case Suite:return PDeluxe;
        case Seats:return PNobi;
        case Solo:return PPan;
        default:return PMid;
        }
    }
    if(r==Double)return index+1==Types[family].alternate?PGreen4:PGreen5;
    int gear=0;
    visitRoof(family,index,down,[&](RoofPart){++gear;});
    return item.collector && (gear || !item.middle)?PPan:PMid;
}
}
