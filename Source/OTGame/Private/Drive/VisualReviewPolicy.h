#pragma once

namespace ot::scenery::review {
// Generic fictional scenery policy. No physical track, timing, or route data.
constexpr bool showDeck(bool scoped,bool wideOwn,bool hasDecor,bool clear) {
    return hasDecor && (!wideOwn || (scoped && clear));
}
constexpr bool usePlant(bool scoped,float variant) {
    return scoped && variant > .62f;
}
constexpr float roofFactor(bool scoped,float variant) {
    return scoped ? (.84f + .16f * variant) : 1.f;
}
// Separate cosmetic channels without consuming the simulation random stream.
inline float detail(int plot,int side,int channel) {
    unsigned v=unsigned(plot)*0x9e3779b9u ^ unsigned(channel)*0x85ebca6bu ^
        (side>0?0xc2b2ae35u:0x27d4eb2fu);
    v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; v^=v>>16;
    return float(v>>8)*(1.f/16777216.f);
}
}
