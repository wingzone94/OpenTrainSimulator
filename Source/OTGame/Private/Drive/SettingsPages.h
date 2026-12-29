#pragma once
#include "GraphicsSettings.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

// The system settings, split over four pages so that no list is longer than
// the panel. A row keeps its number on every page; tests and saves rely on it.
namespace ot::settings {
enum Row {
    HudPlace=0,Quality=1,Resolution=2,Inner=3,Distance=4,Shadow=5,Reflection=6,Smooth=7,Texture=8,Rain=9,Plants=10,
    Sync=11,Cap=12,MapInk=13,Units=14,Voice=15,Measure=16,Wheel=17,Incident=18,NavInk=19,English=20,Bright=21,
    InkHue=22,InkSat=23,InkVal=24,Screen=25,AutoInner=26,Goal=27,HoldOnChange=28,ReadLimit=29,Radio=30,Pointing=31,RowCount=32
};
struct Page {
    const char* name;
    int rows[8];
    int count;
};
inline constexpr Page Pages[]={
    {"画面",      {Goal,Resolution,Inner,AutoInner,Cap,Screen,Sync,HoldOnChange},8},
    {"画質",      {Quality,Distance,Shadow,Reflection,Smooth,Texture,Rain,Plants},8},
    {"ナビ・表示",{HudPlace,MapInk,Units,English,Bright,NavInk},6},
    {"運転・音",  {Voice,Radio,Pointing,ReadLimit,Wheel,Incident,Measure},7}
};
inline constexpr int PageCount=int(sizeof(Pages)/sizeof(Pages[0]));
inline int pageOf(int row) {
    if(row>=InkHue && row<=InkVal)return 2;
    for(int p=0;p<PageCount;++p)for(int i=0;i<Pages[p].count;++i)if(Pages[p].rows[i]==row)return p;
    return 0;
}
// Colour sliders follow the last navigator row while a custom set is chosen.
inline int rowsOn(int page,bool custom) {return Pages[page].count+(page==2 && custom?3:0);}
inline int rowAt(int page,int index) {return index<Pages[page].count?Pages[page].rows[index]:InkHue+index-Pages[page].count;}
inline int indexOf(int row) {
    const int p=pageOf(row);
    if(row>=InkHue && row<=InkVal)return Pages[p].count+row-InkHue;
    for(int i=0;i<Pages[p].count;++i)if(Pages[p].rows[i]==row)return i;
    return 0;
}
inline int step(int row,int delta,bool custom) {
    const int p=pageOf(row),n=rowsOn(p,custom);
    return rowAt(p,((indexOf(row)+delta)%n+n)%n);
}
inline int turnPage(int row,int delta) {return rowAt(((pageOf(row)+delta)%PageCount+PageCount)%PageCount,0);}

// Panel in 1280x720 units, shared by the picture and the pointer.
struct Panel {
    static constexpr float Wide=860,High=608,TabX=24,TabY=54,TabW=200,TabH=34,TabGap=4;
    static constexpr float ListX=20,ListY=102,RowH=44,SideX=502,SideY=102,SideW=338,HintY=508;
    static constexpr float OkX=560,NoX=704,ButtonY=12,ButtonW=136,ButtonH=32;
    static bool side(int page) {return page==0 || page==2;}
    static float listW(int page) {return side(page)?462.f:820.f;}
};
enum class Touch {None,Tab,Row,Less,More,Accept,Close};
struct Hit {Touch what=Touch::None;int index=0;};
// x and y start at the left top corner of the panel.
inline Hit touch(int page,float x,float y) {
    using P=Panel;
    if(y>=P::ButtonY && y<P::ButtonY+P::ButtonH) {
        if(x>=P::OkX && x<P::OkX+P::ButtonW)return {Touch::Accept,0};
        if(x>=P::NoX && x<P::NoX+P::ButtonW)return {Touch::Close,0};
        return {};
    }
    if(y>=P::TabY && y<P::TabY+P::TabH) {
        const int i=int(std::floor((x-P::TabX)/(P::TabW+P::TabGap)));
        if(i>=0 && i<PageCount && x-P::TabX-i*(P::TabW+P::TabGap)<P::TabW)return {Touch::Tab,i};
        return {};
    }
    const float wide=P::listW(page);
    const int i=int(std::floor((y-P::ListY)/P::RowH));
    if(x<P::ListX || x>=P::ListX+wide || y<P::ListY || i>=Pages[page].count)return {};
    // The value sits in the right half, between its two arrows.
    const float from=x-P::ListX-wide*.46f;
    if(from<0)return {Touch::Row,i};
    return {from<wide*.27f?Touch::Less:Touch::More,i};
}

// Ready-made targets. Each names what leaves the game, not what is drawn
// inside: the inner picture is enlarged by temporal upsampling.
struct Target {
    const char* name;
    int resolution,fps,inner;
};
inline constexpr Target Targets[]={
    {"720p  30 fps",0,30,100},{"1080p  60 fps",2,60,70},{"1440p  60 fps",3,60,60},
    {"1440p  120 fps",3,120,50},{"4K  60 fps",4,60,50}
};
inline constexpr int TargetCount=int(sizeof(Targets)/sizeof(Targets[0]));
inline int targetOf(const FOTGraphicsSettings& g) {
    for(int i=0;i<TargetCount;++i)
        if(g.Resolution==Targets[i].resolution && g.MaxFps==Targets[i].fps && g.AutoInner)return i;
    return -1;
}
inline void aim(FOTGraphicsSettings& g,int target) {
    const auto& t=Targets[std::clamp(target,0,TargetCount-1)];
    g.Resolution=t.resolution;g.MaxFps=t.fps;g.ScreenPercentage=t.inner;
    g.AutoInner=true;g.AntiAliasing=2;g.VSync=false;
}
inline constexpr int Caps[]={30,60,120,0};
inline int nextCap(int fps,int delta) {
    int at=0;
    for(int i=0;i<4;++i)if(Caps[i]==fps)at=i;
    return Caps[(at+delta+4)%4];
}
// Enlarging without the temporal pass only blurs, so the two go together.
inline bool upsamples(const FOTGraphicsSettings& g) {return g.AntiAliasing==2 && g.ScreenPercentage<100;}

struct Extent {int x=0,y=0;};
// Pixels that leave the game. A window keeps 16:9; the full screen keeps the
// chosen height and takes the shape of the display, so nothing is stretched.
inline Extent outputPixels(int index,bool full,int screenW,int screenH) {
    const auto& r=OTResolutions[std::clamp(index,0,4)];
    if(!full || screenW<=0 || screenH<=0)return {r[0],r[1]};
    return {int(std::lround(double(r[1])*screenW/screenH/2.))*2,r[1]};
}
// Window size in points: never larger than the desktop it stands on.
inline Extent windowPoints(int index,int roomW,int roomH) {
    const auto& r=OTResolutions[std::clamp(index,0,4)];
    if(roomW<=0 || roomH<=0)return {r[0],r[1]};
    const double k=std::min({1.,double(roomW)/r[0],double(roomH)/r[1]});
    return {int(r[0]*k/2.)*2,int(r[1]*k/2.)*2};
}
// Millions of pixels per second that a choice asks for.
inline double load(int w,int h,int percent,int fps) {
    return double(w)*h*percent*percent/1.e4*(fps?fps:60)/1.e6;
}

// Holds the chosen frame rate by drawing fewer pixels inside. It looks at a
// window of GPU times, moves one step at a time and waits after each move.
class InnerScale {
public:
    static constexpr int Least=50,Step=5;
    void reset(int most) {limit=std::clamp(most,Least,100);now=limit;clear();calm=0;}
    int percent() const {return now;}
    int ceiling() const {return limit;}
    // Returns true when the percentage changed.
    bool sample(double gpuMs,double dt,int fps) {
        if(fps<=0 || !(gpuMs>0.) || gpuMs>1000. || !(dt>0.) || dt>1.)return false;
        sum+=gpuMs;++count;time+=dt;
        if(time<1. || count<12)return false;
        const double mean=sum/count,budget=1000./fps;
        clear();
        if(mean>.93*budget && now>Least) {
            // A large overrun may take two steps, never more.
            now=std::max(Least,now-(mean>1.25*budget?2*Step:Step));
            calm=0;return true;
        }
        const double up=double(now+Step)/now;
        if(now<limit && mean*up*up<.78*budget) {
            if(++calm<3)return false;
            now=std::min(limit,now+Step);calm=0;return true;
        }
        calm=0;
        return false;
    }
private:
    void clear() {sum=0;time=0;count=0;}
    double sum=0,time=0;
    int count=0,now=100,limit=100,calm=0;
};

// What the window stands on. Any difference counts as another display.
struct Display {
    std::uint32_t id=0;
    int width=0,height=0;   // points
    int roomW=0,roomH=0;    // points left for a window
    int scale=100;          // backing pixels per 100 points
    int hertz=0,screens=0;
    int drawW=0,drawH=0;     // pixels of the layer that is shown
    bool known() const {return width>0 && height>0;}
    bool same(const Display& o) const {
        return id==o.id && width==o.width && height==o.height && scale==o.scale && screens==o.screens;
    }
};
class DisplayWatch {
public:
    enum class Event {None,Changed,Settled};
    // Changed fires once at the first difference, Settled one quiet second
    // later, when it is safe to size the window again.
    Event look(const Display& d,double now) {
        if(!d.known())return Event::None;
        if(!last.known()) {last=d;return Event::None;}
        if(!last.same(d)) {
            last=d;since=now;
            if(moving)return Event::None;
            moving=true;return Event::Changed;
        }
        if(moving && now-since>=1.) {moving=false;return Event::Settled;}
        return Event::None;
    }
    const Display& current() const {return last;}
private:
    Display last;
    double since=0;
    bool moving=false;
};
} // namespace ot::settings
