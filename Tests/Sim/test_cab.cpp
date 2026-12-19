#include "CabControl.h"
#include "MasterController.h"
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
    MasterController handle;
    auto key=[&](bool up=false,bool down=false,bool joining=false) {
        return handle.input(up,down,joining,0.,0.);
    };
    check(key(true).power==.2 && key().power==.2,"P1 latched");
    for (int n=0;n<8;++n) key(true);
    check(handle.notch==5 && key().power==1.,"power limit");
    check(key(false,true).power==.8,"down backs off power");
    for (int n=0;n<4;++n) key(false,true);
    check(!key().power && !key().brake,"neutral");
    check(key(false,true).brake==.125 && key().brake==.125,"B1 latched");
    for (int n=0;n<9;++n) key(false,true);
    check(handle.notch==-8 && key().brake==1.,"brake limit");
    check(key(true).brake==.875,"up backs off brake");
    check(!key(true,true).brake && !handle.notch,"opposite edges cancel");
    key(true);
    auto pedal=handle.input(false,false,false,.85,.23);
    check(!pedal.power && pedal.brake==.23 && !handle.notch,"analog braking takes priority");
    key(true);
    auto action=key(true,false,true);
    check(action.join && !action.retry && !action.power && !handle.notch,"up couples without power");
    action=key(false,true,true);
    check(!action.join && action.retry && !action.brake,"down retries without brake");
    check(!key(false,false,true).join && !key(true,true,true).retry && !key(true,true,true).join,"no unrelated join");
    check(!CouplingGauge::at(112,120,6).ready && CouplingGauge::at(113,120,6).ready,"leading acceptance edge");
    check(CouplingGauge::at(125,120,6).ready && !CouplingGauge::at(126,120,6).ready,"trailing acceptance edge");
    check(CouplingGauge::at(119,120,6).metres==0 && CouplingGauge::at(59,120,6).metres==.5,"scaled gap");
    check(CouplingGauge::at(0,0,0).fraction==0 && !CouplingGauge::at(0,0,0).ready,"zero-duration event");
    std::cout<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
