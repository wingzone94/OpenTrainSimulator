#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace ot::game {
// Visual approximation in metres. +X runs from the first nose to the
// second. The Idle shell returns up to 0.33 m at the top of its door.
// Set the ends inside the curved return, not at the coupler tips.
inline constexpr float sunriseInset=.37f;
inline constexpr int sunriseStepBase=2000;

template<class Emit>
void sunrisePassage(float progress,Emit emit){
    const float p=std::clamp(progress,0.f,1.f);
    const float from=-sunriseInset;
    const float span=.12f+(2.f*sunriseInset-.12f)*p;
    const float end=from+span;
    // Open-bottom hoops. Two shared materials for rubber and brightwork.
    auto hoop=[&](int material,float x,float depth,float radius,float gauge){
        for(int side:{-1,1})
            emit(material,x,side*radius,2.096f,depth,gauge,1.894f,0.f);
        emit(material,x,0.f,3.043f,depth,2.f*radius+gauge,gauge,0.f);
    };
    // Fixed side returns around the flexible bellows. The closed cab
    // lettering spans +/-0.6225 m and the inner lens starts at 0.732 m.
    // Seat the returns behind the skin at both ends of the curved door.
    for(int face:{-1,1})for(int side:{-1,1}){
        emit(0,face*.258f,side*.557f,2.097f,.180f,.222f,1.926f,0.f);
        emit(1,face*.181f,side*.649f,2.097f,.034f,.041f,1.917f,0.f);
    }
    hoop(0,from+.5f*span,span,.448f,.035f);
    // Each outer fold has two sloping faces. As the train latches, unfold
    // along the axis without widening the rubber into the lamps.
    const float dx=span/14.f,dy=.037f;
    const float angle=std::atan2(dy,dx)*57.2957795f;
    const float panel=std::sqrt(dx*dx+dy*dy);
    for(int i=0;i<14;++i){
        const float x=from+dx*(i+.5f);
        for(int side:{-1,1})
            emit(0,x,side*.4715f,2.096f,panel,.012f,1.894f,side*(i%2?-angle:angle));
    }
    for(int i=0;i<7;++i)
        emit(0,from+(i+.5f)*span/7.f,0.f,3.065f,.056f*span,.975f,.038f,0.f);
    hoop(1,end-.013f,.026f,.476f,.045f);
    if(p>.62f){
        const float foot=(p-.62f)/.38f*(2.f*sunriseInset);
        emit(1,from+.5f*foot,0.f,1.157f,foot,.923f,.032f,0.f);
    }
}
}
