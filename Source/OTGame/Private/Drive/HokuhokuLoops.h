#pragma once
#include "BranchLines.h"
#include <algorithm>
#include <cmath>

namespace ot::rail::hokuhoku {
using Route=game::expansion::Route;
inline constexpr bool active(Route r){
    return game::expansion::hokuhoku(r) || (r>=Route::PilotZS && r<=Route::PilotZV);
}
// The passing loops belong to the civil alignment, never to the list of
// passenger stops. Reversing the chart mirrors the refuge, not the main.
struct Loop {
    Route route;
    int centre,side;
    const char* name;
    static constexpr double Half=390.,Clear=150.,Separation=4.6;
    double offset(double m)const{
        const double f=std::clamp((Half-std::abs(m-centre))/(Half-Clear),0.,1.);
        return side*Separation*f*f*(3.-2.*f);
    }
    const char* board()const{
        const std::string_view key=name;
        if(key=="飛水峡信号場")return "HISUIKYO";
        if(key=="鷲原信号場")return "WASHIBARA";
        if(key=="福来信号場")return "FUKURAI";
        if(key=="少ヶ野信号場")return "SHOGANO";
        return key=="赤倉信号場"?"AKAKURA":key=="薬師峠信号場"?"YAKUSHITOGE":"GIMYO";
    }
};
inline constexpr Loop loops[]={
#include "PilotHidaLoops.inl"
#include "PilotSnowLoops.inl"
};
inline double refuge(Route r,double m){
    if(!active(r))return 0.;
    for(const auto& l:loops)
        if(l.route==r && std::abs(m-l.centre)<Loop::Half)return l.offset(m);
    return 0.;
}
}
