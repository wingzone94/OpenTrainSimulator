#pragma once
#include "RunSession.h"
#include "PlatformSites.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string_view>

namespace ot::game {
// Operational incidents. A director watches the committed state and issues
// commanded speeds through RunSession::signal(), so every order is on the
// input tape: saves, replays and the assisted driver need nothing new.
// Causes, hold times and caution speeds are invented for the game.
class Disruption {
public:
    enum class Kind { Radio, Crossing, Animal, Quake, Wind, Ahead, Signal, Injury,
        Gale, Rain, Lightning, Button, Dash, Stones,
        Vehicle, Gates, Count };
    enum class Stage { Clear, Order, Hold, Caution };
    enum class Rate { Off, Some, Often };
    struct Event { Kind kind;double at;int holdS;double cautionKmh,cautionM,roomM=0.; };
    // What the weather can bring. Gale, rain and lightning need it.
    struct Sky {
        bool wind,rain,thunder;
        constexpr Sky(bool w=false,bool r=false,bool t=false):wind(w),rain(r),thunder(t){}
    };
    struct Text { const char *title,*order,*hold,*caution; };
    static const Text& text(Kind k){
        static constexpr Text table[]={
            {"防護無線を受信","直ちに停車してください","付近の安全を確認しています","徐行で運転を再開"},
            {"踏切の非常ボタン","直ちに停車してください","踏切内の安全を確認しています","踏切まで徐行してください"},
            {"線路内に動物","直ちに停車してください","車両の点検をしています","徐行で運転を再開"},
            {"地震を検知","直ちに停車してください","線路の点検をしています","徐行で点検しながら運転"},
            {"強風による速度規制","速度を落としてください","","規制区間を徐行中"},
            {"先行列車に接近","速度を落としてください","","先行列車との間隔を調整中"},
            {"信号確認","停車して指示を待ってください","信号機を確認しています","次の信号機まで徐行"},
            {"前方の区間で人身事故","停車してください","運転の再開を待っています","徐行で運転を再開"},
            {"風速規制","停車してください","風が弱まるのを待っています","徐行で運転を再開"},
            {"雨量規制","速度を落としてください","","規制区間を徐行中"},
            {"落雷","停車してください","架線と信号の設備を確認しています","徐行で運転を再開"},
            {"非常停止ボタン取り扱い","直ちに停車してください","ホームの安全を確認しています","駅まで徐行してください"},
            {"踏切の直前横断","直ちに停車してください","車両と踏切を確認しています","徐行で運転を再開"},
            {"置き石","直ちに停車してください","線路と車両を点検しています","徐行で運転を再開"},
            {"車両点検","停車してください","車両の機器を点検しています","徐行で様子を見ながら運転"},
            {"ホームドア点検","停車してください","この先の駅でホームドアを点検しています","駅まで徐行してください"}};
        return table[int(k)];
    }
    static bool stops(Kind k){return k!=Kind::Wind && k!=Kind::Ahead && k!=Kind::Rain;}
    // Shortest stop in seconds and how much longer it may be.
    struct Wait { int least,more; };
    static Wait wait(Kind k){
        switch(k){
        case Kind::Quake:return {90,60};
        case Kind::Injury:return {100,50};
        case Kind::Gale:return {80,50};
        case Kind::Lightning:case Kind::Button:case Kind::Dash:case Kind::Stones:
        case Kind::Vehicle:case Kind::Gates:return {60,50};
        default:return stops(k)?Wait{60,50}:Wait{0,1}; // 60 s holds the whole talk
        }
    }
    static Kind draw(uint64_t u,Sky sky){
        // In a storm two of three incidents come from the weather.
        std::vector<Kind> from;
        if((u>>8)%3){
            if(sky.wind)from.insert(from.end(),{Kind::Wind,Kind::Gale});
            if(sky.rain)from.push_back(Kind::Rain);
            if(sky.thunder)from.push_back(Kind::Lightning);
            if(!from.empty())return from[size_t((u>>20)%from.size())];
        }
        for(int k=0;k<int(Kind::Count);++k)
            if(Kind(k)!=Kind::Gale && Kind(k)!=Kind::Rain && Kind(k)!=Kind::Lightning)from.push_back(Kind(k));
        return from[size_t(u%from.size())];
    }
    // Between stations only, clear of the last platform and with room to stop
    // and recover before the next. Short legs are run slower and need less.
    static double clearOut(double leg){return std::clamp(.3*leg,250.,900.);}
    static double clearIn(double leg){return std::clamp(.55*leg,480.,2400.);}
    static std::vector<Event> plan(uint64_t seed,const std::vector<double>& stationM,Rate rate,Sky sky={},double fork=0.){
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
            const double leg=stationM[i]-stationM[i-1],a=std::max(stationM[i-1]+clearOut(leg),last+gap),b=stationM[i]-clearIn(leg);
            const auto place=roll(),chance=roll(),kind=roll(),longer=roll();
            if(b-a<130. || chance%100>=(rate==Rate::Some?45u:75u))continue;
            Event e{draw(kind,sky),std::floor(a+(b-a)*double(place%1000)/1000.),0,25.,400.};
            // Ahead of a junction with a second way on, that choice comes up often.
            if(e.at<fork && (kind>>16)%2)e.kind=Kind::Injury;
            const double room=stationM[i]-500.-e.at;
            switch(e.kind){
            case Kind::Quake:e.cautionKmh=15.;e.cautionM=700.;break;
            case Kind::Wind:case Kind::Rain:e.cautionKmh=45.;e.cautionM=2600.;break;
            case Kind::Ahead:e.cautionKmh=70.;e.cautionM=1500.;break; // then 45 and 25, see step()
            default:break;
            }
            e.holdS=wait(e.kind).least+int(longer%uint64_t(wait(e.kind).more));
            e.roomM=std::max(300.,room-900.);
            e.cautionM=std::min(e.cautionM,e.roomM);
            out.push_back(e);last=e.at;
        }
        return out;
    }
    // These services stay on grade-separated corridors. A crossing alarm
    // there would point to a road the player cannot see. Preserve the seed,
    // stopping order and choice window when substituting an equipment check.
    static Kind along(std::string_view id,Kind k){
        if(k!=Kind::Crossing && k!=Kind::Dash)return k;
        for(const auto prefix:{"svc_b3_tz_","svc_b3_ty_","svc_b3_z4_","svc_b3_z5_"})
            if(id.rfind(prefix,0)==0)return Kind::Vehicle;
        return k;
    }
    void reset(const sim::Simulation& run,uint64_t variation,Rate rate,Sky sky={}){
        std::vector<double> stops;
        const auto& path=run.resolvedPath();
        double fork=0.;
        for(const auto& call:run.service().calls){
            stops.push_back(path.cumulativeM[size_t(call.vertex)]);
            if(call.nodeId==Fork)fork=stops.back();
        }
        events=plan(run.service().seed^(variation*0x100000001b3ull),stops,rate,sky,fork);
        for(auto& event:events)event.kind=along(run.service().id,event.kind);
        rail::PlatformSites sites;
        sites.reset(path);
        for(auto& event:events)if(event.kind==Kind::Gates){
            const auto nextStop=std::upper_bound(stops.begin(),stops.end(),event.at);
            const auto ahead=[&](rail::GateSite site){
                return site.kind && site.mark>event.at && nextStop!=stops.end() && site.mark<=*nextStop;
            };
            const auto idx=size_t(nextStop-stops.begin());
            const bool localGates=idx<run.service().calls.size() && run.service().calls[idx].nodeId.rfind("ng_",0)==0;
            if(!localGates && !ahead(sites.shin) && !ahead(sites.second) && !ahead(sites.airport))
                event.kind=Kind::Vehicle;
        }
        next=0;stage_=Stage::Clear;menu.clear();changeTo.clear();
        const auto& s=run.currentSnapshot();
        while(next<events.size() && events[next].at<s.pathM)++next;
        // A save made during an incident resumes in the matching stage.
        // Behind another train the first step may equal the line's own limit.
        const bool closing=next && events[next-1].kind==Kind::Ahead && s.pathM<events[next-1].at+events[next-1].cautionM;
        if(next && s.mode==sim::SignalMode::Atc && s.commandMps && s.limitMps && (closing || *s.commandMps<*s.limitMps-.01)){
            --next;since=s.tick;
            stage_=*s.commandMps<=0.?Stage::Order:Stage::Caution;
            until=closing?events[next].at+events[next].cautionM:s.pathM+.5*events[next].cautionM;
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
            if(s.speedMps<=.05){stage_=Stage::Hold;since=s.tick;offer(run.state());}
            return;
        case Stage::Hold:
            if(s.tick>=since+uint64_t(e.holdS)*60u)caution(run,e,s.pathM);
            return;
        case Stage::Caution:
            // The normal limit returns before the braking curve of a stop.
            if(s.pathM>=until || s.phase!=sim::RunPhase::Running)finish(run);
            else if(e.kind==Kind::Ahead)step(run,e,s);
            return;
        }
    }
    // What the driver and the dispatcher agree on while the train stands.
    // Nobody has to answer: the first row applies when the wait is over.
    struct Option {
        enum class Act { Wait, Slow, End, Change };
        Act act;int call=-1;std::string place;
    };
    static constexpr const char* Fork="sk_hazawa";
    static constexpr const char* Beyond="sk_shinyokohama";
    const std::vector<Option>& options()const{return menu;}
    bool choosing()const{return stage_==Stage::Hold && menu.size()>1;}
    int cursor=0;
    void move(int step){if(choosing())cursor=(cursor+step+int(menu.size()))%int(menu.size());}
    // False when the order could not be carried out. The menu then stays.
    bool decide(RunSession& run,int row){
        if(!choosing() || row<0 || row>=int(menu.size()))return false;
        const auto o=menu[size_t(row)];
        auto& e=events[next];
        const int waited=int((run.state().currentSnapshot().tick-since)/60);
        if(o.act==Option::Act::End || o.act==Option::Act::Change){
            if(!run.curtail(o.call))return false;
            // The stations before the closed section can still be reached.
            if(e.kind==Kind::Injury)e.holdS=std::min(e.holdS,waited+25);
            if(o.act==Option::Act::Change)changeTo=o.place;
        }
        if(o.act==Option::Act::Slow){
            e.holdS=std::max(waited+8,e.holdS/2);
            e.cautionM=std::min(e.cautionM*3.,e.roomM);
        }
        chosen=o;menu.clear();++taken;
        return true;
    }
    // Set after an agreed change of train, until the new run begins.
    const std::string& change()const{return changeTo;}
    Stage stage()const{return stage_;}
    const Option& agreed()const{return chosen;}
    int agreements()const{return taken;}
    bool active()const{return stage_!=Stage::Clear;}
    const Event* event()const{return next<events.size()?&events[next]:nullptr;}
    int remaining(uint64_t tick)const{
        return stage_==Stage::Hold?std::max(0,events[next].holdS-int((tick-since)/60)):0;
    }
    // The same wait without rounding, for a bar that runs down.
    double left(uint64_t tick)const{
        return stage_==Stage::Hold?std::max(0.,double(events[next].holdS)-double(tick-since)/60.):0.;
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
    static bool major(const std::string& name){
        static constexpr const char* Names[]={
            "東京","品川","川崎","横浜","戸塚","大船","藤沢","平塚","国府津","小田原","熱海","沼津","富士","静岡","掛川","浜松",
            "豊橋","岡崎","名古屋","岐阜","大垣","米原","草津","京都","高槻","大阪","尼崎","芦屋","神戸","西明石","加古川","姫路",
            "相生","岡山","倉敷","福山","糸崎","三原","広島","岩国","徳山","新山口","千葉","津田沼","錦糸町","新橋","武蔵小杉","逗子",
            "磯子","桜木町","東神奈川","新横浜","御殿場","茶屋町","早島","児島","上野","大宮","熊谷","高崎","横川","軽井沢","小諸","上田",
            "長野","妙高高原","新井","直江津","我孫子","成田","二俣川","大和","日吉","自由が丘","渋谷","新宿","池袋","和光市","川越","森林公園",
            "八王子","橋本","茅ケ崎","鶴見","浜川崎","堅田","近江今津","近江塩津","王寺","天王寺","JR難波","勝川","枇杷島",
            "赤羽","田端","秋葉原","田町","大崎","五反田","巣鴨","町田","中山","御茶ノ水","四ツ谷","中野","三鷹","立川","高尾","大月","塩山","甲府",
            "小淵沢","茅野","上諏訪","岡谷","塩尻","松本","聖高原","篠ノ井","千種","高蔵寺","多治見","瑞浪","中津川","南木曽","木曽福島","青梅","御嶽",
            "奥多摩","拝島","西船橋","幕張","東陽町","葛西","妙典","八千代緑が丘","東葉勝田台","尻手","近江長岡","関ケ原"};
        for(const char* n:Names)if(name==n)return true;
        return false;
    }
    void offer(const sim::Simulation& run){
        menu.clear();cursor=0;
        const auto& calls=run.service().calls;
        const int last=int(calls.size())-1,first=int(run.currentSnapshot().callIndex)+1;
        const auto name=[&](int i){
            const auto it=run.nodeNames().find(calls[size_t(i)].nodeId);
            return it==run.nodeNames().end()?calls[size_t(i)].nodeId:it->second;
        };
        using Act=Option::Act;
        const auto k=events[next].kind;
        menu.push_back({Act::Wait});
        if(k==Kind::Crossing || k==Kind::Animal || k==Kind::Signal || k==Kind::Button || k==Kind::Dash)menu.push_back({Act::Slow});
        int fork=-1,beyond=-1;
        for(int i=first;i<=last;++i){
            if(calls[size_t(i)].nodeId==Fork)fork=i;
            if(calls[size_t(i)].nodeId==Beyond)beyond=i;
        }
        const auto end=[&](int i){if(i<last && menu.size()<4)menu.push_back({Act::End,i,name(i)});};
        if(fork>=0){
            end(fork);
            if(beyond>=0)end(beyond);
            // The train itself cannot run onto the other company's line.
            else if(fork<last)menu.push_back({Act::Change,fork,Beyond});
            return;
        }
        end(first);
        for(int i=first+1;i<last;++i)if(major(name(i))){end(i);break;}
    }
    // Closing up on the train in front: reduced, caution, then restricted.
    static double aheadKmh(double left,double whole){return left>whole*2./3.?70.:left>whole/3.?45.:25.;}
    void step(RunSession& run,const Event& e,const sim::Snapshot& s){
        double v=aheadKmh(until-s.pathM,e.cautionM)/3.6;
        if(s.limitMps)v=std::min(v,*s.limitMps);
        if(!s.commandMps || std::abs(*s.commandMps-v)>.01)run.signal(sim::SignalMode::Atc,v);
    }
    void caution(RunSession& run,const Event& e,double here){
        menu.clear();stage_=Stage::Caution;until=here+e.cautionM;
        const auto& s=run.state().currentSnapshot();
        const double v=e.cautionKmh/3.6;
        run.signal(sim::SignalMode::Atc,s.limitMps?std::min(v,*s.limitMps):v);
    }
    void finish(RunSession& run){
        run.signal(sim::SignalMode::Normal,std::nullopt);
        stage_=Stage::Clear;++next;menu.clear();chosen={Option::Act::Wait};
    }
    std::vector<Event> events;
    size_t next=0;
    Stage stage_=Stage::Clear;
    uint64_t since=0;
    double until=0.;
    std::vector<Option> menu;
    Option chosen{Option::Act::Wait};
    std::string changeTo;
    int taken=0;
};
} // namespace ot::game
