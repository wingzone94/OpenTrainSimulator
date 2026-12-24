#pragma once
#include <string>
#include <string_view>

// Latin spellings for the navigator's alternating display. An unknown name
// returns empty and the caller keeps the Japanese text.
namespace ot::nav {
struct NamePair {const char* ja;const char* en;};
#include "EnglishNames.inl"
inline std::string english(std::string_view ja){
    for(const auto& p:EnglishNames)if(ja==p.ja)return p.en;
    struct Prefix {std::string_view ja;const char* en;};
    constexpr Prefix numbered[]={{"国道","Route "},{"県道","Pref. Route "},{"都道","Tokyo Route "}};
    for(const auto& p:numbered)if(ja.substr(0,p.ja.size())==p.ja){
        std::string n;
        for(char c:ja.substr(p.ja.size())){if(c<'0' || c>'9')break;n+=c;}
        if(!n.empty())return p.en+n;
    }
    if(ja.substr(0,std::string_view("首都高").size())=="首都高")return "Shuto Expressway";
    constexpr std::string_view tunnel="トンネル";
    if(ja.size()>=tunnel.size() && ja.substr(ja.size()-tunnel.size())==tunnel)return "Tunnel";
    return {};
}
// Japanese for four seconds, then English for four.
inline bool englishTurn(bool enabled,unsigned long long tick){return enabled && (tick/240)%2==1;}
} // namespace ot::nav
