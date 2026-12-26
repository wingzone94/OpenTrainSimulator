#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

namespace ot::audio {
// One announcement is a list of short sentences played in turn. The female and
// the male voice hold the same set, so a setting can swap them at any leg.
struct StationTalk {const char* id;const char* key;int change,end;};
struct ServiceTalk {const char* id;const char* chime;const char* hail;const char* train;const char* before[3];const char* extra[3];};
#include "AnnouncementScript.inl"
inline const StationTalk* station(const std::string& id) {
    for(const auto& row:stations)if(id==row.id)return &row;
    return nullptr;
}
inline const ServiceTalk* service(const std::string& id) {
    for(const auto& row:services)if(id==row.id)return &row;
    return nullptr;
}
inline double approachAt(double length) {
    return length-std::clamp(.44*length,110.,535.);
}
// 0: female after departure, male before arrival. 1: female. 2: male. 3: off.
inline char voiceOf(int mode,bool arriving) {
    return mode==1?'F':mode==2?'M':mode==0?(arriving?'M':'F'):0;
}
inline std::vector<std::string> talk(const ServiceTalk* run,const StationTalk* next,size_t call,
                                     bool terminal,bool arriving,double length,int mode) {
    std::vector<std::string> out;
    char who=voiceOf(mode,arriving);
    // On the limited express the conductor speaks all the way.
    if(!mode && run && std::string(run->chime)=="Bell")who='M';
    if(!who || !next)return out;
    const auto say=[&](const std::string& what){out.push_back(std::string("Say")+who+"_"+what);};
    const std::string key=next->key;
    // Two Shin'etsu workings stop to couple and uncouple the bankers.
    const bool pass=run && (std::string(run->id).find("_su_")!=std::string::npos ||
                            std::string(run->id).find("_st_")!=std::string::npos);
    const bool descent=run && std::string(run->id).find("_sd_")!=std::string::npos;
    if(arriving) {
        const bool last=terminal && next->end;
        say((last?"End_":"Soon_")+key);
        if(next->change)say("Change_"+key);
        if(pass && key=="se_yokokawa")say("Couple");
        if(pass && key=="se_karuizawa" && !last)say("Uncouple");
        if(descent && key=="se_yokokawa")say("Release");
        if(last){say("Lost");say("Thanks");}
        return out;
    }
    // Seconds before the arrival announcement, at a modest average speed.
    const double room=approachAt(length)/16.;
    const bool first=!call && run;
    double used=15.;
    if(first && *run->chime && room>22.){say(run->chime);used+=3.;}
    if(first && room>17.)say(run->hail);
    if(run && (!call || call%4==0) && room>14.)say(run->train);
    if(first)for(const char* more:run->before)if(*more && used+7.<room){used+=7.;say(more);}
    say("Next_"+key);
    if(next->change)say("Change_"+key);
    if(first)for(const char* more:run->extra)if(*more && used+10.<room){used+=10.;say(more);}
    return out;
}
// State belongs to a live leg. Loading or seeking into a leg cannot replay a
// sentence already due. Pausing never rearms it. Pending I/O may finish late,
// so the generation, route and distance are checked again before playback.
class Announcer {
public:
    bool select(uint64_t generation,size_t leg,const StationTalk* entry,double distance,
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
    const StationTalk* next=nullptr;
    uint64_t session=0;
    size_t call=0;
    int mode=-1;
    double due=12.,expiry=70.;
    bool consumed=true;
};
}
