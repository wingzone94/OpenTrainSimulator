#pragma once
#include "TrainWeather.h"
#include <string>
#include <string_view>

// The game picks the weather. Once one section, from a stop to the next stop,
// has been driven, the player may choose any of them.
namespace ot::weather {
struct License {
    uint32_t owned=0;
    static constexpr uint32_t bit(EOTWeather w){return 1u<<unsigned(int(w));}
    static constexpr License all(){return {(1u<<Count)-1u};}
    bool has(EOTWeather w)const{return (owned&bit(w))!=0;}
    // True the first time only.
    bool unlock(){const bool fresh=owned!=all().owned;owned=all().owned;return fresh;}
    int count()const{int n=0;for(const auto& p:Choices)n+=has(p.kind);return n;}
    // The keys are written out, so a later order of the list does not matter.
    std::string encode()const {
        std::string out="OpenTrain weather 1\n";
        for(const auto& p:Choices)if(has(p.kind)){out+=p.key;out+='\n';}
        return out;
    }
    bool load(std::string_view text) {
        const auto line=[&]()->std::string_view {
            const size_t end=text.find('\n');auto part=text.substr(0,end);
            text=end==std::string_view::npos?std::string_view():text.substr(end+1);
            if(!part.empty() && part.back()=='\r')part.remove_suffix(1);
            return part;
        };
        if(line()!="OpenTrain weather 1")return false;
        uint32_t found=0;
        while(!text.empty()) {
            const auto key=line();
            for(const auto& p:Choices)if(key==p.key)found|=bit(p.kind);
        }
        owned=found;
        return true;
    }
};
// How often each one comes, in the order of Choices.
inline EOTWeather draw(double u) {
    constexpr int often[]={28,20,6,7,6,14,6,3,6,4};
    static_assert(int(std::size(often))==Count,"one weight for each weather");
    int all=0;
    for(int i=0;i<Count;++i)all+=often[i];
    double at=std::clamp(std::isfinite(u)?u:0.,0.,1.)*all;
    for(int i=0;i<Count;++i) {
        at-=often[i];
        if(at<0.)return Choices[i].kind;
    }
    return EOTWeather::Clear;
}
// The next weather the player may use, or the same one if there is no other.
inline EOTWeather nextOwned(EOTWeather w,const License& license) {
    for(int i=1;i<=Count;++i) {
        const auto kind=Choices[(row(w)+i)%Count].kind;
        if(license.has(kind))return kind;
    }
    return w;
}
// Watches one run for a section driven in one weather from stop to stop.
struct Section {
    size_t stops=0;
    uint64_t trip=0,tick=0;
    EOTWeather sky=EOTWeather::Clear;
    bool steady=false,known=false;
    void reset(){known=false;}
    // More than ten seconds between two pictures means that the train was
    // placed there, by the route map or a chosen start. That does not count.
    bool update(uint64_t tripNow,uint64_t tickNow,size_t stopsNow,EOTWeather now) {
        const bool moved=tickNow<tick || tickNow-tick>600;
        tick=tickNow;
        if(!known || tripNow!=trip || moved || stopsNow<stops) {
            known=true;trip=tripNow;stops=stopsNow;sky=now;steady=true;
            return false;
        }
        if(now!=sky)steady=false;
        if(stopsNow==stops)return false;
        const bool done=steady && stopsNow==stops+1;
        stops=stopsNow;sky=now;steady=true;
        return done;
    }
};
} // namespace ot::weather
