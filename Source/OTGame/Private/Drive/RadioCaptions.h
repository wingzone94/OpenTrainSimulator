#pragma once
#include "Disruption.h"
#include "RadioTalk.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

// The incident talk as captions, and the countdown to the restart. Both follow
// the simulation clock, so they stand still in a pause.
namespace ot::incident {
// What is left of a stop: a clock that runs down and the share of the bar.
struct Countdown {
    std::string clock;
    float share=0.f;
    bool last=false; // the final ten seconds
};
inline Countdown countdown(double left,double whole) {
    const int s=int(std::ceil(std::max(0.,left)-1.e-6));
    char b[16];std::snprintf(b,sizeof b,"%d:%02d",s/60,s%60);
    return {b,float(whole>0.?std::clamp(left/whole,0.,1.):0.),s<=10};
}
enum class Speaker { Dispatcher, Driver, Conductor, Address };
struct Caption { Speaker who;std::string first,second;double from,to; };
inline const char* speaker(Speaker w) {
    return w==Speaker::Dispatcher?"指令":w==Speaker::Driver?"運転士":w==Speaker::Conductor?"車掌":"車内放送";
}
constexpr int CaptionWide=36; // characters on a line
inline int letters(const std::string& t) {
    return int(std::count_if(t.begin(),t.end(),[](char c){return (static_cast<unsigned char>(c)&0xC0)!=0x80;}));
}
// Lines of at most CaptionWide characters, broken after 、 or 。 where possible.
inline std::vector<std::string> captionLines(const std::string& text) {
    std::vector<std::string> parts(1),out;
    for(size_t i=0;i<text.size();) {
        size_t n=1;while(i+n<text.size() && (static_cast<unsigned char>(text[i+n])&0xC0)==0x80)++n;
        const std::string c=text.substr(i,n);
        parts.back()+=c;i+=n;
        if(c=="、" || c=="。" || letters(parts.back())>=CaptionWide)parts.emplace_back();
    }
    for(const auto& p:parts) {
        if(p.empty())continue;
        if(out.empty() || letters(out.back())+letters(p)>CaptionWide)out.push_back(p);
        else out.back()+=p;
    }
    return out;
}
class Captions {
public:
    const Caption* at(double now)const {
        for(const auto& c:list)if(now>=c.from && now<c.to)return &c;
        return nullptr;
    }
    // Once per frame, after the incidents have been updated.
    void update(uint64_t generation,const game::Disruption& d,uint64_t tick,const std::string& nextStop) {
        using Seen=audio::RadioDirector::Seen;
        const double now=double(tick)/60.;
        if(generation!=session || now+1.<clock) {session=generation;list.clear();answered=d.agreements();}
        clock=now;
        const auto* e=d.event();
        const auto clips=director.step(generation,Seen(int(d.stage())),e?int(e->kind):0,e?e->holdS:0,d.remaining(tick),nextStop);
        if(d.agreements()!=answered) {
            answered=d.agreements();
            // The dispatcher takes up the choice at once.
            list.clear();
            add(Speaker::Dispatcher,reply(d.agreed()),now,0.);
            add(Speaker::Driver,"了解しました。",now,0.);
        }
        if(clips.empty())return;
        // A new exchange lets the present caption finish and drops the rest.
        list.erase(std::remove_if(list.begin(),list.end(),[&](const Caption& c){return c.from>now || c.to<=now;}),list.end());
        for(const auto& clip:clips) {
            const std::string name=clip.substr(6),where="D_Where_";
            const Speaker who=name[0]=='C'?Speaker::Dispatcher:name[0]=='D'?Speaker::Driver:name[0]=='T'?Speaker::Conductor:Speaker::Address;
            if(name.rfind(where,0)==0) {add(who,"ただいま、"+name.substr(where.size())+"駅の手前です。",now,0.);continue;}
            for(const auto& t:audio::radioTexts)if(name==t.clip)add(who,t.text,now,length(name));
        }
    }
    static std::string reply(const game::Disruption::Option& o) {
        using Act=game::Disruption::Option::Act;
        switch(o.act) {
        case Act::Wait:return "了解しました。安全の確認が取れるまで、そのままお待ちください。どうぞ。";
        case Act::Slow:return "了解しました。確認でき次第、徐行で先へ進んでください。どうぞ。";
        case Act::Change:return "了解しました。羽沢横浜国大で、東急線直通の列車に乗り換えてください。どうぞ。";
        case Act::End:return "了解しました。この列車は、"+o.place+"で運転を打ち切ります。どうぞ。";
        }
        return {};
    }
private:
    static double length(const std::string& name) {
        for(const auto& row:audio::radioRows)for(int i=0;i<row.count;++i)
            if(name==row.lines[i].clip)return row.lines[i].seconds;
        return 0.;
    }
    // Two lines at a time; the pages share the time by their length.
    void add(Speaker who,const std::string& text,double now,double seconds) {
        const int all=std::max(1,letters(text));
        if(seconds<=0.)seconds=.45+all/7.6;
        double from=list.empty()?now:std::max(now,list.back().to+audio::radioGap);
        const auto lines=captionLines(text);
        for(size_t i=0;i<lines.size();i+=2) {
            const std::string second=i+1<lines.size()?lines[i+1]:std::string();
            const double to=from+seconds*double(letters(lines[i])+letters(second))/all;
            list.push_back({who,lines[i],second,from,to});from=to;
        }
    }
    std::vector<Caption> list;
    audio::RadioDirector director;
    uint64_t session=~uint64_t(0);
    int answered=0;
    double clock=0.;
};
} // namespace ot::incident
