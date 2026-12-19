#pragma once
#include <cstdint>
namespace ot::startup {
// Completion means a draw was observed and a subsequent render-thread fence
// retired. It never means that every possible PSO has been encountered.
struct Preparation {
    enum Stage { Fleet, Route, Rain, Title, Cache, Finished };
    static constexpr int Steps=4;
    Stage stage=Finished;
    double begin=0.,entered=0.,lastChange=0.,durations[Steps+1]={};
    std::uint32_t initial=0,queue=0,peak=0;
    std::uint64_t firstRender=0;
    bool submitted=false,waiting=false,background=false,interrupted=false;
    int mask=0;
    bool active() const {return stage!=Finished;}
    bool drawing() const {return stage<Cache;}
    int completed() const {
        int n=0;
        for(int i=0;i<Steps;++i)n+=int(bool(mask&(1<<i)));
        return n;
    }
    void open(double now,std::uint32_t count) {
        *this=Preparation{};
        stage=Fleet;
        begin=entered=lastChange=now;
        initial=queue=peak=count;
    }
    void observe(double now,std::uint32_t count) {
        if(queue!=count) lastChange=now;
        queue=count;
        if(peak<count)peak=count;
    }
    void submit(std::uint64_t frames) {
        if(drawing() && !submitted){firstRender=frames;submitted=true;}
    }
    bool fenceNeeded() const {return submitted && !waiting;}
    void interrupt(double now) {
        if(!active())return;
        interrupted=true;
        durations[int(stage)]=now-entered;
        stage=Finished;
    }
    bool advance(double now,std::uint64_t frames,bool retired) {
        if(!active())return false;
        if(drawing()) {
            if(!waiting || !retired || frames<=firstRender)return false;
            durations[int(stage)]=now-entered;
            mask|=1<<int(stage);
            stage=Stage(int(stage)+1);
            entered=now;waiting=submitted=false;
            if(stage!=Cache)return true;
        }
        if(queue && now-lastChange<4. && now-entered<12.)return false;
        durations[int(Cache)]=now-entered;
        background=queue>0;
        stage=Finished;
        return true;
    }
};
}
