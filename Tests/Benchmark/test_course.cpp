#include "BenchCourse.h"
#include "BenchHealth.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstdlib>
static void check(bool b,const char* msg) {
    if(!b){std::cerr<<"FAIL "<<msg<<'\n';std::exit(1);}
}
int main() {
    using ot::bench::Course;
    using ot::bench::Health;
    using Stage=Course::Step;
    Course c;
    check(!c.load("[]") && !c.restart() && c.seek(2)==Stage::Failed,"missing route");
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_local.json");
    std::ostringstream body;
    body<<file.rdbuf();
    check(c.load(body.str()) && c.session()->automatic(),"fixture");
    check(c.seek(100)==Stage::Busy && c.tick()==100 && c.advance(.01)==Stage::Failed,"preparation only");
    c.clear();
    check(!c.session() && !c.restart(),"cancel");
    check(c.load(body.str()),"restart after cancel");
    std::string expected;
    std::uint64_t from=0,to=0;
    for(double fps:{24.,30.,60.,75.,120.,59.94}) {
        check(c.restart() && c.tick()==0 && c.position()==0,"new run");
        auto state=Stage::Busy;
        while(state==Stage::Busy)state=c.seek(3600);
        check(state==Stage::Ready && c.position()>=18460 && c.position()<=18460.05,"start");
        if(!from)from=c.tick();
        check(from==c.tick(),"always the same first tick");
        check(c.advance(0.)==Stage::Busy && c.tick()==from,"pending resize does not advance");
        int frames=0;
        do {
            state=c.advance(1./fps);
            ++frames;
        } while(state==Stage::Busy && frames<120000);
        check(state==Stage::Arrived && std::abs(c.position()-20050.)<.5,"finish station");
        if(!to)to=c.tick();
        check(c.tick()==to && std::abs(double(to-from)/60.-frames/fps)<1./fps+1.e-8,"fixed clock");
        if(expected.empty())expected=c.session()->save();
        check(c.session()->save()==expected,"identical automatic run bytes");
        std::cout<<fps<<" fps simulation only "<<from<<" -> "<<to<<" ticks "<<frames<<" frames\n";
    }
    check(c.advance(2.01)==Stage::Failed && c.advance(-1.)==Stage::Failed,"no catch up on freeze");
    Health h{100,1,12,1,1999.99};
    check(h.ok(),"boundary");
    for(auto p:{&h.cpuSpeed,&h.pressure,&h.thermal,&h.freePercent}) {
        auto old=*p;*p=-1;check(!h.ok(),"missing sensor");*p=old;
    }
    h.cpuSpeed=99;check(!h.ok(),"CPU");h.cpuSpeed=100;
    h.pressure=2;check(!h.ok(),"pressure");h.pressure=1;
    h.freePercent=11;check(!h.ok(),"memory");h.freePercent=61;
    h.thermal=2;check(!h.ok(),"thermal");h.thermal=0;
    h.delayMs=2000;check(!h.ok(),"OS response");
    std::cout<<"PASS benchmark course, deterministic endpoint, cancellation and health checks\n";
}
