#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// One moving pictogram for each kind of incident, drawn for this game. Shapes
// are distances on a 48 unit square, so every size on screen gets smooth edges.
// Order as in game::Disruption::Kind. Each loop ends where it began, and none
// of them flashes: the motion is slow and only parts of a sign change.
namespace ot::incident {
constexpr int IconKinds=16,IconFrames=24;
constexpr double IconLoop=2.; // seconds
constexpr float IconUnits=48.f;
inline int iconFrame(double seconds) {
    if(!(seconds>0.))return 0;
    return std::min(IconFrames-1,int(std::fmod(seconds,IconLoop)/IconLoop*IconFrames));
}
struct Ink {
    enum Form { Line, Disc, Arc, Slab, Tri } form;
    float a,b,c,d,w;        // Line: two ends, width. Disc: centre, radius. Slab: corners, rounding.
    float span=0.f,h=0.f;   // Arc: centre, radius, middle angle, width; half the opening. Tri: a..span
    float tone=1.f;         // how solid it is
    bool cut=false;
};
inline float inkSegment(float x,float y,float a,float b,float c,float d) {
    const float u=c-a,v=d-b,q=u*u+v*v,t=q>0.f?std::clamp(((x-a)*u+(y-b)*v)/q,0.f,1.f):0.f;
    return std::hypot(x-a-t*u,y-b-t*v);
}
inline float inkDistance(const Ink& k,float x,float y) {
    switch(k.form) {
    case Ink::Line:return inkSegment(x,y,k.a,k.b,k.c,k.d)-k.w*.5f;
    case Ink::Disc:return std::hypot(x-k.a,y-k.b)-k.c;
    case Ink::Arc: {
        // Angles run clockwise on the screen from three o'clock.
        constexpr float Turn=3.14159265f/180.f;
        const float m=k.d*Turn,s=k.span*Turn,u=x-k.a,v=y-k.b;
        const float along=u*std::cos(m)+v*std::sin(m),off=std::fabs(v*std::cos(m)-u*std::sin(m));
        if(std::atan2(off,along)<=s)return std::fabs(std::hypot(u,v)-k.c)-k.w*.5f;
        return std::hypot(along-k.c*std::cos(s),off-k.c*std::sin(s))-k.w*.5f;
    }
    case Ink::Slab: {
        const float r=k.w,hx=(k.c-k.a)*.5f-r,hy=(k.d-k.b)*.5f-r;
        const float u=std::fabs(x-(k.a+k.c)*.5f)-hx,v=std::fabs(y-(k.b+k.d)*.5f)-hy;
        return std::hypot(std::max(u,0.f),std::max(v,0.f))+std::min(std::max(u,v),0.f)-r;
    }
    case Ink::Tri: {
        const float px[]={k.a,k.c,k.w},py[]={k.b,k.d,k.span};
        float near=1.e3f;int left=0,right=0;
        for(int i=0;i<3;++i) {
            const int j=(i+1)%3;
            near=std::min(near,inkSegment(x,y,px[i],py[i],px[j],py[j]));
            ((px[j]-px[i])*(y-py[i])-(py[j]-py[i])*(x-px[i])>0.f?left:right)++;
        }
        return (left==0 || right==0?-near:near)-.5f;
    }
    }
    return 1.e3f;
}
// The shapes of a sign at p, from 0 to 1 through its loop.
inline std::vector<Ink> inks(int kind,float p) {
    using V=std::vector<Ink>;
    constexpr float Round=6.2831853f;
    const auto wave=[&](float shift,float times=1.f){return std::sin(Round*(p*times+shift));};
    const auto rise=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3.f-2.f*x);};
    const auto line=[](float a,float b,float c,float d,float w,float tone=1.f,bool cut=false){return Ink{Ink::Line,a,b,c,d,w,0.f,0.f,tone,cut};};
    const auto disc=[](float x,float y,float r,float tone=1.f,bool cut=false){return Ink{Ink::Disc,x,y,r,0.f,0.f,0.f,0.f,tone,cut};};
    const auto arc=[](float x,float y,float r,float mid,float w,float half,float tone=1.f){return Ink{Ink::Arc,x,y,r,mid,w,half,0.f,tone,false};};
    const auto slab=[](float a,float b,float c,float d,float r,float tone=1.f,bool cut=false){return Ink{Ink::Slab,a,b,c,d,r,0.f,0.f,tone,cut};};
    const auto tri=[](float a,float b,float c,float d,float e,float f,float tone=1.f){return Ink{Ink::Tri,a,b,c,d,e,f,0.f,tone,false};};
    const auto cloud=[&](V& out,float x){
        for(const auto& k:{disc(16+x,16,7.f),disc(25+x,12.5f,8.5f),disc(33.5f+x,16.5f,6.5f),slab(9+x,14,40+x,23,4.5f)})out.push_back(k);
    };
    switch(kind) {
    case 0: { // Protection radio: waves leave the mast on both sides.
        V out{disc(24,17,3.6f),line(24,18,24,42,3.4f),line(24,28,16,42,3.2f),line(24,28,32,42,3.2f)};
        for(int i=0;i<2;++i) {
            const float tone=.28f+.72f*rise(.5f+.75f*std::sin(Round*(p-.25f*float(i))));
            for(const float side:{0.f,180.f})out.push_back(arc(24,17,10+7.5f*float(i),side,3.4f,46,tone));
        }
        return out;
    }
    case 1: { // Crossing button: crossbuck, the lamps take turns.
        V out{line(24,14,24,44,4.2f),line(10,6,38,22,5.f),line(38,6,10,22,5.f),line(13,32,35,32,3.4f),disc(12,32,6.4f),disc(36,32,6.4f)};
        const float left=rise(.5f+1.2f*wave(0.f));
        out.push_back(disc(12,32,4.f,left,true));out.push_back(disc(36,32,4.f,1.f-left,true));
        return out;
    }
    case 2: { // Animal: a deer walking.
        const float s=3.2f*wave(0.f),b=.7f*wave(.1f,2.f);
        return {line(15,26,29,26,9.5f),line(12.5f,27,12.5f-s,42,3.1f),line(16.5f,28,16.5f+s,42,3.1f),line(27.5f,28,27.5f-s,42,3.1f),line(31.5f,27,31.5f+s,42,3.1f),
            line(30,25,35,16+b,5.6f),line(35,15.5f+b,41.5f,18+b,4.8f),line(34,13+b,30,4+b,2.3f),line(32,9+b,25.5f,8+b,2.3f),
            line(36,13+b,39,4+b,2.3f),line(37.4f,9+b,42.5f,7.5f+b,2.3f),line(10.5f,24,7,20.5f-b,3.f)};
    }
    case 3: { // Earthquake: a cracked house shakes on a moving ground.
        const float s=1.7f*wave(0.f,3.f);
        V out{line(24+s,8,9.5f+s,20,4.f),line(24+s,8,38.5f+s,20,4.f),slab(12+s,19,36+s,34.f,1.f),line(24+s,12,14+s,20.3f,7.f),line(24+s,12,34+s,20.3f,7.f),slab(18+s,16,30+s,24,1.f),
            line(26.5f+s,9,21+s,18,2.7f,1,true),line(21+s,18,27.5f+s,24,2.7f,1,true),line(27.5f+s,24,22+s,36,2.7f,1,true)};
        for(int i=0;i<12;++i) {
            const auto y=[&](float x){return 41.f+2.1f*std::sin(Round*(x/13.f-p));};
            const float x=5.f+3.17f*float(i);out.push_back(line(x,y(x),x+3.17f,y(x+3.17f),3.f));
        }
        return out;
    }
    case 4: { // Speed restriction in wind: gusts blow past.
        const float a=1.3f*wave(0.f),b=2.4f*wave(.33f),c=2.4f*wave(.66f);
        return {line(6-a,17,19+a,17,3.8f),arc(19+a,11.5f,5.5f,-35,3.8f,125),line(6-b,25.5f,34+b,25.5f,3.8f),arc(34+b,19,6.5f,-35,3.8f,125),
            line(9-c,34,27+c,34,3.8f),arc(27+c,39,5,35,3.8f,125)};
    }
    case 5: { // Train ahead: the one behind closes up, then waits.
        const float s=5.f*(rise(p/.45f)-rise((p-.75f)/.25f));
        V out;
        for(const float x:{2.5f+s,28.f}) {
            for(const auto& k:{slab(x,11,x+17,27,3.f),slab(x+3,15,x+7.5f,20,.8f,1,true),slab(x+9.5f,15,x+14,20,.8f,1,true),disc(x+5,29,2.7f),disc(x+12,29,2.7f)})out.push_back(k);
        }
        for(const auto& k:{line(4+s,39,20+s,39,3.6f),line(14.5f+s,34.5f,20+s,39,3.6f),line(14.5f+s,43.5f,20+s,39,3.6f),line(33.5f,34,33.5f,44,3.8f)})out.push_back(k);
        return out;
    }
    case 6: { // Signal: which lamp is lit is being asked.
        V out{slab(14,3,34,35,8.f),line(24,34,24,44,4.4f),line(16.5f,44,31.5f,44,3.6f)};
        for(int i=0;i<3;++i) {
            const float lit=rise(1.6f*std::cos(Round*(p-float(i)/3.f)));
            out.push_back(disc(24,11+8.5f*float(i),2.3f+1.6f*lit,.45f+.55f*lit,true));
        }
        return out;
    }
    case 7: { // Injury: a person, and help that beats like a pulse.
        const float r=3.9f+2.7f*rise(.5f+.7f*wave(0.f,2.f));
        return {disc(17,12,6.4f),slab(5.5f,21,28.5f,50,8.f),slab(4,42,30,52,0.f,1,true),
            line(37.5f,15.5f-r,37.5f,15.5f+r,5.6f),line(37.5f-r,15.5f,37.5f+r,15.5f,5.6f)};
    }
    case 8: { // Wind over the limit: the cups of the anemometer spin.
        V out{line(24,17,24,43,4.f),line(15,43.5f,33,43.5f,3.8f),disc(24,16,3.2f)};
        for(int i=0;i<3;++i) {
            const float t=Round*(p*2.f/3.f+float(i)/3.f),x=24+14.5f*std::cos(t),y=16+4.6f*std::sin(t),r=4.5f+.8f*std::sin(t);
            out.push_back(line(24,16,x,y,2.6f));out.push_back(disc(x,y,r));
        }
        const float s=2.f*wave(0.f);
        out.push_back(line(5+s,30,15+s,30,3.f));out.push_back(line(33-s,30,43-s,30,3.f));
        return out;
    }
    case 9: { // Rain over the limit: it falls and the water stands.
        V out;cloud(out,0.f);
        for(int i=0;i<4;++i) {
            float q=p*2.f+float(i)*.37f;q-=std::floor(q);
            const float x=14+7.5f*float(i),y=26.5f+7.5f*q,tone=rise(q*5.f)*rise((1.f-q)*5.f);
            out.push_back(line(x,y,x-1.6f,y+4.f,3.f,tone));
        }
        // The water below it moves on.
        for(int i=0;i<12;++i) {
            const auto level=[&](float x){return 42.2f+1.5f*std::sin(Round*(x/12.67f-p));};
            const float x=5.f+3.17f*float(i);out.push_back(line(x,level(x),x+3.17f,level(x+3.17f),3.6f));
        }
        return out;
    }
    case 10: { // Lightning: one stroke comes down, stays and fades.
        V out;cloud(out,0.f);
        const float down=rise(p/.2f),tone=.45f+.55f*down*(1.f-rise((p-.72f)/.28f)),reach=2.f*wave(0.f);
        out.push_back(slab(17.5f,20,34,24.5f,0.f,1,true));
        out.push_back(tri(27,20,17,33,25,33,tone));out.push_back(tri(31,20,25,33,27,20,tone));
        out.push_back(tri(22,31,32,31,20,45,tone));
        out.push_back(line(8-reach*.4f,40,13,37.5f,3.f,tone));out.push_back(line(35,37.5f,40+reach*.4f,40,3.f,tone));
        return out;
    }
    case 11: { // Emergency stop button: a finger presses it.
        const float s=3.2f*(rise((p-.15f)/.18f)-rise((p-.6f)/.25f)),tone=rise((s-1.6f)/1.6f);
        V out{slab(4,8,11,41,2.f),slab(10,19,17,30,0.f),slab(16.5f-s,14,23-s,35,3.f),
            line(28.5f-s,24.5f,40-s,24.5f,6.2f),slab(34-s,21,44.2f,38,4.f),line(37-s,33,33.5f-s,30.5f,4.6f)};
        for(const auto& k:{line(18,9.5f,20.5f,5,2.8f,tone),line(24,11.5f,28.5f,8,2.8f,tone),line(18,39.5f,20.5f,44,2.8f,tone),line(24,37.5f,28.5f,41,2.8f,tone)})out.push_back(k);
        return out;
    }
    case 12: { // Dashing over a crossing: a car under the falling barrier.
        const float s=5.f*wave(-.25f),low=.5f-.5f*wave(-.25f),turn=(.12f+.38f*low);
        const float x=39,y=15,ex=x-31*std::cos(turn),ey=y-16*std::sin(turn);
        V out{line(41,13,41,43,4.4f),line(x,y,ex,ey,4.f),disc(41,15,4.2f)};
        const float c=19+s*.9f;
        for(const auto& k:{slab(c-12.5f,28,c+13,36.5f,3.f),slab(c-7.5f,21,c+6.5f,31,3.5f),slab(c-4.8f,23.7f,c-1.1f,28,.8f,1,true),slab(c+.9f,23.7f,c+4.2f,28,.8f,1,true),
            disc(c-6.5f,37.5f,4.f),disc(c+7,37.5f,4.f),disc(c-6.5f,37.5f,1.5f,1,true),disc(c+7,37.5f,1.5f,1,true)})out.push_back(k);
        out.push_back(slab(37,20,45,44.5f,0.f,1,true));out.push_back(line(41,13,41,43,4.4f));
        return out;
    }
    case 13: { // Stones on the rail: a wheel rolls up to them.
        const float s=3.f*wave(0.f),t=s/10.f;
        V out{line(4,36,44,36,4.f),slab(8,38,14,43.5f,.6f),slab(21,38,27,43.5f,.6f),slab(34,38,40,43.5f,.6f),
            disc(14.5f+s*.8f,23,10.8f),disc(14.5f+s*.8f,23,7.2f,1,true),disc(14.5f+s*.8f,23,2.6f)};
        for(int i=0;i<3;++i) {
            const float q=t+Round*float(i)/6.f,u=8.f*std::cos(q),v=8.f*std::sin(q);
            out.push_back(line(14.5f+s*.8f-u,23-v,14.5f+s*.8f+u,23+v,2.2f));
        }
        const float j=.5f*wave(.2f,2.f);
        out.push_back(slab(29.5f,27.6f,36.2f,33.2f,2.6f));out.push_back(slab(37.2f,28.4f,43.6f,33.2f,2.3f));
        out.push_back(slab(33.2f+j,21.4f,40.f+j,26.8f,2.6f));
        return out;
    }
    case 14: { // Vehicle inspection: a train front looked over by a lens.
        const float x=30+4.5f*wave(0.f),y=30+4.f*wave(.25f);
        V out{slab(6,4,34,34,5.f),slab(10.5f,9,18.6f,18,1.2f,1,true),slab(21.4f,9,29.5f,18,1.2f,1,true),disc(12,26.5f,2.4f,1,true),disc(28,26.5f,2.4f,1,true),
            line(11,35,7,42,3.2f),line(29,35,33,42,3.2f),line(7.5f,39.5f,32.5f,39.5f,2.8f)};
        out.push_back(disc(x,y,9.6f,1,true));out.push_back(line(x+5.6f,y+5.6f,x+10,y+10,7.2f,1,true));
        out.push_back(arc(x,y,6.4f,0,3.2f,180));out.push_back(line(x+5.f,y+5.f,x+9.6f,y+9.6f,4.2f));
        return out;
    }
    case 15: { // Platform doors: the leaves meet and part again.
        const float s=5.2f*(.5f-.5f*std::cos(Round*p));
        V out{slab(3.5f,9,10.5f,38,1.6f),slab(37.5f,9,44.5f,38,1.6f),slab(3.5f,40.5f,44.5f,44.5f,1.f)};
        for(const float side:{-1.f,1.f}) {
            const float in=24+side*(1.1f+s),far=24+side*(12.3f+s*.25f);
            out.push_back(slab(std::min(in,far),13,std::max(in,far),38,1.2f));
            const float a=in+side*2.6f,b=far-side*2.2f;
            out.push_back(slab(std::min(a,b),17,std::max(a,b),28,.4f,1,true));
        }
        const float tone=.35f+.65f*rise(.5f+.8f*wave(.25f));
        out.push_back(disc(7,5.6f,2.2f,tone));out.push_back(disc(41,5.6f,2.2f,tone));
        return out;
    }
    default:return {};
    }
}
// Coverage of an n by n picture, row by row from the top. Only the
// neighbourhood of a shape is visited.
inline std::vector<uint8_t> iconPicture(int kind,int n,float p=0.f) {
    std::vector<float> ink(size_t(n)*size_t(n),0.f);
    const float px=IconUnits/float(n);
    for(const auto& k:inks(kind,p)) {
        float x0=0.f,x1=IconUnits,y0=0.f,y1=IconUnits;
        const auto box=[&](float a,float b,float c,float d,float r){x0=std::min(a,c)-r;x1=std::max(a,c)+r;y0=std::min(b,d)-r;y1=std::max(b,d)+r;};
        if(k.form==Ink::Line)box(k.a,k.b,k.c,k.d,k.w*.5f);
        else if(k.form==Ink::Slab)box(k.a,k.b,k.c,k.d,0.f);
        else if(k.form==Ink::Disc)box(k.a,k.b,k.a,k.b,k.c);
        else if(k.form==Ink::Arc)box(k.a,k.b,k.a,k.b,k.c+k.w);
        const auto cell=[&](float v,int add){return std::clamp(int(std::floor(v/px))+add,0,n);};
        for(int j=cell(y0,-1);j<cell(y1,2);++j)for(int i=cell(x0,-1);i<cell(x1,2);++i) {
            const float c=k.tone*std::clamp(.5f-inkDistance(k,(float(i)+.5f)*px,(float(j)+.5f)*px)/px,0.f,1.f);
            auto& a=ink[size_t(j)*size_t(n)+size_t(i)];
            a=k.cut?std::min(a,1.f-c):std::max(a,c);
        }
    }
    std::vector<uint8_t> out(ink.size());
    std::transform(ink.begin(),ink.end(),out.begin(),[](float a){return uint8_t(std::lround(255.f*a));});
    return out;
}
} // namespace ot::incident
