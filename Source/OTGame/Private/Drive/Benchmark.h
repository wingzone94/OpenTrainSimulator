#pragma once
#include "GraphicsSettings.h"
#include "PresentTracker.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace ot::bench {
// The simulation consumes the actual e_09c edge, never a timer or a shorter
// section for a slower option. Reduced-duration probes cannot produce scores.
inline constexpr int Repeats=3;
struct Option {
    int mode;
    bool temporal;
    int width() const { return OTResolutions[OTQualityModes[mode].Resolution][0]; }
    int height() const { return OTResolutions[OTQualityModes[mode].Resolution][1]; }
    int fps() const { return OTQualityModes[mode].MaxFps; }
    int internal(int px) const { return temporal?px*4/5:px; }
    FOTGraphicsSettings settings(bool uncapped) const {
        auto g=FOTGraphicsSettings::FromPreset(OTQualityModes[mode].Preset);
        g.AntiAliasing=2;
        g.TemporalUpsampling=temporal;
        g.ScreenPercentage=temporal?80:100;
        if (uncapped) g.MaxFps=0;
        g.VSync=false;
        return g;
    }
};
inline constexpr Option Choices[]={{0,false},{1,false},{1,true},{2,false},{2,true}};
inline constexpr int Count=int(sizeof(Choices)/sizeof(Choices[0]));
struct Budget { double mean, low, p95, p99; };
inline constexpr Budget limits(int fps) {
    return fps==30?Budget{30,27.5,33.34,37}:Budget{60,55,16.67,18.5};
}
struct Run {
    double mean=0,low=0,p95=0,p99=0,peak=0,gpu=0;
    int over33=0,over100=0;
    bool stalled=false;
};
struct Evidence {
    double duration=0,start=0,end=0;
    int rendered=0,innerW=0,innerH=0;
    bool guardStop=false,resized=false,interrupted=false,prepared=false;
    bool complete=false,assetsReady=false,uncapped=false,photo=false;
    bool stalled=false;
};
inline std::optional<Run> evaluate(const Option& opt,const Evidence& e,
    const present::CaptureStats& stats,const std::vector<present::PresentSample>& rows) {
    if (!e.complete || !e.prepared || !e.uncapped || e.photo || e.guardStop ||
        e.resized || e.interrupted || !e.assetsReady || stats.outputChanged ||
        stats.windowHidden || stats.appInactive ||
        (stats.source=="MTLDrawable.presentedTime" && !stats.windowSamples) ||
        (stats.source!="MTLDrawable.presentedTime" && stats.source!="DXGI.SyncQPCTime") ||
        stats.callbackTimestampCount || stats.droppedCount || stats.hwTimestampCount!=rows.size() ||
        stats.lastDrawableWidth!=unsigned(opt.width()) || stats.lastDrawableHeight!=unsigned(opt.height()) ||
        e.innerW!=opt.internal(opt.width()) || e.innerH!=opt.internal(opt.height()) ||
        !std::isfinite(e.duration) || !std::isfinite(e.start) || !std::isfinite(e.end) ||
        e.duration<=0 || e.end<=e.start || e.rendered<=0 || rows.size()<101 ||
        rows.size()+stats.unpresentedCount+6u<size_t(e.rendered) ||
        rows.size()>size_t(e.rendered)+6u) return {};
    // A drawable acknowledged with presentedTime==0 was not presented. Its
    // timestamp is never synthesized. Require real coverage at both ends.
    if (std::abs(rows.front().pathM-e.start)>4 || std::abs(rows.back().pathM-e.end)>4)
        return {};
    std::vector<uint64_t> gaps;
    gaps.reserve(rows.size()-1);
    Run r;
    r.stalled=e.stalled;
    bool gpu=true;
    for(size_t i=0;i<rows.size();++i) {
        const auto& p=rows[i];
        if (!p.hasHardwareTimestamp || !p.presentNs || !std::isfinite(p.pathM))return {};
        if (p.gpuFrameMs<=0 || !std::isfinite(p.gpuFrameMs))gpu=false;
        else r.gpu+=p.gpuFrameMs;
        if (!i)continue;
        const auto& prev=rows[i-1];
        if(p.presentNs<=prev.presentNs || p.presentId!=prev.presentId+1 ||
            p.pathM+0.01<prev.pathM)return {};
        const auto ns=p.presentNs-prev.presentNs;
        gaps.push_back(ns);
        if(ns>33300000ULL)++r.over33;
        if(ns>100000000ULL)++r.over100;
    }
    double seconds=double(rows.back().presentNs-rows.front().presentNs)*1.e-9;
    if (std::abs(seconds-e.duration)>std::max(.25,.01*e.duration))return {};
    std::sort(gaps.begin(),gaps.end());
    const size_t n=gaps.size(),worst=(n+99)/100;
    double sum=0;
    for(size_t i=n-worst;i<n;++i)sum+=double(gaps[i]);
    r.mean=double(n)/seconds;
    r.low=double(worst)*1.e9/sum;
    r.p95=double(gaps[(95*n+99)/100-1])/1.e6;
    r.p99=double(gaps[(99*n+99)/100-1])/1.e6;
    r.peak=double(gaps.back())/1.e6;
    r.gpu=gpu?r.gpu/rows.size():0;
    return r;
}
struct Result {
    Run median;
    double score=0;
    bool mean=false,low=false,p95=false,p99=false,stable=false;
    bool pass() const {return mean && low && p95 && p99 && stable;}
};
using Series=std::array<std::optional<Run>,Repeats>;
inline std::optional<Result> summarize(int fps,const Series& runs) {
    if ((fps!=30 && fps!=60) || !runs[0] || !runs[1] || !runs[2])return {};
    auto mid=[&](double Run::*field) {
        std::array<double,3> a={(*runs[0]).*field,(*runs[1]).*field,(*runs[2]).*field};
        std::sort(a.begin(),a.end());return a[1];
    };
    Result out;
    Run& r=out.median;
    r.mean=mid(&Run::mean);r.low=mid(&Run::low);r.p95=mid(&Run::p95);r.p99=mid(&Run::p99);
    r.gpu=mid(&Run::gpu);
    for(const auto& v:runs) {
        if (!(v->mean>0 && v->low>0 && v->p95>0 && v->p99>0) ||
            !std::isfinite(v->mean+v->low+v->p95+v->p99+v->peak))return {};
        r.over33+=v->over33;r.over100+=v->over100;
        r.peak=std::max(r.peak,v->peak);
        r.stalled=r.stalled||v->stalled;
        if (!(v->gpu>0) || !std::isfinite(v->gpu))r.gpu=0;
    }
    const auto b=limits(fps);
    out.mean=r.mean>=b.mean;out.low=r.low>=b.low;
    out.p95=r.p95<=b.p95;out.p99=r.p99<=b.p99;
    out.stable=!r.over100 && r.peak<=100 && !r.stalled;
    out.score=30*std::min(1.,r.mean/b.mean)+30*std::min(1.,r.low/b.low)+
              25*std::min(1.,b.p95/r.p95)+15*std::min(1.,b.p99/r.p99);
    return out;
}
inline bool improvement(const Result& native,const Result& temporal) {
    const Run &n=native.median,&t=temporal.median;
    return temporal.pass() && n.gpu>0 && t.gpu>0 && t.gpu<=.9*n.gpu &&
           t.p95<n.p95 && t.p99<=n.p99;
}
struct Board {
    std::array<std::optional<Result>,Count> results{};
    std::array<bool,Count> quality{};
    bool measured(int i) const {
        if (i<0 || i>=Count || !results[i] || !results[i]->pass())return false;
        return !Choices[i].temporal || (results[i-1] && improvement(*results[i-1],*results[i]));
    }
    bool eligible(int i) const {return measured(i) && quality[i];}
    bool anyMeasured() const {
        for(int i=0;i<Count;++i)if(measured(i))return true;
        return false;
    }
    int best() const {
        for(int i=Count-1;i>=0;--i)if(eligible(i))return i;
        return -1;
    }
};
}
