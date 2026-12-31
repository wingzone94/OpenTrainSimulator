#pragma once
#include "BranchLines.h"
#include "TozaiEast.h"
#include "ShonanScene.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>

namespace ot::rail {
struct Surrounding {
    const char* key;
    const char* bands;
    int size;
    char sample(double m,int column)const{
        if(!bands || m<0. || m>=25.*size || column<0 || column>=5)return '.';
        return bands[int(m/25.)*5+column];
    }
    char side(double m,int sign,bool far=false)const{
        return sample(m,(sign<0?0:2)+(far?1:0));
    }
    char centre(double m)const{
        if(bands && tozai::line(key) && m>=26950. && m<40200.)
            return tozai::water(m)?'w':tozai::viaduct(m)?'v':'.';
        return sample(m,4);
    }
    bool wet(double m)const{return centre(m)=='w';}
    bool deck(double m)const{return wet(m) || centre(m)=='b';}
    // A long bridge deck in the map: elevated line without a road at each strip.
    bool raised(double m)const{return centre(m)=='v';}
    bool crossing(double m)const{return centre(m)=='u' && centre(m-25.)!='u';}
};
#include "BranchLand.inl"
#include "ShinetsuLand.inl"
#include "SotokyuLand.inl"
#include "TokaidoLand.inl"
#include "LocalLand.inl"
#include "KoseiLand.inl"
#include "JohokuLand.inl"
#include "FujisawaLand.inl"
#include "CityLand.inl"
#include "CityMoreLand.inl"
// Elevated railways beside the line, right of travel positive.
struct DeckKnot { int m; float y; };
struct DeckRun { const char* key; int from,to; };
#include "ParallelDecks.inl"
inline bool besideDeck(std::string_view key,double m,int side,float& y){
    if(key=="sd") { // the same decks from the other direction
        if(!besideDeck("st",game::expansion::AsamaLength-m,-side,y))return false;
        y=-y;
        return true;
    }
    for(const auto& run:DeckRuns)if(key==run.key && (DeckKnots[run.from].y>0)==(side>0) && m>=DeckKnots[run.from].m && m<=DeckKnots[run.to-1].m)
        for(int i=run.from+1;i<run.to;++i)if(m<=DeckKnots[i].m){
            const auto &a=DeckKnots[i-1],&b=DeckKnots[i];
            y=a.y+(b.y-a.y)*float((m-a.m)/(b.m-a.m));
            return true;
        }
    return false;
}
// Through trusses seen from the cab: Chikuma at Shinonoi, Seki below Myoko-Kogen.
inline bool throughTruss(std::string_view key,double m){
    const double at=m+(key=="sn"?142800.:key=="my"?217200.:0.);
    return (key=="sn" || key=="my" || key=="st") && ((at>205700. && at<205925.) || (at>255612. && at<255688.));
}
#include "ShonanLand.inl"
inline const Surrounding& cover(std::string_view key){
    if(key=="sa" || key=="sb" || key=="sc" || key=="se"){
        if(const auto* c=game::expansion::pathInfo(std::string("p_b3_").append(key)))
            if(game::expansion::shonanTrialRoute(c->route))return shonan_scene::fields(c->route);
    }
    if(const auto* part=game::expansion::pathInfo(std::string("p_b3_").append(key)))if(game::expansion::shinetsu(part->route)){
        static constexpr int From[]={0,101400/25,142800/25,217200/25,0};
        static const Surrounding Slices[]={
            {"tk",cover_st,101400/25},{"su",cover_st+5*From[1],41400/25},{"sn",cover_st+5*From[2],74400/25},
            {"my",cover_st+5*From[3],75000/25},ShinetsuCover};
        return Slices[int(part->route)-int(game::expansion::Route::Takasaki)];
    }
    if(const auto* part=game::expansion::pathInfo(std::string("p_b3_").append(key)))if(game::expansion::tokaido(part->route)){
        static const auto Slices=[]{
            std::array<Surrounding,std::size(game::expansion::TokaidoMetre)> out{};
            for(const auto& c:game::expansion::Corridors)if(game::expansion::tokaido(c.route))
                out[size_t(game::expansion::tokaidoPart(c.route))]={c.key,cover_ts+5*(game::expansion::chain(c.route).metre/25),c.length()/25};
            return out;
        }();
        return Slices[size_t(game::expansion::tokaidoPart(part->route))];
    }
    if(const auto* part=game::expansion::pathInfo(std::string("p_b3_").append(key)))if(game::expansion::city(part->route)){
        struct Piece {Surrounding zone;std::string turned;};
        static const auto Pieces=[]{
            std::array<Piece,std::size(game::expansion::CityParts)> out{};
            for(const auto& c:game::expansion::Corridors)if(game::expansion::city(c.route)){
                const auto& p=game::expansion::cityPart(c.route);
                const char* from=std::string_view(p.chain)=="ts"?cover_ts:nullptr;
                for(const auto& zone:CityCover)if(std::string_view(zone.key)==p.chain)from=zone.bands;
                for(const auto& zone:CityMoreCover)if(std::string_view(zone.key)==p.chain)from=zone.bands;
                auto& piece=out[size_t(game::expansion::cityIndex(c.route))];
                if(game::expansion::through(c.route)){
                    for(const auto& s:game::expansion::ThroughSegments)if(s.route==c.route){
                        const auto& source=out[game::expansion::cityIndex(s.source)];
                        const char* data=source.turned.empty()?source.zone.bands:source.turned.c_str();
                        if(s.start<s.end)piece.turned.append(data+5*(s.start/25),5*((s.end-s.start)/25));
                        else for(int n=s.start/25-1;n>=s.end/25;--n){
                            const auto* x=data+5*n;
                            piece.turned.append(x+2,2).append(x,2).append(x+4,1);
                        }
                    }
                    piece.zone={c.key,nullptr,p.length/25};
                    continue;
                }
                from+=5*(p.metre/25);
                const int size=p.length/25;
                if(p.turned)for(int n=size-1;n>=0;--n){
                    const char* x=from+5*n;
                    piece.turned.append(x+2,2).append(x,2).append(x+4,1);
                }
                piece.zone={c.key,from,size};
            }
            return out;
        }();
        static const auto Zones=[]{
            std::array<Surrounding,std::size(game::expansion::CityParts)> out{};
            for(size_t i=0;i<out.size();++i){out[i]=Pieces[i].zone;if(!Pieces[i].turned.empty())out[i].bands=Pieces[i].turned.c_str();}
            return out;
        }();
        return Zones[size_t(game::expansion::cityIndex(part->route))];
    }
    static constexpr Surrounding None{"",nullptr,0};
    for(const auto& zone:CoverTable)if(key==zone.key)return zone;
    for(const auto& zone:LocalCover)if(key==zone.key)return zone;
    for(const auto& zone:KoseiCover)if(key==zone.key)return zone;
    for(const auto& zone:JohokuCover)if(key==zone.key)return zone;
    for(const auto& zone:FujisawaCover)if(key==zone.key)return zone;
    for(const auto& zone:SotokyuCover)if(key==zone.key)return zone;
    return None;
}
} // namespace ot::rail
