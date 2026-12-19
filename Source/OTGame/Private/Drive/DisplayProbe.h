#pragma once
#include "CoreMinimal.h"
#include "EngineModule.h"
#include "RendererInterface.h"
#include "RenderingThread.h"
#include "UObject/UObjectGlobals.h"
#include "PresentTracker.h"
#include <atomic>

// Attach ONLY during a test or an explicitly requested benchmark. The renderer
// supplies the real primary ViewRect before TAA upsampling. A CVar, an RHI
// allocation rounded up to tile size and the final drawable are different data.
struct FOTDisplayProbe {
    FDelegateHandle RectHandle,Before,After;
    std::atomic<uint64> Resolution{0};
    std::atomic<uint64> SampleCount{0};
    std::atomic<bool> Mismatch{false};
    std::atomic<uint64> Target{0};
    double GCBegin=0., GCSpent=0.;
    int32 GCCount=0,Thermal=-1;
    static uint64 Pack(int32 X,int32 Y) {return (uint64(uint32(X))<<32)|uint32(Y);}
    bool Installed() const {return RectHandle.IsValid();}
    void Open() {
        if(Installed())return;
        FlushRenderingCommands();
        RectHandle=GetRendererModule().RegisterPostOpaqueRenderDelegate(
            FPostOpaqueRenderDelegate::CreateRaw(this,&FOTDisplayProbe::OnRender));
        Before=FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddRaw(this,&FOTDisplayProbe::PreGC);
        After=FCoreUObjectDelegates::GetPostGarbageCollect().AddRaw(this,&FOTDisplayProbe::PostGC);
        Thermal=ot::present::ThermalState();
    }
    void OnRender(FPostOpaqueRenderParameters& Args) {
        const auto Size=Args.ViewportRect.Size();
        const auto V=Pack(Size.X,Size.Y),Expected=Target.load(std::memory_order_acquire);
        if(Expected && V!=Expected)Mismatch.store(true,std::memory_order_release);
        Resolution.store(V,std::memory_order_release);
        SampleCount.fetch_add(1,std::memory_order_release);
    }
    void PreGC() {GCBegin=FPlatformTime::Seconds();}
    void PostGC() {
        if(GCBegin>0.) {
            GCSpent+=(FPlatformTime::Seconds()-GCBegin)*1000.;
            GCBegin=0.;++GCCount;
        }
    }
    double ConsumeGC() {const double Cost=GCSpent;GCSpent=0.;return Cost;}
    FIntPoint Inner() const {
        const uint64 V=Resolution.load(std::memory_order_acquire);
        return FIntPoint(int32(V>>32),int32(V&0xffffffffu));
    }
    void Watch(int32 X,int32 Y) {
        Mismatch.store(false,std::memory_order_release);
        Target.store(Pack(X,Y),std::memory_order_release);
    }
    void Close() {
        if(!Installed())return;
        FlushRenderingCommands();
        GetRendererModule().RemovePostOpaqueRenderDelegate(RectHandle);
        FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(Before);
        FCoreUObjectDelegates::GetPostGarbageCollect().Remove(After);
        RectHandle.Reset(); Before.Reset(); After.Reset();
        Target.store(0);Resolution.store(0);SampleCount.store(0);
        GCSpent=GCBegin=0.;GCCount=0;
    }
};
