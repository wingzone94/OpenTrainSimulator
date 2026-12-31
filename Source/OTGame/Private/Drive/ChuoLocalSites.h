#pragma once
#include <string_view>

namespace ot::game::chuo {
// Keep the historical Tokyo all-stops diagrams. Only a train actually
// calling here uses a platform road. JC services see the JB station nearby.
inline constexpr bool localOnly(std::string_view id){
    return id=="cc_suidobashi" || id=="cc_iidabashi" || id=="cc_ichigaya" ||
           id=="cc_shinanomachi" || id=="cc_sendagaya" || id=="cc_yoyogi" ||
           id=="cc_okubo" || id=="cc_higashinakano";
}
}
