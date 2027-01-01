#pragma once
#include "UnoCoupling.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace ot::game {
struct LinkSound {
    using Approach=UnoCoupling::Approach;
    using Result=Approach::Result;
    static std::string cue(const UnoCoupling& link,bool hard){
        // No separate recording: a knuckle coupler borrows the older coaches' cue.
        if(link.atOkayama() || link.movingModel()==UnoCoupling::Banker)return std::string("OnceLink_U113_U115")+(hard?"_Hard":"_Lock");
        return std::string("OnceLink_")+expansion::Drivers[link.movingModel()].mesh+"_"+
               expansion::Drivers[link.waitingModel()].mesh+(hard?"_Hard":"_Lock");
    }
    // Never convert a timeout into a contact, or replay a muted edge.
    static bool contact(const UnoCoupling& link,bool edge,bool muted){
        return edge && !muted && link.ended() && !link.motion.gap &&
            (link.motion.result==Result::Joined || link.motion.result==Result::TooFast);
    }
    static float force(const Approach& a){
        return float(std::sqrt(std::min(1.,a.kmh()/Approach::limitKmh)));
    }
    static float gain(const Approach& a){
        return a.failed()?.76f:.31f+.369f*force(a);
    }
    static float rate(const Approach& a){
        return a.failed()?.926f:.944f+.105f*force(a);
    }
};
}
