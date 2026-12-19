#include "Drive/PresentTracker.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Windows.h>
#include <dxgi.h>
#include "Windows/HideWindowsPlatformTypes.h"

// Game-thread only. Query the current viewport, never retain a released chain.
// A refresh QPC is evidence for a presentation only on the SAME refresh.
// Blt, disjoint, missed or unsupported records fail closed, with no estimates.
namespace ot::present {
namespace {
struct FStream {
    CaptureStats stats;
    std::vector<PresentSample> rows;
    PresentSample current;
    bool active=false,primed=false;
    uint32_t previous=0;
    uint64_t frequency=0;
    void* viewport=nullptr;
} stream;
}
int ThermalState() {return -1;}
bool StartCapture() {
    LARGE_INTEGER fq{};
    stream=FStream{};
    if (!QueryPerformanceFrequency(&fq) || fq.QuadPart<=0)return false;
    stream.frequency=uint64_t(fq.QuadPart);
    stream.rows.reserve(16384);
    stream.active=true;
    return true;
}
void UpdateContext(double path,double gt,double rt,double gpu) {
    stream.current.pathM=path;stream.current.gameThreadMs=gt;
    stream.current.renderThreadMs=rt;stream.current.gpuFrameMs=gpu;
}
void PollSwapChain(void* ptr) {
    if (!stream.active)return;
    auto& s=stream.stats;
    if (!ptr) {++s.droppedCount;return;}
    if (stream.viewport && stream.viewport!=ptr)s.outputChanged=true;
    stream.viewport=ptr;
    auto* swap=static_cast<IDXGISwapChain*>(ptr);
    DXGI_SWAP_CHAIN_DESC d{};
    DXGI_FRAME_STATISTICS f{};
    if (FAILED(swap->GetDesc(&d)) || FAILED(swap->GetFrameStatistics(&f))) {
        ++s.droppedCount;return;
    }
    if (s.lastDrawableWidth && (s.lastDrawableWidth!=d.BufferDesc.Width ||
        s.lastDrawableHeight!=d.BufferDesc.Height))s.outputChanged=true;
    s.lastDrawableWidth=d.BufferDesc.Width;s.lastDrawableHeight=d.BufferDesc.Height;
    if (!stream.primed) {
        stream.primed=true;stream.previous=f.PresentCount;return;
    }
    const uint32_t delta=f.PresentCount-stream.previous;
    if (!delta)return;
    stream.previous=f.PresentCount;
    if (delta!=1 || f.SyncQPCTime.QuadPart<=0 || f.PresentRefreshCount!=f.SyncRefreshCount) {
        ++s.droppedCount;return;
    }
    const auto q=uint64_t(f.SyncQPCTime.QuadPart), hz=stream.frequency;
    auto row=stream.current;
    row.presentNs=(q/hz)*1000000000ULL+(q%hz)*1000000000ULL/hz;
    if (!stream.rows.empty() && stream.rows.back().presentNs>=row.presentNs) {
        ++s.droppedCount;return;
    }
    row.hasHardwareTimestamp=true;
    row.presentId=++s.hwTimestampCount;
    row.drawableId=f.PresentCount;
    stream.rows.push_back(row);
}
uint64_t PresentedCount() {return stream.rows.size();}
std::vector<PresentSample> StopAndDrain(CaptureStats& out) {
    stream.active=false;
    out=stream.stats;
    out.source=out.hwTimestampCount?"DXGI.SyncQPCTime":"unavailable";
    std::vector<PresentSample> rows;
    rows.swap(stream.rows);
    return rows;
}
}
