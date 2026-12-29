#include "Drive/Benchmark.h"
#include "Drive/GraphicsFile.h"
#include "Drive/Preparation.h"
#include "Drive/MacRenderPolicy.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace ot::bench;
int main() {
    {
        using Throttle=ot::mac::BackgroundCap;
        for(float cap:{0.f,2.f,5.f,9.f,30.f,60.f,120.f}) {
            Throttle state;
            const float idle=state.onFocus(false,cap);
            assert(idle==(cap>0.f && cap<5.f ? cap : 5.f));
            assert(state.onFocus(false,idle)==idle);
            assert(state.onFocus(true,idle)==cap);
            assert(state.onFocus(true,cap)==cap);
        }
        Throttle changed;
        assert(changed.onFocus(false,60.f)==5.f);
        assert(changed.onFocus(true,30.f)==30.f);
        puts("PASS temporary background cap, focus recovery, uncapped and explicit overrides");
    }
    {
        using Boot=ot::startup::Preparation;
        Boot p;
        assert(!p.active() && p.completed()==0);
        p.open(10.,19);p.observe(10.02,20);
        assert(p.initial==19 && p.peak==20 && p.completed()==0);
        for(int i=0;i<Boot::Steps;++i) {
            assert(int(p.stage)==i && p.completed()==i && !p.fenceNeeded());
            p.submit(25+i);
            assert(p.fenceNeeded() && !p.advance(10.2+i,26+i,true));
            p.waiting=true;
            assert(!p.advance(10.51+i,25+i,true) && !p.advance(10.53+i,26+i,false));
            p.observe(10.61+i,8-i);
            p.advance(10.8+i,26+i,true);
            assert(p.durations[i]>0. && p.completed()==i+1);
        }
        assert(p.active() && p.stage==Boot::Cache);
        Boot delayed=p;delayed.advance(18.,34,false);
        assert(delayed.background && delayed.queue==5 && !delayed.active());
        p.observe(14.,0);
        assert(p.advance(14.2,30,false) && !p.active() && !p.interrupted && !p.background);
        p.open(17.,0);p.submit(0);p.interrupt(18.);
        assert(!p.active() && p.interrupted && p.completed()==0);
        puts("PASS startup frames, render fence, live PSO count, incomplete & background");
    }
    using P=EOTQualityPreset;
    using G=FOTGraphicsSettings;
    for(int i=0;i<3;++i) {
        auto p=OTQualityModes[i].Preset;
        auto g=G::FromPreset(p);
        assert(g.AntiAliasing==2 && !g.TemporalUpsampling && g.ScreenPercentage==100);
        assert(g.MaxFps==(i?60:30) && g.Resolution==(i==2?2:0));
        assert(NextQuality(p,1)==OTQualityModes[(i+1)%3].Preset);
        assert(NextQuality(p,-1)==OTQualityModes[(i+2)%3].Preset);
        g.MaxFps=0;g.Resolution=i==2?4:i?2:0;
        g.RainDrops=false;g.UpgradeLegacyTargets(true,true);
        assert(!g.RainDrops && g.MaxFps==(i?60:30) && g.Resolution==(i==2?2:0));
        g.MaxFps=72;g.Resolution=1;g.UpgradeLegacyTargets(true,true);
        assert(g.MaxFps==72 && g.Resolution==1);
    }
    auto old=G::FromPreset(P::Medium);old.UpgradeLegacyTargets(true,true);
    assert(old.Preset==P::Low && old.MaxFps==30 && old.Foliage==2);
    assert(Choices[2].internal(1280)==1024 && Choices[4].internal(1080)==864);
    for(const auto& c:Choices){
        auto a=c.settings(true),b=c.settings(false);
        assert(!a.MaxFps && !a.VSync && b.MaxFps==c.fps() && b.TemporalUpsampling==c.temporal);
        assert(a.AntiAliasing==2 && a.ScreenPercentage==(c.temporal?80:100));
    }
    {
        ot::settings::Record file;
        assert(file.load("preset=3\r\nresolution=4\r\nmax_fps=0\r\nshadows=0\nhud=1\n"));
        assert(file.version==0 && file.graphics.MaxFps==60 && file.graphics.Resolution==2 &&
               !file.graphics.Shadows && file.hud==1);
        auto upgraded=file.encode();
        assert(file.load(upgraded) && file.version==3 && file.encode()==upgraded);
        file.hold=0;file.readLimit=0;file.radio=0;file.point=0;
        assert(file.load(file.encode()) && !file.hold && !file.readLimit && !file.radio && !file.point);
        file.hold=1;file.readLimit=1;file.radio=1;file.point=1;
        file.graphics.MaxFps=0;
        assert(file.load(file.encode()) && !file.graphics.MaxFps);
        assert(file.load("target_version=1\npreset=2\nmax_fps=0\nresolution=3\ntexture=1\n"));
        assert(!file.graphics.MaxFps && file.graphics.Resolution==3 && file.graphics.TextureQuality==1);
        assert(file.load("preset=1\nmax_fps=0\n") && file.graphics.MaxFps==30 && file.graphics.Preset==P::Low);
        assert(file.load("preset=3\nmax_fps=75\nresolution=1\n") && file.graphics.MaxFps==75 &&
               file.graphics.Resolution==1);
        file.graphics=Choices[4].settings(false);
        assert(file.load(file.encode()) && file.graphics.TemporalUpsampling && file.graphics.MaxFps==60 &&
               file.graphics.ScreenPercentage==80 && file.graphics.Resolution==2);
        auto prior=file.encode();
        assert(!file.load("target_version=400\npreset=2") && !file.load("preset=q\n") && !file.load("") &&
               !file.load("preset=2\nmax_fps=123456789012") && file.encode()==prior);
        file.graphics.Resolution=0;
        assert(file.load(file.encode()) && !file.graphics.TemporalUpsampling);
    }
    using namespace ot::present;
    CaptureStats stats;
    stats.source="MTLDrawable.presentedTime";stats.hwTimestampCount=101;stats.windowSamples=3;
    stats.lastDrawableWidth=1280;stats.lastDrawableHeight=720;
    Evidence e;e.duration=1.6;e.end=100;e.rendered=101;e.innerW=1280;e.innerH=720;
    e.complete=e.prepared=e.uncapped=e.assetsReady=true;
    std::vector<PresentSample> rows;
    for(uint64_t i=0;i<=100;++i)rows.push_back({i+1,i,100+i*16000000,double(i),1,2,10,true});
    auto read=[&]{return evaluate(Choices[1],e,stats,rows);};
    auto good=read();assert(good && good->mean==62.5 && good->low==62.5 && good->p95==16);
    Series native={good,good,good};
    auto n=summarize(60,native);assert(n && n->pass() && n->score==100);
    Board board;board.results[1]=n;
    assert(board.best()==-1 && board.anyMeasured() && board.measured(1));board.quality[1]=true;assert(board.best()==1);
    auto t=*n;t.median.gpu=9;t.median.p95=15.9;
    assert(improvement(*n,t));board.results[2]=t;board.quality[2]=true;assert(board.best()==2);
    for(int i=0;i<4;++i){auto bad=t;
        if (!i)bad.median.gpu=9.01;
        if (i==1)bad.median.p95=16;
        if (i==2)bad.median.p99=16.01;
        if (i==3)bad.median.gpu=0;
        assert(!improvement(*n,bad));
    }
    auto check=[&](int fps,Run a){return *summarize(fps,{a,a,a});};
    assert(check(30,{30,27.5,33.34,37,100}).pass());
    assert(check(60,{60,55,16.67,18.5,100}).pass());
    for(int i=0;i<4;++i) {
        Run v{60,55,16.67,18.5,90};
        if(i==0)v.mean-=.01;if(i==1)v.low-=.01;if(i==2)v.p95+=.01;if(i==3)v.p99+=.01;
        auto a=check(60,v);assert(!a.pass() && a.score<100);
    }
    assert(check(30,{15,13.75,66.68,74,74}).score==50);
    auto single=native;single[0]->over100=1;
    assert(!summarize(60,single)->pass());single[0]->over100=0;single[0]->stalled=true;
    assert(!summarize(60,single)->pass());single[0].reset();assert(!summarize(60,single));
    for(bool* flag:{&e.guardStop,&e.resized,&e.interrupted,&e.prepared,&e.complete,&e.assetsReady,&e.uncapped,&e.photo,
                    &stats.outputChanged,&rows[20].hasHardwareTimestamp}) {
        *flag=!*flag;assert(!read());*flag=!*flag;
    }
    stats.appInactive=1;assert(!read());stats.appInactive=0;
    stats.windowHidden=1;assert(!read());stats.windowHidden=0;
    stats.windowSamples=0;assert(!read());stats.windowSamples=3;
    stats.droppedCount=1;assert(!read());stats.droppedCount=0;
    stats.callbackTimestampCount=1;assert(!read());stats.callbackTimestampCount=0;
    stats.source="callback";assert(!read());stats.source="DXGI.SyncQPCTime";assert(read());
    e.innerW=1024;assert(!read());e.innerW=1280;
    rows.back().presentNs+=100000000;
    auto slow=read();assert(slow && slow->over33==1 && slow->over100==1 && slow->peak==116);
    rows[50].presentNs=rows[49].presentNs;assert(!read());
    rows.clear();assert(!read());
    puts("PASS profiles, migration, score, independent budgets, median, AA qualification, presentation coverage and invalidation");
}
