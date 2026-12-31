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
struct ServiceTalk {const char* id;const char* chime;const char* hail;const char* train;const char* before[3];const char* extra[3];
    // From this leg on the train is introduced differently: another line begins.
    struct Later {int call;const char* train;} later[2];};
#include "AnnouncementScript.inl"
inline const StationTalk* station(const std::string& id) {
    // Reuse existing station clips without changing the node IDs.
    static constexpr StationTalk trialStops[]={
        {"sk_todakoen","sk_todakoen",0,0},
        {"ln_ebisu","sk_ebisu",1,0},{"ln_nishioi","nishi_oi",0,0},
        {"ln_musashikosugi","musashi_kosugi",1,0},{"ln_oiso","tm_oiso",0,0},
        {"ln_kamonomiya","tm_kamonomiya",0,0}};
    for(const auto& row:trialStops)if(id==row.id)return &row;
    for(const auto& row:stations)if(id==row.id)return &row;
    return nullptr;
}
inline const ServiceTalk* service(const std::string& id) {
    // Greeting and station names only. No incorrect liner or express introduction.
    static constexpr ServiceTalk shonanTrials[]={
        {"svc_b3_ln_ss_trial_e231","","Hail_east","",{"","",""},{"","",""},{{0,""},{0,""}}},
        {"svc_b3_ln_ss_trial_e233","","Hail_east","",{"","",""},{"","",""},{{0,""},{0,""}}},
        {"svc_b3_lu_ss_trial_e231","","Hail_east","",{"","",""},{"","",""},{{0,""},{0,""}}},
        {"svc_b3_lu_ss_trial_e233","","Hail_east","",{"","",""},{"","",""},{{0,""},{0,""}}}};
    for(const auto& row:shonanTrials)if(id==row.id)return &row;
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
                                     bool terminal,bool arriving,double length,int mode,bool solo=false,bool shortened=false,bool cutHere=false,int variant=0) {
    std::vector<std::string> out;
    char who=voiceOf(mode,arriving);
    // On the limited express the conductor speaks all the way.
    if(!mode && run && std::string(run->chime)=="Bell")who='M';
    if(!who || !next)return out;
    const auto say=[&](const std::string& what){out.push_back(std::string("Say")+who+"_"+what);};
    const std::string key=next->key;
    // The trial stop has no matching spoken clip. Never announce a different station.
    if(key=="sk_todakoen"){say("Chime");return out;}
    // Two Shin'etsu workings stop to couple and uncouple the bankers.
    const bool pass=run && (std::string(run->id).find("_su_")!=std::string::npos ||
                            std::string(run->id).find("_st_")!=std::string::npos);
    const bool descent=run && std::string(run->id).find("_sd_")!=std::string::npos;
    const std::string id=run?run->id:"";
    const bool toJR=id.find("_ek_")!=std::string::npos || id.find("_yk_")!=std::string::npos;
    const bool toTokyu=id.find("_eo_")!=std::string::npos || id.find("_yo_")!=std::string::npos;
    const auto transfer=[&](){
        if(key=="sk_hazawa" && (toJR || toTokyu))
            say(toJR?"HazawaShin":"HazawaJR");
        else if(key=="musashi_kosugi" && toJR)say("KosugiJR");
        else if(key=="musashi_kosugi" && toTokyu)say("KosugiToyoko");
        else if(key=="musashi_kosugi" && id.find("_fj_")!=std::string::npos)say("KosugiFujisawa");
        else if(next->change)say("Change_"+key);
    };
    if(arriving && cutHere){
        say("Soon_"+key);
        say("Cut"+std::to_string(variant%3));
        if(key=="sk_hazawa" && (toJR || toTokyu))transfer();
        say("Lost");
        return out;
    }
    if(arriving) {
        const bool last=terminal && next->end;
        say((last?"End_":"Soon_")+key);
        transfer();
        if(pass && key=="se_yokokawa")say("Couple");
        if(pass && key=="se_karuizawa" && !last)say("Uncouple");
        if(descent && key=="se_yokokawa")say("Release");
        if(terminal){say("Lost");say("Thanks");}
        return out;
    }
    // Seconds before the arrival announcement, at a modest average speed.
    const double room=approachAt(length)/16.;
    const bool first=!call && run;
    double used=19.; // measured: 6.3 greeting, 5-9.6 train, 3.2 next, 3.5 change
    if(first && *run->chime && room>26.){say(run->chime);used+=3.6;}
    if(first && room>20.5)say(run->hail);
    if(!shortened && run && room>17.){
        const char* train=run->train;
        bool changed=false;
        for(const auto& part:run->later)if(part.call && int(call)>=part.call){train=part.train;changed=int(call)==part.call;}
        // Trials without a matching train description still announce each stop.
        if(*train && (!call || call%4==0 || changed))say(train);
    }
    const bool johoku=run && std::string(run->id).find("_jh_")!=std::string::npos;
    if(!call && (solo || johoku)){
        say(johoku?"OneMan":"Solo");
        used+=johoku?8.:4.;
    }
    if(first && !shortened)for(const char* more:run->before)if(*more && used+8.9<room){used+=8.9;say(more);}
    say("Next_"+key);
    transfer();
    if(first && !shortened)for(const char* more:run->extra)if(*more && std::string(more)!="OneMan" && used+13.4<room){used+=13.4;say(more);}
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
