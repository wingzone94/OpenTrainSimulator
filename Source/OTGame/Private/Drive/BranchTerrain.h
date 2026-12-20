#pragma once
#include "BranchTrack.h"
#include "RegionalBores.h"

namespace ot::rail {
struct SectionMark {int angle,level,left,right;}; // millidegrees, mm, two decimetre reliefs
struct TrackProfile {const char* key;const SectionMark* samples;int size;};
#include "BranchGeography.inl"
#include "BranchTunnels.inl"
struct BranchTerrain:BranchTrack {
    const TrackProfile* profile=nullptr;
    void load(const data::ResolvedPath& path){
        reset(path);profile=nullptr;
        if(info)for(const auto& p:Profiles)if(std::string_view(p.key)==info->key)profile=&p;
    }
    double interp(double m,int SectionMark::*field)const{
        if(!profile)return 0.;
        const double sample=std::clamp(local(m)/25.,0.,double(profile->size-1));
        const int i=std::min(profile->size-2,int(sample));
        const double t=sample-i;
        const double x=profile->samples[i].*field,y=profile->samples[i+1].*field;
        return x+(y-x)*t;
    }
    double heading(double m)const{return .001*interp(m,&SectionMark::angle);}
    double relief(double m,double y)const{
        return .1*interp(m,y<0.?&SectionMark::left:&SectionMark::right);
    }
    double level(double m)const{
        if(!at(m))return 0.;
        if(kind()==BranchRoute::Airport)m=std::min(m,97800.);
        return .001*interp(m,&SectionMark::level);
    }
    template<class Fn> void tunnels(Fn visit)const {
        if(!info)return;
        for(const auto& section:BranchTunnels)if(section.route==kind()){
            const double s=info->offset();
            visit(RegionBore{s+section.start,s+section.end,section.name});
        }
    }
};
} // namespace ot::rail
