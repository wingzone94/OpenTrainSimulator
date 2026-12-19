#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ot::present {

struct PresentSample {
    uint64_t presentId = 0;      // 1-based monotonic sequence id of observed hardware presentations
    uint64_t drawableId = 0;     // Platform drawable identifier (MTLDrawable.drawableID on macOS)
    uint64_t presentNs = 0;      // Monotonic presentation timestamp in nanoseconds
    double pathM = 0.0;          // Associated train path position in meters (0.0 in probe mode)
    double gameThreadMs = 0.0;   // Latest GameThread frame time (ms), kept separate from present_ns
    double renderThreadMs = 0.0; // Latest RenderThread frame time (ms)
    double gpuFrameMs = 0.0;     // Latest RHI GPU frame time (ms)
    bool hasHardwareTimestamp = false; // True when MTLDrawable.presentedTime > 0
};

// Preserved in handler order even when a diagnostic cannot be scored.
// Acquisition order and notification time are separate from presentation.
struct RawCallback {
    uint64_t acquired=0,drawable=0,callbackNs=0,presentNs=0;
    double pathM=0;
    int status=0; // 0 accepted, 1 no display, 2 tied, 3 reversed, 4 malformed
};
struct CaptureStats {
    std::vector<RawCallback> callbacks;
    std::string source;          // e.g. "MTLDrawable.presentedTime" or "unavailable"
    uint64_t hwTimestampCount = 0;
    uint64_t callbackTimestampCount = 0;
    uint64_t droppedCount = 0; // Invalid or unordered observations
    uint64_t unpresentedCount = 0; // Metal acknowledged, presentedTime == 0
    bool outputChanged=false;
    uint32_t windowSamples=0, windowHidden=0, appInactive=0;
    uint32_t backingScale100=0;
    uint32_t lastDrawableWidth = 0;
    uint32_t lastDrawableHeight = 0;
};

// Arms real presentation capture on the active platform graphics layer.
// Returns true if a real presentation hook is installed and active.
bool StartCapture();
// DXGI statistics are polled on the game thread. No swap chain is retained across a resize.
void PollSwapChain(void* NativeSwapChain);
int ThermalState(); // NSProcessInfo thermal state; -1 if unavailable


// Updates the latest game-side context associated with newly acquired drawables.
void UpdateContext(double PathM, double GameMs, double RenderMs, double GpuMs);

// Returns the number of real hardware presentation callbacks recorded so far.
uint64_t PresentedCount();

// Disarms capture and drains all recorded presentation samples and diagnostics.
std::vector<PresentSample> StopAndDrain(CaptureStats& OutStats);

} // namespace ot::present
