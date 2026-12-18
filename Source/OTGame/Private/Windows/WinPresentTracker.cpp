#include "Drive/PresentTracker.h"

namespace ot::present {

bool StartCapture()
{
    // Windows DXGI/ETW real presentation capture must be verified on real Windows hardware.
    return false;
}

void UpdateContext(double, double, double, double)
{
}

uint64_t PresentedCount()
{
    return 0;
}

std::vector<PresentSample> StopAndDrain(CaptureStats& OutStats)
{
    OutStats = CaptureStats{};
    OutStats.source = "unavailable";
    return {};
}

} // namespace ot::present
