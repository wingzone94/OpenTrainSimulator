#pragma once
#include <string_view>

namespace ot::game::regional {
enum class Model {None,HokuLocal,Haku681,Haku683,Diesel120,Diesel52,Alpine127,
    Kasuga75,Hok413,Nanao415,Hok475,Limited485,Limited489,Sleeper81};
constexpr Model identify(std::string_view key){
    return key=="HK100"?Model::HokuLocal:key=="HK681"?Model::Haku681:key=="HK683"?Model::Haku683:
        key=="OT120"?Model::Diesel120:key=="OT52"?Model::Diesel52:key=="OT127"?Model::Alpine127:
        key=="KB75"?Model::Kasuga75:key=="HR413"?Model::Hok413:key=="HR415"?Model::Nanao415:
        key=="HR475"?Model::Hok475:key=="HR485"?Model::Limited485:key=="HR489"?Model::Limited489:
        key=="HR81"?Model::Sleeper81:Model::None;
}
constexpr bool jnr(Model m){return m==Model::Hok413 || m==Model::Nanao415 || m==Model::Hok475;}
constexpr bool limited(Model m){return m==Model::Limited485 || m==Model::Limited489;}
constexpr bool express(Model model){return model==Model::Haku681 || model==Model::Haku683;}
constexpr bool diesel(Model model){return model==Model::Diesel120 || model==Model::Diesel52;}
}
