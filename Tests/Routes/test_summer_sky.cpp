// Standalone C++17 smoke test for the panoramic sky and cosmetic variation.
#include "../../Source/OTGame/Private/Drive/SummerSky.h"
#include "../../Source/OTGame/Private/Drive/VisualReviewPolicy.h"
#include <cassert>
#include <cstdio>
int main(){
    using ot::summer::pixel;
    int blue=0,white=0;
    for(int y=0;y<768;++y){
        const float v=(y+.5f)/768;
        const auto a=pixel(0,v),b=pixel(1,v);
        assert(a.r==b.r && a.g==b.g && a.b==b.b);
        for(int x=0;x<1536;x+=8){
            const auto c=pixel((x+.5f)/1536,v);
            if(c.b>c.r+90)++blue;
            if(c.r>220 && c.g>220 && c.b>220)++white;
        }
    }
    assert(blue>10000 && white>1000);
    int repeated=0;
    for(int i=0;i<10000;++i){
        const float n=ot::scenery::review::detail(i,1,150);
        assert(n>=0.f && n<1.f);
        repeated+=n==ot::scenery::review::detail(i+997,1,150);
    }
    assert(repeated<2);
    std::printf("panorama seam 768 rows OK, blue=%d, bright cloud=%d, lag997 repeats=%d\n",blue,white,repeated);
}
