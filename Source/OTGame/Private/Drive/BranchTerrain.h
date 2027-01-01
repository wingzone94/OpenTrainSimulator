#pragma once
#include "BranchTrack.h"
#include "BranchLand.h"
#include "RegionalBores.h"
#include <array>
#include <vector>

namespace ot::rail {
struct SectionMark {int angle,level,left,right;}; // millidegrees, mm, two decimetre reliefs
struct TrackProfile {const char* key;const SectionMark* samples;int size;};
#include "BranchGeography.inl"
#include "ShinetsuGeography.inl"
#include "SotokyuGeography.inl"
#include "TokaidoGeography.inl"
#include "LocalGeography.inl"
#include "KoseiGeography.inl"
#include "JohokuGeography.inl"
#include "FujisawaGeography.inl"
#include "CityGeography.inl"
#include "PilotGeography.inl"
inline constexpr TrackProfile PilotProfiles[]={
#include "PilotProfiles.inl"
};
static_assert(int(std::size(CityPaths))==game::expansion::cityIndex(BranchRoute::TokyoOtsuki),"one surveyed path for each city corridor");
// The survey of one city corridor. A run against its chain reads it backwards:
// bends and heights stay as they are, the two sides change places.
inline TrackProfile cityProfile(BranchRoute route){
    const int i=game::expansion::cityIndex(route);
    const auto& part=game::expansion::CityParts[i];
    if(game::expansion::through(route)){
        static const auto Joined=[]{
            std::array<std::vector<SectionMark>,std::size(game::expansion::CityParts)> out;
            for(const auto& s:game::expansion::ThroughSegments){
                auto& dst=out[game::expansion::cityIndex(s.route)];
                const auto src=cityProfile(s.source);
                const int step=s.end>s.start?1:-1;
                const auto origin=src.samples[s.start/25];
                const int angle=dst.empty()?0:dst.back().angle,level=dst.empty()?0:dst.back().level;
                for(int n=s.start/25+(dst.empty()?0:step);;n+=step){
                    auto sample=src.samples[n];
                    if(step<0)std::swap(sample.left,sample.right);
                    sample.angle+=angle-origin.angle;sample.level+=level-origin.level;
                    dst.push_back(sample);
                    if(n==s.end/25)break;
                }
            }
            return out;
        }();
        return {"",Joined[i].data(),int(Joined[i].size())};
    }
    const SectionMark* first=CityPaths[i]+part.metre/25;
    const int size=part.length/25+1;
    if(!part.turned)return {"",first,size};
    static const auto Turned=[]{
        std::array<std::vector<SectionMark>,std::size(game::expansion::CityParts)> out;
        for(size_t k=0;k<out.size();++k){
            const auto& c=game::expansion::CityParts[k];
            if(!c.turned)continue;
            const SectionMark* from=CityPaths[k]+c.metre/25;
            for(int n=c.length/25;n>=0;--n)out[k].push_back({from[n].angle,from[n].level,from[n].right,from[n].left});
        }
        return out;
    }();
    return {"",Turned[size_t(i)].data(),size};
}
#include "BranchTunnels.inl"
inline constexpr TunnelSpan PilotBores[]={
#include "PilotBores.inl"
};
#include "ShonanTerrain.inl"
struct BranchTerrain:BranchTrack {
    const TrackProfile* profile=nullptr;
    TrackProfile slice{};
    BranchTerrain()=default;
    BranchTerrain(const BranchTerrain& other){*this=other;}
    BranchTerrain& operator=(const BranchTerrain& other){
        BranchTrack::operator=(other);slice=other.slice;
        profile=other.profile==&other.slice?&slice:other.profile;
        return *this;
    }
    void load(const data::ResolvedPath& path){
        reset(path);profile=nullptr;
        if(info && game::expansion::shonanTrialRoute(kind())){
            const auto& p=shonan_scene::landscape(kind()).samples;
            slice={info->key,p.data(),int(p.size())};profile=&slice;return;
        }
        if(info)for(const auto& p:PilotProfiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info)for(const auto& p:Profiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info)for(const auto& p:SotokyuProfiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info)for(const auto& p:LocalProfiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info)for(const auto& p:KoseiProfiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info)for(const auto& p:JohokuProfiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info)for(const auto& p:FujisawaProfiles)if(std::string_view(p.key)==info->key)profile=&p;
        if(info && game::expansion::shinetsu(info->route)){
            slice={info->key,path_st+game::expansion::chain(info->route).metre/25,info->length()/25+1};
            profile=&slice;
        }
        if(info && game::expansion::city(info->route)){
            slice=cityProfile(info->route);slice.key=info->key;
            profile=&slice;
        }
        if(info && game::expansion::tokaido(info->route)){
            slice={info->key,path_ts+game::expansion::chain(info->route).metre/25,info->length()/25+1};
            profile=&slice;
        }
    }
    double interp(double m,int SectionMark::*field)const{
        if(!profile)return 0.;
        const double sample=std::clamp(local(m)/25.,0.,double(profile->size-1));
        const int i=std::min(profile->size-2,int(sample));
        const double t=sample-i;
        const double x=profile->samples[i].*field,y=profile->samples[i+1].*field;
        return x+(y-x)*t;
    }
    // Approximate visual profile. Positive distance points away from the platform.
    double fujisawaDistance(double m)const{
        switch(kind()){
        case BranchRoute::ShinjukuSea:return std::abs(m-55400.);
        case BranchRoute::SeaShinjuku:return std::abs(m-4500.);
        case BranchRoute::EnoshimaSea:case BranchRoute::EnoshimaUp:case BranchRoute::FujisawaShinjuku:return m-mark(0);
        case BranchRoute::EnoshimaBack:case BranchRoute::EnoshimaDown:case BranchRoute::ShinjukuFujisawa:return mark(info->count-1)-m;
        default:return 1.e8;
        }
    }
    static double fujiEase(double x){
        x=std::clamp(x,0.,1.);return x*x*(3.-2.*x);
    }
    double heading(double m)const{
        const double h=.001*(interp(m,&SectionMark::angle)-(profile?profile->samples[0].angle:0));
        const double d=fujisawaDistance(m);
        if(d>=1350.)return h;
        const bool sea=kind()==BranchRoute::EnoshimaSea || kind()==BranchRoute::EnoshimaBack ||
            (kind()==BranchRoute::ShinjukuSea && m>55400.) || (kind()==BranchRoute::SeaShinjuku && m<4500.);
        const bool leaving=kind()==BranchRoute::EnoshimaSea || kind()==BranchRoute::EnoshimaUp ||
            kind()==BranchRoute::FujisawaShinjuku || (kind()==BranchRoute::ShinjukuSea && m>55400.) ||
            (kind()==BranchRoute::SeaShinjuku && m>4500.);
        const double ref=m+(leaving?-d:d);
        const double platform=.001*(interp(ref,&SectionMark::angle)-(profile?profile->samples[0].angle:0));
        const double bend=(sea?-46.:32.)*fujiEase((d-(leaving?105.:305.))/310.);
        return h+(platform+bend-h)*(1.-fujiEase((d-740.)/610.));
    }
    double relief(double m,double y)const{
        return .1*interp(m,y<0.?&SectionMark::left:&SectionMark::right);
    }
    double level(double m)const{
        if(!at(m))return 0.;
        if(kind()==BranchRoute::Airport)m=std::min(m,97800.);
        double z=.001*(interp(m,&SectionMark::level)-(profile?profile->samples[0].level:0));
        if(keiyo::viaTokyo(kind())){
            const double x=keiyo::chain(kind(),info->length(),local(m));
            z+=keiyo::correction(kind(),x)-keiyo::correction(kind(),keiyo::chain(kind(),info->length(),0.));
        }
        if(kansai::namba(kind()))
            z+=kansai::correction(kind(),info->length(),local(m))-kansai::correction(kind(),info->length(),0.);
        if(game::expansion::pilot(kind()))return z-toyosuna().ownDrop(m);
        const double d=fujisawaDistance(m);
        const auto terminal=chuoTokyo();
        if(terminal.separate(m)){
            const double datum=.001*(interp(terminal.marker,&SectionMark::level)-(profile?profile->samples[0].level:0));
            return z+(datum+ChuoTokyo::Rise-z)*terminal.fraction(m);
        }
        if(d>=1450.)return z;
        const double ref=kind()==BranchRoute::ShinjukuSea?55400.:kind()==BranchRoute::SeaShinjuku?4500.:
            (kind()==BranchRoute::EnoshimaSea || kind()==BranchRoute::EnoshimaUp || kind()==BranchRoute::FujisawaShinjuku)?mark(0):mark(info->count-1);
        const double deck=.001*(interp(ref,&SectionMark::level)-(profile?profile->samples[0].level:0));
        const double rise=7.2*(1.-fujiEase((d-(m>ref?115.:315.))/480.));
        return z+(deck+rise-z)*(1.-fujiEase((d-830.)/620.));
    }
    template<class Fn> void tunnels(Fn visit)const {
        if(!info)return;
        if(game::expansion::shonanTrialRoute(kind())){
            for(const auto& bore:shonan_scene::landscape(kind()).tunnels)visit(bore);
            return;
        }
        if(game::expansion::pilot(kind())){
            for(const auto& box:PilotBores)if(box.route==kind())
                visit(RegionBore{double(box.start),double(box.end),box.name});
            return;
        }
        for(const auto& section:BranchTunnels)if(section.route==kind()){
            const double s=inherited;
            // Modern terminal stop markers sit at the head of the train.
            // Continue the box beyond the whole platform and the cab view.
            const bool modern=kind()==BranchRoute::ToyokoDown || kind()==BranchRoute::ToyokoUp;
            visit(RegionBore{s+section.start-(modern && section.start==0?400.:0.),
                             s+section.end+(modern && section.end==28300?400.:0.),section.name});
        }
    }
};
} // namespace ot::rail
