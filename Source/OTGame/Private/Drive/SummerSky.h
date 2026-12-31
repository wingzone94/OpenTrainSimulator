#pragma once
#include <cmath>

// Spherical coordinates match the existing sky mesh. Periodic noise wraps
// across the horizon seam. No per-frame work or extra material passes.
namespace ot::summer {
inline float unit(float v){return v<0.f?0.f:v>1.f?1.f:v;}
inline float ease(float v){v=unit(v);return v*v*(3.f-2.f*v);}
inline float grid(int x,int y,int w){
    unsigned z=unsigned((x%w+w)%w)*0x9e3779b9u+unsigned(y)*0x85ebca6bu;
    z^=z>>16;z*=0x7feb352du;z^=z>>15;z*=0x846ca68bu;z^=z>>16;
    return float(z>>8)/16777216.f;
}
inline float value(float u,float v,int w){
    const float x=u*w,y=v*w;
    const int a=int(std::floor(x)),b=int(std::floor(y));
    const float f=ease(x-a),g=ease(y-b);
    return (grid(a,b,w)*(1-f)+grid(a+1,b,w)*f)*(1-g)
          +(grid(a,b+1,w)*(1-f)+grid(a+1,b+1,w)*f)*g;
}
inline float shape(float u,float v){
    float n=0.f;
    for(int k=0;k<5;++k)n+=(value(u,v*.167f,38<<k)-.5f)*(.5f/float(1<<k));
    const float outcrop=value(u,.15f,9);
    const float height=.075f+.39f*outcrop*outcrop+.09f*value(u,.33f,19);
    const float slope=1.f-std::abs(v-.13f)/.33f;
    // Offset, rounded lobes above a flatter shaded base.
    const int cell=int(std::floor(u*22.f));
    float bank=-1.f;
    for(int j=cell-1;j<=cell+1;++j){
        const float x=(u*22.f-j-.5f)*.2856f;
        const float radius=.05f+.135f*grid(j,17,22);
        const float dy=v-.073f-radius*.92f;
        const float d=radius-std::sqrt(x*x*.48f+dy*dy);
        if(d>bank)bank=d;
    }
    const float veil=(height-v)*1.54f+.22f*(value(u,v*.18f,24)-.55f)+.12f*slope-.092f;
    const float tower=bank*2.0f+.42f*(outcrop-.58f);
    return (veil>tower?veil:tower)+n*.56f;
}
struct RGB {unsigned char r,g,b;};
inline RGB pixel(float u,float v){
    const float h=(1.f-v)*1.76f-.19f;
    const float t=ease(std::sqrt(unit(h*2.4f)));
    const float zen=ease((h-.48f)/1.09f);
    float r=201.f-155.f*t,g=222.f-119.f*t,b=245.f-64.f*t;
    if(h>.012f && h<.76f){
        const float m=shape(u,h),a=ease((m+.027f)*17.f)*ease((h-.012f)*13.f)*ease((.76f-h)*6.f);
        if(a>0.f){
            const float slope=shape(u-.003f,h+.017f)-m;
            const float lit=unit(.17f+.48f*ease((h-.04f)*4.2f)-slope*2.7f+
                .24f*value(u,h*.16f,115)+.09f*(1.f-ease(m*9.f)));
            r+=(155.f+100.f*lit-r)*a;g+=(174.f+80.f*lit-g)*a;b+=(196.f+54.f*lit-b)*a;
        }
    }
    return {static_cast<unsigned char>(r-12.f*zen),static_cast<unsigned char>(g-22.f*zen),
            static_cast<unsigned char>(b-31.f*zen)};
}
}
