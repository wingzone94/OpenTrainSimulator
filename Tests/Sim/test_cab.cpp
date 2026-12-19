#include "CabControl.h"
#include "MasterController.h"
#include "Sim/CouplingApproach.h"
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
    check(handle.input(true,false,true,1.,1.).power==.2,"arrows only during coupling");
    check(key(false,true,true).power==0 && key(false,true,true).brake==.125,"down through neutral to brake");
    auto position=[&](){return handle.indication(true,false,1.,1.);};
    handle.release();
    check(!position().power.step && !position().brake.step,"neutral and release");
    for(int step=1;step<=MasterController::PowerSteps;++step){
        key(true);
        check(position().power.step==step && !position().brake.step,"power scale");
    }
    handle.release();
    for(int step=1;step<=MasterController::BrakeSteps;++step){
        key(false,true);
        check(!position().power.step && position().brake.step==step,"brake scale");
    }
    const auto automatic=handle.indication(true,true,.59375,0.);
    check(automatic.power.step==-1 && automatic.power.percent==59 && !automatic.brake.step,"auto replaces key");
    check(handle.indication(true,true,0.,.875).brake.step==7,"replayed B7");
    handle.input(false,false,false,.41,.273);
    check(position().brake.step==-1 && position().brake.percent==27 && !position().power.step,"pedal between detents");
    handle.input(false,false,false,1.,0.);
    check(position().power.step==5 && position().power.percent==100 && !position().brake.step,"continuous full power");
    handle.input(false,false,false,0.,1.);
    check(position().brake.step==8 && !position().power.step,"continuous full brake");
    check(!handle.indication(false,true,.2,.4).brake.step && !handle.indication(false,false,0.,0.).brake.step,
        "focus or pause clears indications");
    handle.release();
    check(!position().power.step && !position().brake.step,"no stale percentage after release");
    check(MasterController::Axis::read(.0001,8).percent==1 && MasterController::Axis::read(.999,5).percent==99,
        "live analog input cannot round to off or full");
    using A=ot::sim::CouplingApproach;
    using R=A::Result;
    A still;
    for(int i=0;i<899;++i) still.step(0,0);
    check(still.metres()==8. && still.result==R::Closing,"one tick left");
    still.step(0,0);
    still.step(1,0);
    check(still.ticks==900 && still.result==R::Timeout && !still.score(),"timeout locks controls");
    A rush;
    while (!rush.failed() && rush.gap) rush.step(1,0);
    check(!rush.gap && rush.result==R::TooFast && !rush.score(),"high impact");
    A slow;
    for(int i=0;i<60;++i) slow.step(.2,0);
    for(int i=0;i<60;++i) slow.step(0,1);
    check(!slow.speed && slow.metres()>7 && slow.metres()<8,"stops short without reversing");
    for(int i=0;i<300;++i) slow.step(.2,0);
    while(slow.result==R::Closing) slow.step(0,0);
    check(slow.score()>0 && !slow.gap && slow.ticks<900,"restart and coast");
    A last;
    last.ticks=899;last.gap=66666;last.speed=66686;
    last.step(0,0);
    check(last.ticks==900 && last.result==R::Joined && last.score()==1,"last tick below threshold");
    check(slow.score()>last.score(),"smaller impact improves score");
    A above;
    above.gap=66667;above.speed=66687;
    above.step(0,0);
    check(above.result==R::TooFast,"first speed above threshold");
    std::cout<<passed<<" passed, "<<failed<<" failed\n";
    return failed?1:0;
}
