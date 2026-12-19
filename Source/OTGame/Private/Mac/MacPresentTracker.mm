// Pure Objective-C++ (MRC, no UE headers) Metal drawable presentation tracker.
// Hooks CAMetalLayer -nextDrawable in this process only and attaches
// MTLDrawable -addPresentedHandler: to record actual display presentation timestamps.
#include "Drive/PresentTracker.h"

#import <Metal/Metal.h>
#import <AppKit/AppKit.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>

#include <atomic>
#include <mutex>

namespace {

std::mutex gMutex;
std::vector<ot::present::PresentSample> gSamples;
std::atomic<uint64_t> gEpoch{0};
std::atomic<bool> gOutputChanged{false};
std::atomic<bool> gCaptureActive{false};
std::atomic<uint32_t> gAcquired{0}, gWindowSamples{0}, gHidden{0}, gInactive{0}, gScale{0};
// Read AppKit state on its owner thread, never fence the Metal render loop.
void ProbeWindow(CAMetalLayer* layer,uint64_t token)
{
    if ((gAcquired.fetch_add(1)%8)!=0)return;
    dispatch_async(dispatch_get_main_queue(), ^{
        if(token!=gEpoch.load() || !gCaptureActive.load())return;
        id owner=layer.delegate;
        NSWindow* window=[owner isKindOfClass:[NSView class]]?[(NSView*)owner window]:nil;
        if(!window)window=NSApp.mainWindow;
        if(!window) {
            for(NSWindow* candidate in NSApp.windows) {
                if(candidate.contentView.bounds.size.width>=480 && candidate.contentView.bounds.size.height>=270) {
                    window=candidate;break;
                }
            }
        }
        if(!window || !(window.occlusionState & NSWindowOcclusionStateVisible) ||
            !window.visible || window.miniaturized || !window.onActiveSpace)++gHidden;
        if(![NSApp isActive])++gInactive;
        if(window) {
            static uint64_t sToken=0;
            static NSRect sRect;
            static NSInteger sNumber=0;
            const auto scale=static_cast<uint32_t>(window.backingScaleFactor*100+.5);
            if(sToken==token && (!NSEqualRects(sRect,window.frame) || sNumber!=window.windowNumber ||
                                  gScale.load()!=scale))gOutputChanged.store(true);
            sToken=token;sRect=window.frame;sNumber=window.windowNumber;
            gScale.store(scale);
        }
        ++gWindowSamples;
    });
}
std::atomic<uint64_t> gPresentedCount{0};
std::atomic<uint64_t> gHwTimestampCount{0};
std::atomic<uint64_t> gCallbackTimestampCount{0};
std::atomic<uint64_t> gDroppedCount{0};
std::atomic<uint64_t> gUnpresentedCount{0};
std::atomic<uint32_t> gLastWidth{0};
std::atomic<uint32_t> gLastHeight{0};
std::atomic<double> gCurrentPathM{0.0};
std::atomic<double> gCurrentGtMs{0.0};
std::atomic<double> gCurrentRtMs{0.0};
std::atomic<double> gCurrentGpuMs{0.0};
uint64_t gSeq = 0;
bool gHookInstalled = false;

} // namespace

@interface CAMetalLayer (OTPresentTracking)
- (id<CAMetalDrawable>)ot_trackedNextDrawable;
@end

@implementation CAMetalLayer (OTPresentTracking)

- (id<CAMetalDrawable>)ot_trackedNextDrawable
{
    const auto epoch=gEpoch.load(std::memory_order_acquire);
    id<CAMetalDrawable> drawable = [self ot_trackedNextDrawable];
    if (drawable != nil && gCaptureActive.load(std::memory_order_acquire))
    {
        ProbeWindow(self,epoch);
        const CGSize sz = self.drawableSize;
        if (sz.width > 0.0 && sz.height > 0.0)
        {
            const auto w=gLastWidth.load(),h=gLastHeight.load();
            if ((w && w!=uint32_t(sz.width+.5)) || (h && h!=uint32_t(sz.height+.5)))
                gOutputChanged.store(true);
            gLastWidth.store(static_cast<uint32_t>(sz.width + 0.5), std::memory_order_relaxed);
            gLastHeight.store(static_cast<uint32_t>(sz.height + 0.5), std::memory_order_relaxed);
        }

        if (@available(macOS 10.15.4, *))
        {
            const double pathM = gCurrentPathM.load(std::memory_order_relaxed);
            const double gtMs = gCurrentGtMs.load(std::memory_order_relaxed);
            const double rtMs = gCurrentRtMs.load(std::memory_order_relaxed);
            const double gpuMs = gCurrentGpuMs.load(std::memory_order_relaxed);

            [drawable addPresentedHandler:^(id<MTLDrawable> presented) {
                if (epoch!=gEpoch.load() || !gCaptureActive.load(std::memory_order_acquire))
                {
                    return;
                }

                CFTimeInterval hwTime = 0.0;
                uint64_t drawableId = 0;
                if (@available(macOS 10.15.4, *))
                {
                    hwTime = presented.presentedTime;
                    // A callback can acknowledge an unpresented drawable.
                    // Its wall clock must never inflate FPS or make the next
                    // hardware timestamp appear to run backwards.
                    if (hwTime<=0.0)
                    {
                        gUnpresentedCount.fetch_add(1, std::memory_order_relaxed);
                        return;
                    }
                    drawableId = static_cast<uint64_t>(presented.drawableID);
                }

                const bool isHw = (hwTime > 0.0);
                const CFTimeInterval stampSec = isHw ? hwTime : CACurrentMediaTime();
                if (stampSec <= 0.0)
                {
                    gDroppedCount.fetch_add(1, std::memory_order_relaxed);
                    return;
                }

                const uint64_t presentNs = static_cast<uint64_t>(stampSec * 1e9 + 0.5);

                std::lock_guard<std::mutex> lock(gMutex);
                if (epoch!=gEpoch.load() || !gCaptureActive.load(std::memory_order_relaxed))
                {
                    return;
                }
                if (!gSamples.empty() && presentNs <= gSamples.back().presentNs)
                {
                    gDroppedCount.fetch_add(1, std::memory_order_relaxed);
                    return;
                }

                ot::present::PresentSample sample;
                sample.presentId = ++gSeq;
                sample.drawableId = drawableId;
                sample.presentNs = presentNs;
                sample.pathM = pathM;
                sample.gameThreadMs = gtMs;
                sample.renderThreadMs = rtMs;
                sample.gpuFrameMs = gpuMs;
                sample.hasHardwareTimestamp = isHw;
                gSamples.push_back(sample);

                gPresentedCount.fetch_add(1, std::memory_order_release);
                if (isHw)
                {
                    gHwTimestampCount.fetch_add(1, std::memory_order_relaxed);
                }
                else
                {
                    gCallbackTimestampCount.fetch_add(1, std::memory_order_relaxed);
                }
            }];
        }
    }
    return drawable;
}

@end

namespace ot::present {

void PollSwapChain(void*) {}
int ThermalState() { return int([NSProcessInfo processInfo].thermalState); }

bool StartCapture()
{
    static dispatch_once_t onceToken;
    dispatch_once(&onceToken, ^{
        Class layerClass = [CAMetalLayer class];
        if (layerClass != Nil)
        {
            Method original = class_getInstanceMethod(layerClass, @selector(nextDrawable));
            Method swizzled = class_getInstanceMethod(layerClass, @selector(ot_trackedNextDrawable));
            if (original != nullptr && swizzled != nullptr)
            {
                method_exchangeImplementations(original, swizzled);
                gHookInstalled = true;
            }
        }
    });

    if (!gHookInstalled)
    {
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(gMutex);
        gSamples.clear();
        gSamples.reserve(4096);
        gSeq = 0;
    }
    gEpoch.fetch_add(1);
    gOutputChanged.store(false);
    gWindowSamples.store(0);gHidden.store(0);gInactive.store(0);gScale.store(0);gAcquired.store(0);
    gPresentedCount.store(0, std::memory_order_relaxed);
    gHwTimestampCount.store(0, std::memory_order_relaxed);
    gCallbackTimestampCount.store(0, std::memory_order_relaxed);
    gUnpresentedCount.store(0, std::memory_order_relaxed);
    gDroppedCount.store(0, std::memory_order_relaxed);
    gLastWidth.store(0, std::memory_order_relaxed);
    gLastHeight.store(0, std::memory_order_relaxed);
    gCurrentPathM.store(0.0, std::memory_order_relaxed);
    gCurrentGtMs.store(0.0, std::memory_order_relaxed);
    gCurrentRtMs.store(0.0, std::memory_order_relaxed);
    gCurrentGpuMs.store(0.0, std::memory_order_relaxed);
    gCaptureActive.store(true, std::memory_order_release);
    return true;
}

void UpdateContext(double PathM, double GameMs, double RenderMs, double GpuMs)
{
    gCurrentPathM.store(PathM, std::memory_order_relaxed);
    gCurrentGtMs.store(GameMs, std::memory_order_relaxed);
    gCurrentRtMs.store(RenderMs, std::memory_order_relaxed);
    gCurrentGpuMs.store(GpuMs, std::memory_order_relaxed);
}

uint64_t PresentedCount()
{
    return gPresentedCount.load(std::memory_order_acquire);
}

std::vector<PresentSample> StopAndDrain(CaptureStats& OutStats)
{
    gCaptureActive.store(false, std::memory_order_release);
    std::vector<PresentSample> drained;
    {
        std::lock_guard<std::mutex> lock(gMutex);
        drained.swap(gSamples);
    }

    OutStats.outputChanged=gOutputChanged.load();
    OutStats.windowSamples=gWindowSamples.load();
    OutStats.windowHidden=gHidden.load();
    OutStats.appInactive=gInactive.load();
    OutStats.backingScale100=gScale.load();
    OutStats.hwTimestampCount = gHwTimestampCount.load(std::memory_order_relaxed);
    OutStats.callbackTimestampCount = gCallbackTimestampCount.load(std::memory_order_relaxed);
    OutStats.unpresentedCount = gUnpresentedCount.load(std::memory_order_relaxed);
    OutStats.droppedCount = gDroppedCount.load(std::memory_order_relaxed);
    OutStats.lastDrawableWidth = gLastWidth.load(std::memory_order_relaxed);
    OutStats.lastDrawableHeight = gLastHeight.load(std::memory_order_relaxed);

    if (OutStats.hwTimestampCount > 0 && OutStats.callbackTimestampCount == 0)
    {
        OutStats.source = "MTLDrawable.presentedTime";
    }
    else if (OutStats.hwTimestampCount > 0 && OutStats.callbackTimestampCount > 0)
    {
        OutStats.source = "MTLDrawable.presentedTime+addPresentedHandler";
    }
    else if (OutStats.callbackTimestampCount > 0)
    {
        OutStats.source = "MTLDrawable.addPresentedHandler_CACurrentMediaTime";
    }
    else
    {
        OutStats.source = "none";
    }
    return drained;
}

} // namespace ot::present
