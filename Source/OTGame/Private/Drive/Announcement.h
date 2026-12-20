#pragma once
#include <cstdint>
#include <string>
#include <algorithm>
#include <cmath>

namespace ot::audio {
struct Sentence {
    const char* from;
    const char* to;
    const char* asset;
    const char* automatic="";
    const char* approach="";
    const char* crew="";
    // The dispatcher has already resolved the next scheduled call. Neither
    // the parallel line nor a station passed on this run can rearm a cue.
    const char* clip(int mode,bool arriving)const {
        if(mode<0 || mode>=3)return nullptr;
        if(arriving)return mode==1?approach:crew;
        return mode==2?asset:automatic;
    }
};
inline double approachAt(double length) {
    return length-std::clamp(.44*length,110.,535.);
}
inline constexpr Sentence sentences[]={
#include "AnnouncementIndex.inl"
};
inline constexpr Sentence terminals[]={
#include "AnnouncementTerminals.inl"
};
inline const Sentence* sentence(const std::string& a,const std::string& b,bool terminus=false) {
    if(terminus)for(const auto& row:terminals)if(a==row.from && b==row.to)return &row;
    for(const auto& row:sentences)if(a==row.from && b==row.to)return &row;
    return nullptr;
}
// State belongs to a live leg. Loading or seeking into a leg cannot replay a
// sentence already due. Pausing never rearms it. Pending I/O may finish late,
// so the generation, route and distance are checked again before playback.
class Announcer {
public:
    bool select(uint64_t generation,size_t leg,const Sentence* entry,double distance,
                int style=0,double threshold=12.,double latest=70.) {
        if (generation==session && leg==call && entry==next && mode==style &&
            threshold==due && latest==expiry)return false;
        session=generation;call=leg;next=entry;mode=style;due=threshold;expiry=latest;
        consumed=!next || style<0 || style>=3 || !std::isfinite(distance) ||
                 distance>=due || expiry<=due || due<0.;
        return true;
    }
    bool take(double distance,bool moving,bool audible,bool ready) {
        if(consumed || !moving || distance<due)return false;
        if(!std::isfinite(distance) || distance>expiry || !audible){consumed=true;return false;}
        if(!ready)return false;
        consumed=true;return true;
    }
    bool pending() const {return !consumed;}
private:
    const Sentence* next=nullptr;
    uint64_t session=0;
    size_t call=0;
    int mode=-1;
    double due=12.,expiry=70.;
    bool consumed=true;
};
}
