#pragma once
#include <algorithm>
#include <string_view>

// Local route metres in both through services, not kilometre posts.
// Fit to the N02 centreline and GSI ortho imagery. See docs/TOZAI_EAST.md.
namespace ot::rail::tozai {
inline constexpr bool line(std::string_view key){return key=="tz" || key=="ty";}
inline constexpr bool viaduct(double m){return m>=26950. && m<39700.;}
inline constexpr bool arakawa(double m){return m>=27325. && m<28550.;}
inline constexpr bool arch(double m){return m>=31562.5 && m<31712.5;}
inline constexpr bool floodway(double m){return m>=36975. && m<37400.;}
inline constexpr bool warren(double m){return arakawa(m) || floodway(m);}
inline constexpr bool bridge(double m){return warren(m) || arch(m);}
inline constexpr bool water(double m){
    return (m>=27500. && m<28000.) || (m>=28100. && m<28275.) ||
           (m>=31575. && m<31700.) || (m>=37000. && m<37350.) ||
           (m>=38850. && m<38875.);
}
inline constexpr double archZ(double m){
    const double t=(m-31637.5)/75.;
    return .65+19.*(1.-t*t);
}
// Land and road traffic must follow the same open approach through the
// portal and the descent to the JR right of way at Nishi-Funabashi.
inline double depth(double m){
    return 7.6*std::min(std::clamp((m-26950.)/375.,0.,1.),
                             std::clamp((39700.-m)/350.,0.,1.));
}
}
