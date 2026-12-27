#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace ot::audio {
// What the driver, the dispatcher and the conductor say during an incident.
// Only the committed stage is read, so the talk never alters a run: replays
// and saves are the same with the sound on or off.
struct RadioLine {const char* clip;double seconds;int spare;};
struct RadioText {const char *clip,*text;double seconds;};
struct RadioRow {int kind,stage,count;RadioLine lines[9];};
#include "RadioScript.inl"
enum class RadioStage { Order, Hold, Resume, Slow, Clear };
inline const RadioRow* radio(int kind,RadioStage stage) {
    for(const auto& row:radioRows)if(row.kind==kind && row.stage==int(stage))return &row;
    return nullptr;
}
constexpr double radioGap=.35; // breath between two speakers
// Leaves out spare lines, a whole level at a time, until the rest fits. A
// request and its answer share a level.
inline std::vector<std::string> radioTalk(int kind,RadioStage stage,const std::string& place,
                                          double room,double* taken=nullptr) {
    std::vector<std::string> out;
    if(taken)*taken=0.;
    const auto* row=radio(kind,stage);
    if(!row)return out;
    bool keep[9];double sum=0.;
    for(int i=0;i<row->count;++i) {
        keep[i]=row->lines[i].clip[0]!='@' || !place.empty();
        if(keep[i])sum+=row->lines[i].seconds+radioGap;
    }
    for(int level=2;level>0 && sum>room;--level)for(int i=0;i<row->count;++i)
        if(keep[i] && row->lines[i].spare==level) {keep[i]=false;sum-=row->lines[i].seconds+radioGap;}
    // A question is never left without its answer: drop the exchange instead.
    if(sum>room)return out;
    for(int i=0;i<row->count;++i)if(keep[i]) {
        const std::string clip=row->lines[i].clip;
        out.push_back("Radio_"+(clip=="@"?"D_Where_"+place:clip));
    }
    if(taken)*taken=sum;
    return out;
}
// Follows one run. step() is called once per frame and returns the clips that
// start now. Loading into an incident joins it silently at the current stage.
class RadioDirector {
public:
    enum class Seen { Clear, Order, Hold, Caution };
    std::vector<std::string> step(uint64_t generation,Seen stage,int kind,int holdS,int remaining,
                                  const std::string& place) {
        if(generation!=session) {
            session=generation;was=stage;last=kind;
            resumed=stage!=Seen::Hold || remaining<holdS;spoke=false;
            return {};
        }
        std::vector<std::string> out;
        if(stage!=was) {
            const Seen before=was;was=stage;
            if(stage==Seen::Order) {last=kind;spoke=true;out=radioTalk(kind,RadioStage::Order,"",30.);}
            else if(stage==Seen::Hold) {
                last=kind;spoke=true;resumed=false;
                double end=0.;radioTalk(kind,RadioStage::Resume,"",60.,&end);
                resumeAt=int(end)+2;
                out=radioTalk(kind,RadioStage::Hold,place,double(holdS-resumeAt)-2.);
            } else if(stage==Seen::Caution) {
                // A slow order alone, or the restart after a stop that was talked over.
                last=kind;
                if(before==Seen::Clear)spoke=true;
                if(spoke)out=radioTalk(kind,RadioStage::Slow,"",60.);
            } else if(spoke) {spoke=false;out=radioTalk(last,RadioStage::Clear,"",30.);}
            return out;
        }
        if(stage==Seen::Hold && !resumed && remaining<=resumeAt) {
            resumed=true;out=radioTalk(kind,RadioStage::Resume,"",60.);
        }
        return out;
    }
private:
    uint64_t session=0;
    Seen was=Seen::Clear;
    int last=0,resumeAt=0;
    bool resumed=true,spoke=false;
};
}
