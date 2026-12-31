#pragma once
#include <algorithm>
#include <vector>

namespace ot::game::area {
// Positions use logical HUD units. A measured caption is never centred
// over a marker, even when the marker is drawn later in the network.
struct LabelBox {
    float x,y,w,h;
    bool intersects(LabelBox b) const {
        return x<b.x+b.w && b.x<x+w && y<b.y+b.h && b.y<y+h;
    }
};
struct LabelSlot {
    LabelBox box{};
    int rows=0;
    bool valid=false;
};
struct LabelGrid {
    std::vector<LabelBox> taken;
    void marker(float x,float y,float r=12.f){
        taken.push_back({x-r,y-r,2*r,2*r});
    }
    bool available(LabelBox b)const{
        if(b.x<10 || b.x+b.w>1270 || b.y<60 || b.y+b.h>578)return false;
        for(auto t:taken)if(t.intersects(b))return false;
        return true;
    }
    LabelSlot accept(LabelBox b,int rows){
        taken.push_back(b);
        return {b,rows,true};
    }
    // Prefer the given side, then a shorter two-column label. Search on
    // both sides before displacing the text from the station centre.
    LabelSlot vertical(float x,float y,float cell,int letters,bool below){
        for(float dx:{0.f,7.f,-7.f,15.f,-15.f,24.f,-24.f,32.f,-32.f,43.f,-43.f}){
            for(int cols=1;cols<=(letters>=4?2:1);++cols){
                const int rows=(letters+cols-1)/cols;
                const float w=cell*cols+5,h=cell*rows+5;
                for(bool down:{below,!below}){
                    LabelBox b{x+dx-w*.5f,down?y+14:y-14-h,w,h};
                    if(available(b))return accept(b,rows);
                }
            }
        }
        return horizontal(x,y+(below?22.f:-22.f),cell*letters,cell);
    }
    LabelSlot horizontal(float x,float y,float w,float h){
        w+=6;h+=4;
        const float left=std::clamp(x-w*.5f,10.f,std::max(10.f,1270.f-w));
        const float top=std::clamp(y-h*.5f,60.f,std::max(60.f,578.f-h));
        for(int i=0;i<=32;++i)for(int j=0;j<=i;++j){
            const float dy=(i-j)*6.f,dx=j*7.f;
            for(int u=0;u<=(j>0);++u)for(int v=0;v<=(i!=j);++v){
                const LabelBox r{left+(u?dx:-dx),top+(v?dy:-dy),w,h};
                if(available(r))return accept(r,0);
            }
        }
        return {};
    }
};
}
