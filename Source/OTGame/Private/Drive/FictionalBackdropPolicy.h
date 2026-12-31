#pragma once
namespace ot::scenery::backdrop {
// Strictly opt-in, generic non-connected backdrop on an existing virtual plot.
constexpr bool eligible(bool enabled,bool scoped,bool noDeck,bool openPlot,bool space,bool noLane,float variant) {
    return enabled && scoped && noDeck && openPlot && space && noLane && variant > .65f;
}
}
