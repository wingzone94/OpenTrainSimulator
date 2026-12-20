#pragma once
#include "Sim/OTSimTypes.h"

namespace ot::game {
// An operating scenario, not an interlocking model. No assumed lead train.
// Signal positions use the authored track frame, not real railway kilometres.
enum class RouteLamp : uint8_t { Green, Yellow, Red };
inline RouteLamp routeLamp(bool down,double m,bool otherRoad,bool arrived) {
    if(otherRoad)return RouteLamp::Red;
    if(down) {
        if(m==11717.)return arrived?RouteLamp::Green:RouteLamp::Red;
        if(m==12666. && !arrived)return RouteLamp::Yellow;
    } else {
        if(m==12038.)return arrived?RouteLamp::Green:RouteLamp::Red;
        if(m==11517. && !arrived)return RouteLamp::Yellow;
    }
    return RouteLamp::Green;
}
// Game-only braking envelope for the next lower band. Values are tuning
// constants, not a reproduction of railway protection equipment.
inline bool restrictionBrake(const sim::Snapshot& s) {
    if(s.phase!=sim::RunPhase::Running || !s.limitMps)return false;
    if(s.speedMps>*s.limitMps+.05)return true;
    if(!s.notice || s.notice->limitMps>=*s.limitMps || s.notice->atM<s.pathM)return false;
    const double remaining=s.notice->atM-s.pathM;
    const double v=s.speedMps, target=s.notice->limitMps;
    return v>target && v*v>target*target+2.*.46*remaining;
}
inline bool zushiReleased(const sim::Snapshot& s,const data::Service& service) {
    if(s.callIndex>=service.calls.size())return false;
    const auto& call=service.calls[s.callIndex];
    // A confirmed station stop releases only the selected departure road.
    return call.nodeId=="zushi" && s.callIndex+1<service.calls.size() &&
        !s.joinPrompt && !s.detachBlackout && s.phase!=sim::RunPhase::Failed;
}
}
