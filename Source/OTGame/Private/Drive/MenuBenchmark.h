#pragma once
#include "Benchmark.h"
#include "BenchCourse.h"
#include "BenchHealth.h"
#include "CabControl.h"
#include "Async/Async.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "GameFramework/GameUserSettings.h"

// UI and renderer state for the in-game measurement. Course owns its own
// RunSession and never reads or writes the player's save file.
struct FOTMenuBenchmark {
    enum class Phase { Off, Offer, Approach, Warm, Measure, Review, Visual, Invalid, Restore };
    Phase phase=Phase::Off,afterRestore=Phase::Off;
    ot::bench::Course course;
    ot::bench::Board board;
    std::array<ot::bench::Series,ot::bench::Count> passes{};
    std::array<uint8,ot::bench::Count> checked{};
    ot::bench::Evidence evidence;
    FOTGraphicsSettings previous;
    float previousCap=0.f;
    ot::game::CabControl camera;
    bool quiet=false,title=false,protectedStop=false,baked=false,armed=false,saved=false;
    int inspect=-1,index=0,repetition=0,row=0,question=0;
    FIntPoint output=FIntPoint::ZeroValue,wanted=FIntPoint::ZeroValue,pane=FIntPoint::ZeroValue;
    EWindowMode::Type window=EWindowMode::Windowed;
    FString root,folder,reason;
    double changed=0.,start=0.,lastFrame=0.,readyTime=0.,pollAt=0.,pollStart=0.;
    uint64 frames=0;
    int warmFrames=0,steady=0,sensors=0;
    int32 missing=0;
    bool sampled=false;
    TFuture<ot::bench::Health> future;
    ot::bench::Health health;
    struct Sample {double seconds;ot::bench::Health values;};
    TArray<Sample> log;
    int sampleChoice=-1;
    double sampleLength=0.;
    bool active() const {return phase!=Phase::Off;}
    bool driving() const {return phase==Phase::Approach || phase==Phase::Warm || phase==Phase::Measure;}
    bool result() const {return phase==Phase::Review || phase==Phase::Visual;}
    bool sizing() const {return phase==Phase::Restore || phase==Phase::Warm;}
    const ot::bench::Option& option()const{return ot::bench::Choices[index];}
    static FString label(int choice) {
        const auto& c=ot::bench::Choices[choice];
        return FString(UTF8_TO_TCHAR(OTQualityModes[c.mode].Label))+
               (c.temporal?TEXT("  TAAU 80%"):TEXT("  TAA 100%"));
    }
    static FIntPoint outer(int choice) {
        auto& c=ot::bench::Choices[choice];
        return {c.width(),c.height()};
    }
    static FIntPoint inner(int choice) {
        auto& c=ot::bench::Choices[choice];
        return {c.internal(c.width()),c.internal(c.height())};
    }
    static bool effective(const ot::bench::Option& opt) {
        auto test=[](const TCHAR* name,int value){
            const auto* c=IConsoleManager::Get().FindConsoleVariable(name);
            return c && FMath::IsNearlyEqual(c->GetFloat(),float(value),.001f);
        };
        return test(TEXT("r.DefaultFeature.AntiAliasing"),2) && test(TEXT("r.PostProcessAAQuality"),4) &&
            test(TEXT("r.TemporalAA.Algorithm"),0) && test(TEXT("r.TemporalAA.Upsampling"),int(opt.temporal)) &&
            test(TEXT("r.ScreenPercentage"),opt.temporal?80:100) && test(TEXT("r.DynamicRes.OperationMode"),0) &&
            test(TEXT("t.MaxFPS"),0) && test(TEXT("r.VSync"),0);
    }
    // Never block the game thread on IOKit during a measurement.
    bool poll(double now) {
#if PLATFORM_MAC
        if(future.IsValid()) {
            if(!future.IsReady())return now-pollStart<2.;
            health=future.Get();
            future=TFuture<ot::bench::Health>();
            log.Add({now-start,health});
            if(now-pollStart>=2. || !health.ok())return false;
            ++sensors;
            sampled=true;
        }
        if(now>=pollAt) {
            pollAt=now+.5;
            pollStart=now;
            future=Async(EAsyncExecution::ThreadPool,[]{return ot::bench::macHealth();});
        }
#else
        sampled=true;
#endif
        return true;
    }
    bool saveHealth() const {
        FString csv=TEXT("seconds,speed_pct,pressure,free_pct,thermal,os_read_ms\n");
        for(const auto& s:log)csv+=FString::Printf(TEXT("%.5f,%d,%d,%d,%d,%.4f\n"),s.seconds,s.values.cpuSpeed,
            s.values.pressure,s.values.freePercent,s.values.thermal,s.values.delayMs);
        return !log.Num() || FFileHelper::SaveStringToFile(csv,*FPaths::Combine(folder,TEXT("host.csv")),
                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
};
