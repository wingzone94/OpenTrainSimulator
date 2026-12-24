#pragma once
#include <algorithm>
#include <cmath>

// Colours of the route navigator: the original set, a Vice City sunset, or
// one picked by the player. No engine types, shared by settings and drawing.
namespace ot::nav {
struct Rgb {float r=0.f,g=0.f,b=0.f;};
inline Rgb hsv(float h,float s,float v){
    h=std::fmod(std::fmod(h,360.f)+360.f,360.f)/60.f;
    const float c=v*s,x=c*(1.f-std::abs(std::fmod(h,2.f)-1.f)),m=v-c;
    const int k=int(h);
    const Rgb p=k==0?Rgb{c,x,0}:k==1?Rgb{x,c,0}:k==2?Rgb{0,c,x}:k==3?Rgb{0,x,c}:k==4?Rgb{x,0,c}:Rgb{c,0,x};
    return {p.r+m,p.g+m,p.b+m};
}
struct Theme {
    enum Kind { Initial, Vice, Custom };
    static constexpr int Kinds=3;
    int kind=Initial,hue=190,sat=80,val=95;
    Theme clean()const{
        return {kind<0 || kind>=Kinds?0:kind,std::clamp(hue,0,359),std::clamp(sat,0,100),std::clamp(val,20,100)};
    }
    bool operator==(const Theme& o)const{return kind==o.kind && hue==o.hue && sat==o.sat && val==o.val;}
    // Display (sRGB) colour of the picked point.
    Rgb picked(float turn=0.f)const{return hsv(float(hue)+turn,sat/100.f,val/100.f);}
    int key()const{return kind==Custom?3+hue+360*(sat+101*val):kind;}
};
// Map tile inks, 0..255 sRGB: ground, street, park, main road, water.
struct TileInk {Rgb ground,street,park,major,water;};
inline TileInk tileInk(const Theme& t){
    if(t.kind==Theme::Vice)return {{43,16,66},{112,56,128},{24,66,84},{232,96,120},{18,112,150}};
    if(t.kind==Theme::Custom){
        const auto ink=[&](float turn,float s,float v){
            const auto c=hsv(t.hue+turn,s*t.sat/100.f,v);return Rgb{255*c.r,255*c.g,255*c.b};};
        return {ink(0,.55f,.16f),ink(0,.40f,.38f),ink(-30,.45f,.24f),ink(18,.50f,.56f),ink(-14,.80f,.36f)};
    }
    return {{27,24,46},{74,64,104},{28,47,54},{134,82,116},{22,62,98}};
}
// Colour picker, in 1280x720 units from the left top corner of its panel.
struct Picker {
    static constexpr float Wide=338,High=392,SquareX=22,SquareY=52,SquareW=294,SquareH=150,HueY=214,HueH=20;
    enum Part { None, Square, Hue };
    static Part hit(float x,float y){
        if(x<SquareX || x>=SquareX+SquareW)return None;
        if(y>=SquareY && y<SquareY+SquareH)return Square;
        return y>=HueY && y<HueY+HueH?Hue:None;
    }
    // A drag may leave the field; it stays with the part where it began.
    static void drag(Theme& t,Part part,float x,float y){
        const float u=std::clamp((x-SquareX)/SquareW,0.f,1.f),v=std::clamp((y-SquareY)/SquareH,0.f,1.f);
        if(part==Hue)t.hue=std::min(359,int(std::lround(u*360.f)));
        if(part==Square){t.sat=int(std::lround(100*u));t.val=std::max(20,int(std::lround(100-80*v)));}
    }
};
} // namespace ot::nav
