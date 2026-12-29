#pragma once
#include "GraphicsSettings.h"
#include "NavTheme.h"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>
#include <string_view>

namespace ot::settings {
inline constexpr int CurrentVersion=3;
inline bool temporalPair(const FOTGraphicsSettings& g) {
    if(g.Preset!=EOTQualityPreset::High && g.Preset!=EOTQualityPreset::Ultra)return false;
    return g.AntiAliasing==2 && g.ScreenPercentage==80 &&
        g.Resolution==OTQualityModes[OTQualityIndex(g.Preset)].Resolution;
}
// Distance is always stored by the simulation in metres. Choose the visible
// unit using the unrounded value so that 999.99 m cannot produce "1 km".
inline std::string remaining(double metres,int unit) {
    if(!std::isfinite(metres))return "--";
    const double m=std::clamp(metres,0.,9999999.);
    const bool km=unit==1 || (unit!=2 && m>=1000.);
    const int whole=m==0.?0:std::max(1,int(m));
    if(!km)return std::to_string(whole)+" m";
    const bool precise=unit==1;
    const int value=precise?whole:10*int(std::lround(m/10.));
    const std::string fraction=std::to_string(1000+value%1000).substr(1,precise?3:2);
    return std::to_string(value/1000)+"."+fraction+" km";
}
struct Record {
    FOTGraphicsSettings graphics;
    int hud=0,version=CurrentVersion,mapStyle=0,distanceUnit=0,announcementMode=0,wheelMode=0,incidents=1;
    nav::Theme navTheme;
    int english=0,hdr=0,hold=1,readLimit=1,radio=1,point=1;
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
        line("distance_unit",std::clamp(distanceUnit,0,2));
        line("announcement_mode",std::clamp(announcementMode,0,3));
        line("master_wheel",wheelMode==1 || wheelMode==2?wheelMode:0);
        line("incidents",std::clamp(incidents,0,2));
        const auto t=navTheme.clean();
        line("nav_theme",t.kind);line("nav_hue",t.hue);line("nav_sat",t.sat);line("nav_val",t.val);
        line("nav_english",english==1);line("hdr_output",hdr==1);
        line("auto_inner",g.AutoInner);line("full_screen",g.FullScreen);line("hold_on_display",hold!=0);line("read_limit",readLimit==1);line("radio_talk",radio!=0);line("point_call",point!=0);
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
        int h=0,style=0,range=0,pa=0,wheel=0,rate=1;
        nav::Theme theme;
        int latin=0,bright=0,wait=1,read=1,talk=1,call=1;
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
            if(k=="distance_unit")range=v<=2?v:0;
            if(k=="incidents")rate=v<=2?v:1;
            if(k=="nav_theme")theme.kind=v;
            if(k=="nav_hue")theme.hue=v;
            if(k=="nav_sat")theme.sat=v;
            if(k=="nav_val")theme.val=v;
            if(k=="nav_english")latin=v==1;
            if(k=="hdr_output")bright=v==1;
            if(k=="auto_inner")g.AutoInner=v!=0;
            if(k=="full_screen")g.FullScreen=v==1;
            if(k=="hold_on_display")wait=v!=0;
            if(k=="read_limit" && ver>=3)read=v==1; // version 3 turns the two calls on once
            if(k=="point_call")call=v!=0;
            if(k=="radio_talk")talk=v!=0;
            if(k=="master_wheel")wheel=v<=2?v:0;
            if(k=="announcement_mode")pa=v<=3?v:0;
            if(k=="resolution"){g.Resolution=std::min(v,4);hasSize=true;}
            if(k=="reflection")g.Reflections=std::min(v,2);
            if(k=="max_fps"){g.MaxFps=std::min(v,240);hasCap=true;}
        }))return false;
        if(!ver)g.UpgradeLegacyTargets(hasSize,hasCap);
        if(g.Preset==EOTQualityPreset::Medium)g.Preset=EOTQualityPreset::Low;
        g.TemporalUpsampling=g.TemporalUpsampling && temporalPair(g);
        graphics=g;hud=h;version=ver;mapStyle=style;distanceUnit=range;announcementMode=pa;wheelMode=wheel;incidents=rate;navTheme=theme.clean();english=latin;hdr=bright;hold=wait;readLimit=read;radio=talk;point=call;
        return true;
    }
};
}
