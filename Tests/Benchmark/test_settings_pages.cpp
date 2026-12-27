#undef NDEBUG
#include "Drive/SettingsPages.h"
#include "Drive/GraphicsFile.h"
#include <cassert>
#include <cstdio>
#include <set>
using namespace ot::settings;
int main() {
    {
        std::set<int> seen;
        for(int p=0;p<PageCount;++p) {
            assert(Pages[p].count>0 && Pages[p].count<=8);
            for(int i=0;i<Pages[p].count;++i) {
                const int r=Pages[p].rows[i];
                assert(seen.insert(r).second && pageOf(r)==p && indexOf(r)==i && rowAt(p,i)==r);
            }
        }
        assert(int(seen.size())==RowCount-3);
        assert(Panel::ListY+8*Panel::RowH<=Panel::HintY);
        // Down through a page visits every row once and comes back.
        for(int custom:{0,1})for(int p=0;p<PageCount;++p) {
            int r=rowAt(p,0);std::set<int> path;
            for(int i=0;i<rowsOn(p,custom!=0);++i) {
                assert(path.insert(r).second && pageOf(r)==p && step(step(r,1,custom!=0),-1,custom!=0)==r);
                r=step(r,1,custom!=0);
            }
            assert(r==rowAt(p,0) && path.count(InkHue)==size_t(custom && p==2));
        }
        int r=Goal;for(int i=0;i<PageCount;++i)r=turnPage(r,1);
        assert(r==Goal && pageOf(turnPage(Goal,-1))==PageCount-1 && pageOf(turnPage(InkVal,1))==3);
        puts("PASS pages");
    }
    {
        for(int p=0;p<PageCount;++p)for(int i=0;i<Pages[p].count;++i) {
            const float y=Panel::ListY+(i+.5f)*Panel::RowH,w=Panel::listW(p);
            auto a=touch(p,Panel::ListX+10,y),b=touch(p,Panel::ListX+w*.49f,y),c=touch(p,Panel::ListX+w*.97f,y);
            assert(a.what==Touch::Row && a.index==i && b.what==Touch::Less && b.index==i && c.what==Touch::More && c.index==i);
        }
        for(int i=0;i<PageCount;++i)
            assert(touch(0,Panel::TabX+i*(Panel::TabW+Panel::TabGap)+5,Panel::TabY+5).index==i);
        assert(touch(0,Panel::OkX+5,Panel::ButtonY+5).what==Touch::Accept && touch(0,Panel::NoX+5,Panel::ButtonY+5).what==Touch::Close);
        assert(touch(3,Panel::ListX+30,Panel::ListY+5*Panel::RowH).what==Touch::Row);        assert(touch(3,Panel::ListX+30,Panel::ListY+6*Panel::RowH).what==Touch::None && touch(0,-5,200).what==Touch::None);
        assert(touch(0,Panel::SideX+20,Panel::SideY+60).what==Touch::None);
        assert(Panel::TabX+PageCount*(Panel::TabW+Panel::TabGap)<=Panel::Wide-Panel::ListX+Panel::TabGap);
        puts("PASS pointer");
    }
    {
        auto g=FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
        assert(targetOf(g)==0);
        for(int i=0;i<TargetCount;++i) {aim(g,i);assert(targetOf(g)==i && g.AntiAliasing==2 && upsamples(g)==(i>0));}
        aim(g,3);assert(OTResolutions[g.Resolution][1]==1440 && g.MaxFps==120);
        aim(g,4);assert(OTResolutions[g.Resolution][1]==2160 && g.MaxFps==60);
        Record r;r.graphics=g;r.graphics.FullScreen=true;r.graphics.AutoInner=false;r.hold=0;
        Record back;assert(back.load(r.encode()) && back.encode()==r.encode() && back.graphics.FullScreen && !back.graphics.AutoInner && !back.hold);
        assert(back.graphics.MaxFps==60 && back.graphics.Resolution==4 && back.graphics.ScreenPercentage==50);
        // A Beta 8 file knows none of the new keys.
        assert(back.load("target_version=2\npreset=2\nmax_fps=60\nresolution=2\n") && back.graphics.AutoInner && !back.graphics.FullScreen && back.hold);
        int f=30;for(int i=0;i<4;++i)f=nextCap(f,1);assert(f==30 && nextCap(60,1)==120 && nextCap(30,-1)==0 && nextCap(75,1)==60);
        puts("PASS targets");
    }
    {
        auto a=outputPixels(4,true,1920,1080);assert(a.x==3840 && a.y==2160);
        a=outputPixels(3,true,1440,900);assert(a.x==2304 && a.y==1440);
        a=outputPixels(3,false,1440,900);assert(a.x==2560 && a.y==1440);
        a=windowPoints(4,1440,790);assert(a.x<=1440 && a.y<=790 && std::abs(a.x*9-a.y*16)<=32);
        a=windowPoints(0,1440,790);assert(a.x==1280 && a.y==720);
        a=windowPoints(2,0,0);assert(a.x==1920);
        puts("PASS sizes");
    }
    {
        // A synthetic GPU: fixed part plus a part that follows the pixels.
        const auto settle=[](double fixed,double pixels,int fps,int most,int& moves) {
            InnerScale s;s.reset(most);moves=0;
            for(int i=0;i<60*fps;++i) {
                const double p=s.percent()/100.;
                const double ms=fixed+pixels*p*p;
                if(s.sample(ms,std::max(ms,1000./fps)/1000.,fps))++moves;
            }
            return s.percent();
        };
        int moves=0;
        assert(settle(2,8,60,100,moves)==100 && moves==0);
        const int mid=settle(4,18,60,100,moves);
        assert(mid<100 && mid>=70 && 4+18*mid*mid/1.e4<1000./60 && moves<=5);
        assert(settle(30,60,60,100,moves)==50 && moves<=10);
        assert(settle(1,3,120,50,moves)==50 && moves==0);
        // Recovers after a heavy place, slowly.
        InnerScale s;s.reset(100);
        for(int i=0;i<600;++i)s.sample(24,.024,60);
        const int low=s.percent();assert(low==50);
        for(int i=0;i<120;++i)s.sample(4,1./60,60);
        assert(s.percent()==low);
        for(int i=0;i<60*60;++i)s.sample(4,1./60,60);
        assert(s.percent()==100);
        InnerScale q;q.reset(100);
        assert(!q.sample(50,.02,0) && !q.sample(-1,.02,60) && !q.sample(9999,.02,60) && q.percent()==100);
        puts("PASS inner scale");
    }
    {
        using E=DisplayWatch::Event;
        DisplayWatch w;Display a{1,1440,900,1440,790,200,60,1},b{2,1920,1080,1920,1000,200,60,2};
        assert(w.look({},0)==E::None && w.look(a,1)==E::None && w.look(a,2)==E::None);
        assert(w.look(b,3)==E::Changed && w.look(b,3.5)==E::None && w.look(a,3.8)==E::None && w.look(a,4.5)==E::None);
        assert(w.look(a,4.9)==E::Settled && w.look(a,6)==E::None);
        auto dock=a;dock.roomH=850;assert(w.look(dock,7)==E::None);
        auto plug=a;plug.screens=2;assert(w.look(plug,8)==E::Changed && w.look({},8.2)==E::None && w.look(plug,9.1)==E::Settled);
        puts("PASS display watch");
    }
}
