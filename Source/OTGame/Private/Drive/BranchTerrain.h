#pragma once
#include "BranchTrack.h"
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
    double heading(double m)const{return .001*(interp(m,&SectionMark::angle)-(profile?profile->samples[0].angle:0));}
    double relief(double m,double y)const{
        return .1*interp(m,y<0.?&SectionMark::left:&SectionMark::right);
    }
    double level(double m)const{
        if(!at(m))return 0.;
        if(kind()==BranchRoute::Airport)m=std::min(m,97800.);
        return .001*(interp(m,&SectionMark::level)-(profile?profile->samples[0].level:0));
    }
    template<class Fn> void tunnels(Fn visit)const {
        if(!info)return;
        if(game::expansion::shonanTrialRoute(kind())){
            for(const auto& bore:shonan_scene::landscape(kind()).tunnels)visit(bore);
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
