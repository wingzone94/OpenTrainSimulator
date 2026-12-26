#pragma once
#include "BranchServices.h"
#include <algorithm>
#include <string_view>

// Which pair of the quadruple track a train uses between Kusatsu and
// Nishi-Akashi. Special rapids and limited expresses take the outer pair,
// rapids and locals the inner one, as in the daytime. Morning exceptions are
// left out. Up to Hyogo the pairs are nested by direction; from Shin-Nagata
// the local pair lies on the sea side and the other on the mountain side.
namespace ot::nav {
struct TrackSide {
    enum class Way { None, Left, Right };
    bool shown=false,outer=false,nested=true,inside=false;
    Way arrow=Way::None;       // which way the coming junction leads
    double aheadM=0.;          // to that junction, or to the end of the section
    bool ends=false;           // four tracks become two
    // The lit one of four, counted from the driver's left going west.
    int lit()const{return nested?(outer?0:1):(outer?2:0);}
    const char* name()const{return nested?(outer?"外側線":"内側線"):(outer?"列車線":"電車線");}
};
namespace quad {
namespace ex=game::expansion;
inline constexpr double at(const char* id){return ex::stopAt(ex::TokaidoKansaiStops,int(std::size(ex::TokaidoKansaiStops)),id);}
inline constexpr double From=at("tm_kusatsu"),Turn=at("tm_shinnagata")-500.,To=at("tm_nishiakashi");
static_assert(From>0. && Turn>From && To>Turn,"Quadruple section");
inline constexpr double Notice=1500.; // the arrow is up this long before
}
inline TrackSide trackSide(std::string_view service,double m){
    TrackSide out;
    const auto* w=game::expansion::working(service);
    if(!w || w->route!=game::expansion::Route::TokaidoKansai)return out;
    const std::string_view p=w->pattern;
    out.outer=p=="special" || game::expansion::limited(p);
    if(m<quad::From-quad::Notice || m>=quad::To)return out;
    out.shown=true;
    out.inside=m>=quad::From;
    out.nested=m<quad::Turn;
    using Way=TrackSide::Way;
    if(!out.inside){out.arrow=out.outer?Way::Left:Way::Right;out.aheadM=quad::From-m;}
    else if(out.nested && m>=quad::Turn-quad::Notice){out.arrow=out.outer?Way::Right:Way::Left;out.aheadM=quad::Turn-m;}
    else if(m>=quad::To-quad::Notice){out.ends=true;out.aheadM=quad::To-m;}
    return out;
}
// What the train joins at the coming junction.
inline const char* joins(const TrackSide& t){
    return t.inside?(t.outer?"列車線":"電車線"):t.name();
}
} // namespace ot::nav
