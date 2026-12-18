#include "CabControl.h"
#include <iostream>
using namespace ot::game;
int main() {
    CabControl cab;
    int passed=0,failed=0;
    auto check=[&](bool ok,const char* name){
        std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n'; ok?++passed:++failed;
    };
    auto act=[&](bool c=false,bool r=false,float x=0.f,float y=0.f) {
        return cab.update(c,r,x,y,1.f/60.f);
    };
    check(cab.mode==CabMode::Normal,"normal first");
    check(act(true)&&cab.mode==CabMode::Zoom,"C zoom");
    check(act(false,true)&&cab.mode==CabMode::Clear,"R3 no console");
    check(act(true,true)&&cab.mode==CabMode::Normal,"coincident edges once");
    act();
    check(act(false,false,0,1)&&cab.mode==CabMode::Zoom,"up");
    for(int i=0;i<100;++i)act(false,false,0,1);
    check(cab.mode==CabMode::Zoom,"held axis does not repeat");
    check(!act(false,false,0,.6f)&&!act(false,false,0,.96f),"hysteresis");
    act();
    check(act(false,false,0,-.9f)&&cab.mode==CabMode::Normal,"down");
    act();
    check(!act(false,false,.18f,.22f)&&cab.yaw==0,"dead zone");
    check(!act(false,false,1,1)&&cab.yaw>0,"diagonal look");
    for(int i=0;i<120;++i)act(false,false,-1,0);
    check(cab.yaw>=-46.f&&cab.yaw<-45.f,"look left limited");
    for(int i=0;i<90;++i)act();
    check(std::abs(cab.yaw)<.001f,"look re-centers");
    cab.resetLook();
    check(!act(false,false,0,1),"focus resume with stick held");
    check(act(false,true,0,-1)&&cab.mode==CabMode::Zoom,"R3 priority");
    std::cout<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
