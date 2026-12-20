#pragma once
#include "BranchLines.h"
#include <algorithm>
#include <cmath>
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
    char centre(double m)const{return sample(m,4);}
    bool wet(double m)const{return centre(m)=='w';}
    bool deck(double m)const{return wet(m) || centre(m)=='b';}
    bool crossing(double m)const{return centre(m)=='u' && centre(m-25.)!='u';}
};
#include "BranchLand.inl"
inline const Surrounding& cover(std::string_view key){
    static constexpr Surrounding None{"",nullptr,0};
    for(const auto& zone:CoverTable)if(key==zone.key)return zone;
    return None;
}
} // namespace ot::rail
