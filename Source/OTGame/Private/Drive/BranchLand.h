#pragma once
#include "BranchLines.h"
#include "MusashinoSites.h"
#include "KansaiSites.h"
#include "MountainSites.h"
#include "TozaiEast.h"
#include "ShonanScene.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>

namespace ot::rail {
namespace keiyo {
// Approximate rail corrections relative to the shared viaduct datum.
// Chainage is measured from Tokyo even on inbound through services.
using Route=game::expansion::Route;
inline constexpr double Portal=3950.,DeckStart=4625.,Descent=40400.,Ground=42200.;
inline bool viaSoga(Route r){return r>=Route::PilotZ0 && r<=Route::PilotZ5;}
inline bool viaTokyo(Route r){return viaSoga(r) || r==Route::PilotZ8 || r==Route::PilotZ9;}
inline double chain(Route r,double length,double along){
    return r==Route::PilotZ1 || r==Route::PilotZ3 || r==Route::PilotZ5 || r==Route::PilotZ9 ? length-along : along;
}
inline double blend(double x,double start,double end){
    const double u=std::clamp((x-start)/(end-start),0.,1.);
    return u*u*(3.-2.*u);
}
inline double correction(Route r,double x){
    if(x<DeckStart)return -32.36+7.70*blend(x,1400.,2400.)+24.66*blend(x,2750.,DeckStart);
    return viaSoga(r)?-7.36*blend(x,Descent,Ground):0.;
}
} // namespace keiyo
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
    // Nakameguro: the 525 m parallel geometry is the Hibiya
    // approach, represented by the inside roads. Never put an isolated
    // Shinkansen viaduct alongside these two islands.
    if(((key=="qd" || key=="qa") && m>=1950. && m<=2475.) ||
       (key=="qb" && m>=23800. && m<=24325.) ||
       (key=="qu" && m>=25800. && m<=26325.) ||
       (key=="eo" && m>=40925. && m<=41450.) ||
       (key=="yo" && m>=38125. && m<=38650.))return false;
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
// Trial strips use the source leg on both headings. Distances here are
// visual approximations. Keep water, tracks and ground on a common chain.
inline const Surrounding& cover(std::string_view key){
    if(key.size()==2 && (key[0]=='z' || key[0]=='q')){
        using namespace game::expansion;
        struct PilotCover {
            std::array<std::string,std::size(Pilots)> codes;
            std::array<Surrounding,std::size(Pilots)> land;
            PilotCover(){
                for(size_t i=0;i<std::size(Pilots);++i){
                    const auto& c=Pilots[i];
                    auto& row=codes[i];
                    for(int along=0;along<c.length();along+=25){
                        const auto& leg=pilotLeg(c.route,along);
                        const auto zone=std::string_view(leg.zone);
                        const auto piece=std::string_view(leg.section);
                        const int from=i%2?c.length()-along-25:along;
                        const int pattern=(from/275)%7;
                        char left='r',right='r',base='.';
                        if(zone=="se_hills"){left=pattern==0?'f':'g';right=pattern==4?'r':'g';}
                        if(zone=="se_rural"){left=pattern<3?'f':'r';right=pattern==2?'g':'f';}
                        if(zone=="se_urban"){left=pattern<4?'c':'r';right=pattern<3?'r':'c';}
                        if(piece=="ke" || piece=="kw" || piece=="ks"){
                            base='v';
                            if(i<6 || i==8 || i==9){
                                if(from<keiyo::Portal || (keiyo::viaSoga(c.route) && from>=keiyo::Ground))base='.';
                                if((from>=8525 && from<9525) || (from>=11475 && from<11850) ||
                                   (from>=20300 && from<20900))base='w';
                            }
                            if(pattern<3)right='i';
                        }
                        if((i==10 || i==11) && from>=37200 && from<39100)base='v';
                        const auto crossing=musashino::span(c.route,c.length(),along+12.5);
                        if(crossing.bridge)base=crossing.water?'w':'v';
                        if(kansai::active(c.route))kansai::scenery(kansai::chain(c.route,c.length(),along+12.5),left,right,base);
                        if(i%2)std::swap(left,right);
                        mountain_sites::scenery(c,along+12.5,left,right,base);
                        row+=left;row+='.';row+=right;row+='.';row+=base;
                    }
                    land[i]={c.key,row.c_str(),int(row.size()/5)};
                }
            }
        };
        static const PilotCover trial;
        for(const auto& district:trial.land)if(key==district.key)return district;
    }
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
