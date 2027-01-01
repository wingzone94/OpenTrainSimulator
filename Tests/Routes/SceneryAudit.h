#pragma once
#include "Alignment.h"
#include "WaysideJoin.h"
#include <iostream>
#include <cmath>
#include <string_view>

// One row per service. Survey the candidate geometry before UE visibility,
// station overrides and culling. This is deliberately not a screenshot test.
namespace ot::test {
inline bool scenery(std::string_view path,std::string_view service,const rail::Alignment& line,double length){
    namespace ws=rail::wayside;
    const auto& track=line.Branch;
    int samples=0,branch=0,wall=0,open=0,joins=0,steps=0,water=0;
    double maxRise=0.,maxDeck=0.,maxGap=0.,peak=0.;
    double z=line.height(line.location(0.));
    const auto* land=track.info?&rail::cover(track.info->key):nullptr;
    for(double x=0.;x<length;x+=25.){
        const double y=std::min(x+25.,length),m=line.location((x+y)*.5);
        const double h=line.height(line.location(y));
        if(!std::isfinite(z) || !std::isfinite(h))return false;
        if(std::abs(h-z)>maxRise){maxRise=std::abs(h-z);peak=x;}
        z=h;++samples;
        if(!track.at(m) || !land || y-x<25.)continue;
        ++branch;
        const double u=track.local(m);
        if(land->wet(u))++water;
        const bool raised=land->raised(u)||land->deck(u);
        for(int side:{-1,1}){
            const bool right=side>0;
            if(raised && (land->raised(u+25.)||land->deck(u+25.))){
                const double here=track.deckEdge(m,right),next=track.deckEdge(m+25.,right);
                const auto a=ws::rim(here,track.deckEdge(m-12.5,right),track.deckEdge(m+12.5,right));
                const auto b=ws::rim(next,track.deckEdge(m+12.5,right),track.deckEdge(m+37.5,right));
                if(!std::isfinite(a.b+b.a))return false;
                if(std::abs(here-next)>.01)++wall;
                if(std::abs(a.b-b.a)>.01){++open;maxGap=std::max(maxGap,std::abs(a.b-b.a));}
            }
            float first=0.f,last=0.f;
            if(!rail::besideDeck(track.info->key,u,side,first) ||
               !rail::besideDeck(track.info->key,u+25.,side,last))continue;
            ++joins;
            if(land->raised(u)!=land->raised(u+25.))++steps;
            const double edge=track.edge(m+12.5,right);
            const double tail=ws::deckY(track.info->key,u+12.5,side,first,edge);
            const double head=ws::deckY(track.info->key,u+12.5,side,last,edge);
            if(!std::isfinite(tail+head)||std::abs(tail-head)>.001 || side*(tail-edge)<5.999)return false;
            const double rise=std::abs(ws::deckZ(*land,u+12.5)-ws::deckZ(*land,u-12.5));
            if(!std::isfinite(rise)||rise>.735)return false;
            maxDeck=std::max(maxDeck,rise);
        }
    }
    std::cout<<path<<'\t'<<service<<'\t'<<samples<<'\t'<<branch<<'\t'<<water<<'\t'<<maxRise<<'\t'<<peak<<'\t'
        <<wall<<'\t'<<open<<'\t'<<maxGap<<'\t'<<joins<<'\t'<<steps<<'\t'<<maxDeck<<'\n';
    return samples>0 && open==0;
}
}
