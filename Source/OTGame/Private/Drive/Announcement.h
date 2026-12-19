#pragma once
#include <cstdint>
#include <string>

namespace ot::audio {
struct Sentence {const char* from;const char* to;const char* asset;};
inline constexpr Sentence sentences[]={
#include "AnnouncementIndex.inl"
};
inline const Sentence* sentence(const std::string& a,const std::string& b) {
    for(const auto& row:sentences)if(a==row.from && b==row.to)return &row;
    return nullptr;
}
// State belongs to a live leg. Loading or seeking into a leg cannot replay a
// sentence already due. Pausing never rearms it. Pending I/O may finish late,
// so the generation, route and distance are checked again before playback.
class Announcer {
public:
    bool select(uint64_t generation,size_t leg,const Sentence* entry,double distance) {
        if (generation==session && leg==call && entry==next)return false;
        session=generation;call=leg;next=entry;
        consumed=!next || distance>=12.;
        return true;
    }
    bool take(double distance,bool moving,bool audible,bool ready) {
        if(consumed || !moving || distance<12.)return false;
        if(distance>70. || !audible){consumed=true;return false;}
        if(!ready)return false;
        consumed=true;return true;
    }
    bool pending() const {return !consumed;}
private:
    const Sentence* next=nullptr;
    uint64_t session=0;
    size_t call=0;
    bool consumed=true;
};
}
