// ATS acknowledgement, door timing and controller touch, without hardware.
#include "FleetSound.h"
#include "AtsConfirm.h"
#include "DoorCycle.h"
#include "PadFeel.h"
#include "RunSession.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>

using namespace ot::game;
using namespace ot::sim;
using State=AtsConfirm::State;

int main() {
    int failed=0;
    auto check=[&](bool ok,const char* name) {
        std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';failed+=!ok;
    };
    auto read=[](const char* path){
        std::ifstream f(path,std::ios::binary);std::ostringstream s;s<<f.rdbuf();return s.str();
    };
    auto pack=std::make_shared<ot::data::ScenarioBundle>();
    std::vector<ot::data::Diagnostic> d;
    const auto raw=read(OT_REPO_ROOT "/Data/Slice/kurihama_zushi_slice.json");
    if(!ot::data::loadScenarioBundleFromJson(raw,*pack,d))return 2;
    const std::string hash=ot::data::sha256Hex(raw),id="g1_local_113_mix";
    auto fresh=[&](){return RunSession::start(pack,hash,id,"ats");};

    auto run=fresh();
    AtsConfirm ats;
    // The driver follows the assistance, except for the ATS button.
    auto tick=[&](bool button,double extra=-1){
        auto input=automaticInput(run->state());
        if(extra>=0){input.throttle=extra;input.brake=0;}
        ats.step(run->state(),button,input.throttle,false);
        if(ats.emergency()){input.throttle=0;input.brake=1;}
        run->advance(kFixedDt,input);
    };
    auto until=[&](auto done,int limit=60000){while(limit-->0 && !done())tick(false);return done();};
    const auto& s=run->state().currentSnapshot();
    check(until([&]{return ats.state==State::Alarm;}) && s.phase==RunPhase::Running,"alarm on the approach");
    const double at=AtsConfirm::distance(run->state());
    check(at>s.speedMps*s.speedMps/(2*.9),"alarm leaves room for a normal stop");
    tick(true,.4);
    check(ats.state==State::Alarm && ats.cutPower,"no acknowledgement with power on");
    tick(true,0);
    check(ats.state==State::Confirmed,"acknowledged");
    check(until([&]{return s.phase==RunPhase::Stopped;}) && s.callIndex==1 && !ats.emergency(),"normal stop follows");
    // The next leg, ignored.
    check(until([&]{return ats.state==State::Alarm;}),"one warning on the next leg");
    const auto began=s.tick;
    check(until([&]{return ats.emergency();}) && s.tick-began==AtsConfirm::AnswerTicks,"five seconds to answer");
    tick(true);
    check(ats.emergency(),"no release while moving");
    check(until([&]{return s.speedMps<.05;}) && s.callIndex==1 && s.phase==RunPhase::Running &&
          AtsConfirm::distance(run->state())>5,"emergency brake stops short of the platform");
    tick(true);
    check(!ats.emergency(),"released at a stand");
    check(until([&]{return s.callIndex==2 && s.phase==RunPhase::Stopped;}),"service resumes to the stop");
    // The tape alone reproduces the intervention.
    auto replay=RunSession::open(pack,hash,id,run->save(),true);
    while(replay && !replay->finished())if(!replay->advance(4*kFixedDt,{}))break;
    check(replay && replay->state().currentSnapshot().pathM==s.pathM &&
          replay->state().currentSnapshot().tick==s.tick,"replay contains the emergency brake");
    AtsConfirm quiet;
    run=fresh();
    bool alarmed=false;
    const auto& q=run->state().currentSnapshot();
    for(int i=0;i<60000 && q.callIndex<1;++i){
        quiet.step(run->state(),false,0,true);alarmed|=quiet.state!=State::Clear;
        run->advance(kFixedDt,automaticInput(run->state()));
    }
    check(q.callIndex==1 && !alarmed,"automatic drive answers for itself");

    // Doors: open during the dwell, shut before the train may move.
    bool opened=false,warned=false,shut=false,order=true;
    double lead=0;
    const auto depart=q.tick;
    while(q.phase==RunPhase::Stopped && q.tick<depart+60000){
        const bool c=DoorCycle::closing(run->state()),w=DoorCycle::warning(run->state());
        opened|=!c && !w;
        if(w){warned=true;order&=opened && !shut;}
        if(c && !shut){shut=true;order&=warned;lead=waitForDeparture(run->state());}
        order&=!shut || c;
        run->advance(kFixedDt,automaticInput(run->state()));
    }
    check(opened && order && shut && lead>2.5,"open, chime, shut, then depart");

    // Haptics.
    ot::pad::Bank bank;
    const auto bytes=read(OT_REPO_ROOT "/Data/Haptics/PadBank.bin");
    check(bank.read(reinterpret_cast<const uint8_t*>(bytes.data()),bytes.size()),"bank loads");
    check(!ot::pad::Bank().read(reinterpret_cast<const uint8_t*>(bytes.data()),bytes.size()/2),"cut bank is refused");
    bool all=true;
    for(const char* n:{"Horn","OnceOpen","OnceClose","FleetFXHornEast","FleetFXOnceOpenEast","FleetFXOnceShutJnr",
        "OnceDoor_ChimeEast","OnceDoor_ChimeMetro","OnceDoor_ChimeWest","OnceDoor_ChimeNew","OnceDoor_ChimeTriple","OnceDoor_ChimeTokyu","OnceDoor_ChimeCentral","OnceDoor_Latch","OnceDoor_Buzzer","AtsBell","OnceAtsConfirm"})
        all&=bank.find(n)>=0;
    for(const auto& row:ot::audio::soundList)
        all&=bank.find((std::string("FleetFXOnceOpen")+row.door).c_str())>=0 && bank.find((std::string("FleetFXOnceShut")+row.door).c_str())>=0;
    check(all && bank.clips[size_t(bank.find("Horn"))].loop && !bank.clips[size_t(bank.find("OnceOpen"))].loop,"every sound has a clip");
    auto level=[&](const ot::pad::Feel& f,int clip,float& l,float& r,float& peak){
        ot::pad::Synth synth(bank);
        synth.set(f);
        if(clip>=0)synth.play(clip,.8f);
        std::vector<float> out(48000*2);
        synth.render(out.data(),out.data()+1,48000,2,48000);
        double a=0,b=0;peak=0;
        for(size_t i=0;i<48000;++i){a+=out[2*i]*out[2*i];b+=out[2*i+1]*out[2*i+1];
            peak=std::max({peak,std::abs(out[2*i]),std::abs(out[2*i+1])});}
        l=float(std::sqrt(a/48000));r=float(std::sqrt(b/48000));
    };
    ot::pad::Feel f;
    float l,r,p,l2,r2;
    level(f,-1,l,r,p);
    check(p==0.f,"silent without a run");
    f.live=true;f.speed=15;f.brake=.5f;f.ideal=.5f;
    level(f,-1,l,r,p);
    check(std::abs(l-r)<.01f && l>.03f,"steady and even on the mark");
    f.ideal=.9f;level(f,-1,l2,r2,p);
    check(l2>l*1.15f && l2>r2*1.5f,"too little brake pulses on the left");
    f.ideal=.2f;level(f,-1,l2,r2,p);
    check(r2>r*1.15f && r2>l2*1.5f,"too much brake pulses on the right");
    bool heard=true;
    for(size_t i=0;i<bank.clips.size();++i){level({},int(i),l,r,p);heard&=l>.02f && p<=1.f;}
    check(heard,"every clip can be felt and none overloads");
    ot::pad::BrakeAim aim;
    for(int i=0;i<900;++i)aim.update(20,400,.5,-.6);
    check(std::abs(aim.full-1.2f)<.02f && std::abs(aim.update(12,100,0,0)-.6f)<.02f,"brake target learns this train");
    using T=ot::pad::Trigger;
    f.ideal=.5f;
    const auto wall=T::brakeSide(f),easy=T::powerSide(f);
    auto zone=[](const T::Bytes& b,int i){const uint32_t v=b[3]|b[4]<<8|b[5]<<16|uint32_t(b[6])<<24;return int(v>>(3*i)&7)+1;};
    check(wall[0]==0x21 && zone(wall,2)<=4 && zone(wall,8)==7 && easy[0]==0x21,"wall at the needed brake");
    f.alarm=true;check(T::brakeSide(f)[0]==0x26 && T::brakeSide(f)[9]==14,"alarm shakes the trigger");
    f.live=false;check(T::brakeSide(f)==T::off(),"triggers are released");
    ot::pad::NotchKeys keys;
    int n=keys.step(false,true,.016f);for(int i=0;i<20;++i)n+=keys.step(false,true,.016f);
    check(n==-1 && keys.step(false,false,.016f)==0 && keys.step(true,false,.016f)==1,"digital triggers move single notches");
    std::cout<<(failed?"FAILED":"ok")<<'\n';
    return failed?1:0;
}
