#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
namespace ot::game {
enum class HudLocation : uint8_t { TopRight, CenterPill };
struct HudPreference {
    HudLocation active=HudLocation::TopRight;
    HudLocation draft=HudLocation::TopRight;
    void open() {draft=active;}
    void toggle() {draft=draft==HudLocation::TopRight?HudLocation::CenterPill:HudLocation::TopRight;}
    void apply() {active=draft;}
    void load(int value) {active=value==1?HudLocation::CenterPill:HudLocation::TopRight;open();}
    float position(float width,float size,float inset,bool preview=false) const {
        return (preview?draft:active)==HudLocation::CenterPill?(width-size)*.5f:width-inset-size;
    }
};
inline int timeOfDaySeconds(int64_t seconds) {
    return int((seconds % 86400 + 86400) % 86400);
}
// Local BVE and routes with explicit wall-clock times keep their recorded time.
// Bundled relative schedules start at the chosen fictional service hour.
inline int scheduledSeconds(int64_t arrival,int64_t departure,int period) {
    constexpr int hours[]={6,12,17,20};
    const auto shift=departure==0?hours[std::clamp(period,0,3)]*3600:0;
    return timeOfDaySeconds(timeOfDaySeconds(arrival)+shift);
}
} // namespace ot::game
