#pragma once
#include <string_view>
namespace ot::game::ebina {
// Select one approaching Odawara line train per departure. No changes
// to the player's path, service order, station calls or replay contents.
inline int stock(std::string_view name) {
    if(name.substr(0,16)!="svc_so_yokohama_")return -1;
    if(name.find("sotetsu12000")!=name.npos || name.find("tokyu5050")!=name.npos || name.find("tokyu5080")!=name.npos)return 1;
    if(name.find("sotetsu20000")!=name.npos || name.find("tokyu3000")!=name.npos)return 2;
    return 0;
}
inline constexpr double Kmh=30.,CarLength=20.,InitialM=142.;
inline double front(double tick){return InitialM-Kmh/3.6*(tick/60.);}
inline int role(int n){return n==0?0:n==9?3:(n==1 || n==5 || n==8)?2:1;}
inline bool visible(double m,double head){return head<620. && m+10.*CarLength>-224.;}
}
