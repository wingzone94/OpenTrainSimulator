#pragma once
#include "RunSession.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace ot::game {
// Operational incidents. A director watches the committed state and issues
// commanded speeds through RunSession::signal(), so every order is on the
// input tape: saves, replays and the assisted driver need nothing new.
// Causes, hold times and caution speeds are invented for the game.
class Disruption {
public:
    enum class Kind { Radio, Crossing, Animal, Quake, Wind, Ahead, Signal, Count };
    enum class Stage { Clear, Order, Hold, Caution };
    enum class Rate { Off, Some, Often };
    struct Event { Kind kind;double at;int holdS;double cautionKmh,cautionM; };
    struct Text { const char *title,*order,*hold,*caution; };
    static const Text& text(Kind k){
        static constexpr Text table[]={
            {"防護無線を受信","直ちに停車してください","付近の安全を確認しています","徐行で運転を再開"},
            {"踏切の非常ボタン","直ちに停車してください","踏切内の安全を確認しています","踏切まで徐行してください"},
            {"線路内に動物","直ちに停車してください","車両の点検をしています","徐行で運転を再開"},
            {"地震を検知","直ちに停車してください","線路の点検をしています","徐行で点検しながら運転"},
            {"強風による速度規制","速度を落としてください","","規制区間を徐行中"},
            {"先行列車に接近","速度を落としてください","","先行列車との間隔を調整中"},
            {"信号確認","停車して指示を待ってください","信号機を確認しています","次の信号機まで徐行"}};
        return table[int(k)];
    }
    static bool stops(Kind k){return k!=Kind::Wind && k!=Kind::Ahead;}
    // Between stations only: at least 900 m out and with room to recover.
    static std::vector<Event> plan(uint64_t seed,const std::vector<double>& stationM,Rate rate){
        std::vector<Event> out;
        if(rate==Rate::Off)return out;
        uint64_t s=seed^0x9e3779b97f4a7c15ull;
        const auto roll=[&](){
            s+=0x9e3779b97f4a7c15ull;
            uint64_t z=s;z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;
            return z^(z>>31);
        };
        const double gap=rate==Rate::Some?26000.:9000.;
        double last=rate==Rate::Some?-gap*.6:-gap*.5;
        for(size_t i=1;i<stationM.size();++i){
            const double a=stationM[i-1]+900.,b=stationM[i]-2400.;
            const auto place=roll(),chance=roll(),kind=roll(),wait=roll();
            if(b-a<500. || a-last<gap || chance%100>=(rate==Rate::Some?45u:75u))continue;
            Event e{Kind(kind%uint64_t(Kind::Count)),std::floor(a+(b-a)*double(place%1000)/1000.),0,25.,400.};
            const double room=stationM[i]-500.-e.at;
            switch(e.kind){
            case Kind::Quake:e.holdS=90+int(wait%60);e.cautionKmh=15.;e.cautionM=700.;break;
            case Kind::Wind:e.cautionKmh=45.;e.cautionM=2600.;break;
            case Kind::Ahead:e.cautionKmh=40.;e.cautionM=1400.;break;
            default:e.holdS=45+int(wait%50);break;
            }
            e.cautionM=std::min(e.cautionM,std::max(300.,room-900.));
            out.push_back(e);last=e.at;
        }
        return out;
    }
    void reset(const sim::Simulation& run,uint64_t variation,Rate rate){
        std::vector<double> stops;
        const auto& path=run.resolvedPath();
        for(const auto& call:run.service().calls)stops.push_back(path.cumulativeM[size_t(call.vertex)]);
        events=plan(run.service().seed^(variation*0x100000001b3ull),stops,rate);
        next=0;stage_=Stage::Clear;
        const auto& s=run.currentSnapshot();
        while(next<events.size() && events[next].at<s.pathM)++next;
        // A save made during an incident resumes in the matching stage.
        if(next && s.mode==sim::SignalMode::Atc && s.commandMps && s.limitMps && *s.commandMps<*s.limitMps-.01){
            --next;since=s.tick;
            stage_=*s.commandMps<=0.?Stage::Order:Stage::Caution;
            until=s.pathM+.5*events[next].cautionM;
        }
    }
    // Once per frame, after the session has advanced.
    void update(RunSession& run){
        const auto& s=run.state().currentSnapshot();
        if(run.replaying() || next>=events.size())return;
        if(s.phase==sim::RunPhase::Failed || s.phase==sim::RunPhase::Completed){
            if(stage_!=Stage::Clear)finish(run);
            return;
        }
        const auto& e=events[next];
        switch(stage_){
        case Stage::Clear:
            if(s.pathM<e.at || s.phase!=sim::RunPhase::Running)return;
            // Skipped by a jump to another station, or coasting to a stand.
            if(s.pathM>e.at+400. || s.speedMps<5.){++next;return;}
            since=s.tick;
            if(stops(e.kind)){stage_=Stage::Order;run.signal(sim::SignalMode::Atc,0.);}
            else caution(run,e,s.pathM);
            return;
        case Stage::Order:
            if(s.speedMps<=.05){stage_=Stage::Hold;since=s.tick;}
            return;
        case Stage::Hold:
            if(s.tick>=since+uint64_t(e.holdS)*60u)caution(run,e,s.pathM);
            return;
        case Stage::Caution:
            // The normal limit returns before the braking curve of a stop.
            if(s.pathM>=until || s.phase!=sim::RunPhase::Running)finish(run);
            return;
        }
    }
    Stage stage()const{return stage_;}
    bool active()const{return stage_!=Stage::Clear;}
    const Event* event()const{return next<events.size()?&events[next]:nullptr;}
    int remaining(uint64_t tick)const{
        return stage_==Stage::Hold?std::max(0,events[next].holdS-int((tick-since)/60)):0;
    }
    // An order to stop is enforced when the driver has not reacted.
    bool overdue(uint64_t tick)const{return stage_==Stage::Order && tick>since+45u*60u;}
    // Each run draws its own incidents; a reloaded save keeps them.
    static uint64_t variation(const std::string& run){
        uint64_t h=0xcbf29ce484222325ull;
        for(unsigned char c:run){h^=c;h*=0x100000001b3ull;}
        return h;
    }
    const char* instruction()const{
        if(!active())return "";
        const auto& t=text(events[next].kind);
        return stage_==Stage::Order?t.order:stage_==Stage::Hold?t.hold:t.caution;
    }
    const std::vector<Event>& all()const{return events;}
private:
    void caution(RunSession& run,const Event& e,double here){
        stage_=Stage::Caution;until=here+e.cautionM;
        const auto& s=run.state().currentSnapshot();
        const double v=e.cautionKmh/3.6;
        run.signal(sim::SignalMode::Atc,s.limitMps?std::min(v,*s.limitMps):v);
    }
    void finish(RunSession& run){
        run.signal(sim::SignalMode::Normal,std::nullopt);
        stage_=Stage::Clear;++next;
    }
    std::vector<Event> events;
    size_t next=0;
    Stage stage_=Stage::Clear;
    uint64_t since=0;
    double until=0.;
};
} // namespace ot::game
