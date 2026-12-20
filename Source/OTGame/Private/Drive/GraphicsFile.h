#pragma once
#include "GraphicsSettings.h"
#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>

namespace ot::settings {
inline constexpr int CurrentVersion=2;
inline bool temporalPair(const FOTGraphicsSettings& g) {
    if(g.Preset!=EOTQualityPreset::High && g.Preset!=EOTQualityPreset::Ultra)return false;
    return g.AntiAliasing==2 && g.ScreenPercentage==80 &&
        g.Resolution==OTQualityModes[OTQualityIndex(g.Preset)].Resolution;
}
struct Record {
    FOTGraphicsSettings graphics;
    int hud=0,version=CurrentVersion,mapStyle=0;
    std::string encode() const {
        const auto& g=graphics;
        std::string s;
        auto line=[&s](const char* k,int v) {
            s+=k;s+='=';s+=std::to_string(v);s+='\n';
        };
        line("target_version",CurrentVersion);
        line("preset",int(g.Preset));line("view_tiles",g.ViewDistanceTiles);
        line("shadows",g.Shadows);line("aa",g.AntiAliasing);
        line("texture",g.TextureQuality);line("screen_pct",g.ScreenPercentage);
        line("temporal_upsampling",g.TemporalUpsampling && temporalPair(g));
        line("rain",g.RainDrops);line("foliage",g.Foliage);
        line("vsync",g.VSync);line("max_fps",g.MaxFps);
        line("resolution",g.Resolution);line("reflection",g.Reflections);
        line("hud",hud==1);
        line("cab_map",std::clamp(mapStyle,0,2));
        return s;
    }
    // Unknown future versions and broken values must leave the current
    // session intact. The old unversioned format defaulted to unlimited.
    bool load(std::string_view text) {
        if(text.size()>16384)return false;
        if(text.substr(0,3)=="\xef\xbb\xbf")text.remove_prefix(3);
        int ver=0,preset=0;
        bool hasPreset=false,hasSize=false,hasCap=false;
        auto parse=[&](auto consume) {
            auto remaining=text;
            while(!remaining.empty()) {
                auto length=remaining.find('\n');
                auto item=remaining.substr(0,length);
                remaining.remove_prefix(length==remaining.npos?remaining.size():length+1);
                if(!item.empty() && item.back()=='\r')item.remove_suffix(1);
                if(item.empty() || item.front()=='#')continue;
                auto separator=item.find('=');
                if(!separator || separator==item.npos || separator+1==item.size())return false;
                const auto k=item.substr(0,separator),value=item.substr(separator+1);
                int v=0;
                for(char c:value) {
                    if(c<'0' || c>'9' || v>1000000)return false;
                    v=v*10+(c-'0');
                }
                consume(k,v);
            }
            return true;
        };
        if(!parse([&](auto k,int v){
            if(k=="target_version")ver=v;
            if(k=="preset"){preset=v;hasPreset=true;}
        }) || !hasPreset || preset>3 || ver>CurrentVersion)return false;
        auto g=FOTGraphicsSettings::FromPreset(EOTQualityPreset(preset));
        int h=0,style=0;
        if(!parse([&](auto k,int v) {
            if(k=="view_tiles")g.ViewDistanceTiles=std::clamp(v,2,4);
            if(k=="shadows")g.Shadows=v!=0;
            if(k=="aa")g.AntiAliasing=std::min(2,v);
            if(k=="texture")g.TextureQuality=std::min(3,v);
            if(k=="screen_pct")g.ScreenPercentage=std::clamp(v,50,100);
            if(k=="temporal_upsampling")g.TemporalUpsampling=ver>=2 && v==1;
            if(k=="rain")g.RainDrops=v!=0;
            if(k=="foliage")g.Foliage=std::min(v,2);
            if(k=="vsync")g.VSync=v!=0;
            if(k=="hud")h=v==1;
            if(k=="cab_map")style=v<=2?v:0;
            if(k=="resolution"){g.Resolution=std::min(v,4);hasSize=true;}
            if(k=="reflection")g.Reflections=std::min(v,2);
            if(k=="max_fps"){g.MaxFps=std::min(v,240);hasCap=true;}
        }))return false;
        if(!ver)g.UpgradeLegacyTargets(hasSize,hasCap);
        if(g.Preset==EOTQualityPreset::Medium)g.Preset=EOTQualityPreset::Low;
        g.TemporalUpsampling=g.TemporalUpsampling && temporalPair(g);
        graphics=g;hud=h;version=ver;mapStyle=style;
        return true;
    }
};
}
