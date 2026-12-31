#pragma once
#include "Data/OTDataTypes.h"
#include "Sobu.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace ot::rail {
// Metres on the increasing geographic axis. The southbound stop is 245 m
// behind the reference mark and the same physical platforms serve both cabs.
struct SurfaceStation {
    enum Kind { None, Totsuka, Yokohama, ShinKawasaki, Kinshicho, Ichikawa,
                Funabashi, Tsudanuma, Inage, Chiba };
    Kind kind=None;
    double mark=0.;
    const char* inheritedName=nullptr;
    static Kind match(std::string_view id){
        if(id=="totsuka")return Totsuka;
        if(id=="yokohama")return Yokohama;
        if(id=="shin_kawasaki")return ShinKawasaki;
        if(id=="kinshicho")return Kinshicho;
        if(id=="ichikawa")return Ichikawa;
        if(id=="funabashi")return Funabashi;
        if(id=="tsudanuma")return Tsudanuma;
        if(id=="inage")return Inage;
        if(id=="chiba")return Chiba;
        return None;
    }
    bool platform(double m)const{return kind && m>=mark-300. && m<=mark+20.;}
    // Rapid platforms serve fifteen cars, the parallel Sobu locals ten.
    int islands()const{
        switch(kind){
        case ShinKawasaki:return 1;
        case Tsudanuma:return 3;
        case Yokohama:return 4;
        case Chiba:return 5;
        case None:return 0;
        default:return 2;
        }
    }
    double slab(int n)const{
        if(kind==Chiba && n>=2)return -8.84-13.68*(n-2);
        if(kind==Ichikawa && n==1)return 22.52;
        return 4.84+13.68*n;
    }
    int panels(int n)const{
        return n>0 && ((kind==Tsudanuma && n==2) ||
            (n==1 && (kind==Kinshicho || kind==Ichikawa || kind==Funabashi ||
                       kind==Inage || kind==Chiba)))?11:16;
    }
    bool right(bool down)const{return !(down && kind==Tsudanuma);}
    double activeSlab(bool down)const{return slab(down && (kind==Tsudanuma || kind==Totsuka)?1:0);}
    double from()const{return mark-(kind==Totsuka?1040.:600.);}
    double to()const{return mark+(kind==Totsuka?790.:320.);}
    // On the compressed alignment the two central Tokaido tracks pass
    // under the outer Yokosuka road. Keep clear of both contact wires.
    double flyover(double m)const{
        if(kind!=Totsuka)return 0.;
        const double d=m-mark;
        const double t=std::clamp(d<0.?std::min((d+1040.)/300.,(-320.-d)/287.):
            std::min((d-40.)/249.,(790.-d)/430.),0.,1.);
        if(t<.12)return 8.8*t*t/(.24*.88);
        if(t>.88)return 8.8*(1.-(1.-t)*(1.-t)/(.24*.88));
        return 8.8*(t-.06)/.88;
    }
    double weight(double m)const{
        if(!kind)return 0.;
        const double d=m-mark;
        const double t=std::clamp(kind==Totsuka?std::min((d+860.)/370.,(450.-d)/252.):
                                std::min(600.+d,320.-d)/280.,0.,1.);
        return t*t*(3.-2.*t);
    }
    // At Totsuka the two Yokosuka roads use the outer faces of the islands.
    double track(double m,double y)const{
        const double f=weight(m);
        if(f==0. || y==0.)return y;
        double target=y;
        if(y==4.)target=kind==Totsuka?23.36:kind==Tsudanuma?13.68:9.68;
        else if(y==10.5 || y==14.5){
            if(kind==Totsuka)target=y==10.5?9.68:13.68;
            else if(kind==Tsudanuma)target=y==10.5?23.36:37.04;
            else if(kind==ShinKawasaki)target=y+5.68;
            else target=(y==10.5?13.68:23.36)+(kind==Ichikawa?4.:0.);
        }else if(y>=18.){
            if(kind==Yokohama)target=y+36.36;
            if(kind==ShinKawasaki)target=y+5.68;
        }
        return y+f*(target-y);
    }
    int extra()const{
        return kind==Chiba?6:kind==Yokohama?4:(kind==Ichikawa || kind==Tsudanuma)?2:0;
    }
    double turnout(double m,int n)const{
        // Successive points in the fan branch every 24 m. Do not draw
        // another rail or wire along an already shared length.
        if(kind!=Chiba && kind!=Yokohama)return weight(m);
        const double inset=24.*n;
        const double t=std::clamp((std::min(m-from(),to()-m)-inset)/(280.-inset),0.,1.);
        return t*t*(3.-2.*t);
    }
    double siding(double m,int n)const{
        const double f=weight(m);
        if(kind==Ichikawa)return n?track(m,4.)+4.*f:-4.*f;
        if(kind==Tsudanuma)return n?track(m,10.5)+4.*f:9.68*f;
        double width=0.;
        for(int i=0;i<=n;++i)width+=(i%2?9.68:4.)*turnout(m,i);
        return kind==Chiba?-width:track(m,14.5)+width;
    }
    double outer(double m,bool positive)const{
        const double last=kind==Yokohama?22.6:kind==ShinKawasaki?31.:14.5;
        double edge=positive?std::max(track(m,last),track(m,4.)):0.;
        for(int i=0;i<extra();++i){
            const double y=siding(m,i);
            edge=positive?std::max(edge,y):std::min(edge,y);
        }
        return edge;
    }
};

struct SurfaceStations {
    SurfaceStation sites[9]{};
    int count=0;
    void reset(const data::ResolvedPath& path,double end){
        count=0;
        for(size_t i=0;i<path.vertexNodeIds.size() && i<path.cumulativeM.size();++i){
            const auto kind=SurfaceStation::match(path.vertexNodeIds[i]);
            if(kind && path.cumulativeM[i]<end && count<9)sites[count++]={kind,path.cumulativeM[i]};
        }
        // Older through diagrams skip the Ichikawa and Inage vertices.
        // Keep their platforms at the same offsets as on the divided legs.
        for(size_t i=0;i<path.edgeIds.size() && i+1<path.cumulativeM.size();++i){
            const auto& edge=path.edgeIds[i];
            if(edge!="e_12" && edge!="e_14")continue;
            for(const auto& leg:game::SobuRapid){
                if(edge!=leg.source)continue;
                const auto kind=SurfaceStation::match(leg.station);
                const double m=path.cumulativeM[i]+leg.offset+leg.length;
                if(kind && m<path.cumulativeM[i+1] && m<end && !at(m) && count<9)
                    sites[count++]={kind,m,leg.name};
            }
        }
    }
    const SurfaceStation* at(double m,double margin=0.)const{
        for(int i=0;i<count;++i)
            if(m>=sites[i].from()-margin && m<=sites[i].to()+margin)return &sites[i];
        return nullptr;
    }
    double flyover(double m)const{
        const auto* s=at(m);
        return s?s->flyover(m):0.;
    }
    double track(double m,double y)const{
        const auto* s=at(m);
        return s?s->track(m,y):y;
    }
};
} // namespace ot::rail
