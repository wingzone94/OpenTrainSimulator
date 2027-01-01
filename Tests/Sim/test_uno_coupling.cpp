#include "UnoCoupling.h"
#include "SunrisePassage.h"
#include "LinkSound.h"
#include <set>
#include "GraphicsFile.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using ot::game::UnoCoupling;
using ot::game::MasterController;
static void verify(bool value,const char* why){
    if(!value){std::cerr<<why<<"\n";std::exit(1);}
}
static void finish(UnoCoupling& game,int ticks,bool reverse){
    for(int t=0;t<576;t+=ticks){
        const int dir=t==0 || t==6 || t==12?1:t==108 || t==114 || t==120 ||
            t==504 || t==510 || t==516?-1:0;
        if(t==240)game.cycleView();
        const int old=game.motion.gap;
        const int wheel=MasterController::wheelStep(reverse?2:1,reverse?dir<0:dir>0,reverse?dir>0:dir<0);
        game.drive(ticks/60.,false,false,wheel);
        verify(game.motion.gap<=old && game.motion.gap>=0,"nonnegative monotone gap");
        if(t<570)verify(game.centimetres()>0,"positive gap must not look joined");
    }
}
int main(){
    using Game=UnoCoupling;
    using Phase=Game::Page;
    using Result=Game::Result;
    using Fx=ot::game::LinkSound;
    std::set<std::string> sounds;
    Game g;
    verify(!g.active(),"not part of regular driving");
    g.select();
    g.menu(-1,1);
    verify(g.field==2 && g.view==Game::View::Side,"choose side");
    g.choose(1,3);g.choose(-1,-2);g.choose(2,2);
    verify(g.standing==2 && g.view==Game::View::Side,"bad menu coordinates");
    for(int a=0;a<3;a++)for(int b=0;b<3;b++){
        g.select();g.choose(0,a);g.choose(1,b);
        verify(g.pair()==3*a+b,"ordered pair");
        verify(!Fx::contact(g,true,false),"silent picker");
        for(bool hard:{false,true})verify(sounds.insert(Fx::cue(g,hard)).second,"distinct contact sounds");
        g.start();g.drive(.15,false,true);
        verify(g.motion.ticks==0 && g.centimetres()==800,"no countdown until powered");
        g.pause();g.drive(.25,true,false);g.resume();
        verify(g.page==Phase::Ready && !g.lever.notch,"ready pause");
        finish(g,2,false);
        verify(g.motion.result==Result::Joined && g.joinedCars()==6+(a==0)+(b==0),"correct total cars");
        const auto ticks=g.motion.ticks;
        verify(g.hasPassage()==(a<2 && b<2) && g.passage()==0,"only legacy through connections");
        for(int i=0;i<46;++i){
            const auto before=g.passage();g.afterContact(1./30.);
            verify(g.passage()>=before && g.passage()<=1,"automatic extension only");
        }
        verify(g.motion.ticks==ticks && g.passage()==(a<2 && b<2?1:0),"animation independent of physics");
        verify(Fx::contact(g,true,false) && !Fx::contact(g,false,false) && !Fx::contact(g,true,true),"contact edge and mute");
        auto slow=g;
        slow.motion.speed=0;
        verify(Fx::gain(slow.motion)<Fx::gain(g.motion) && Fx::rate(slow.motion)<Fx::rate(g.motion),"speed response");
        slow.motion.result=Result::Timeout;
        verify(!Fx::contact(slow,true,false),"no phantom time-out sound");
        slow.motion.result=Result::TooFast;
        verify(Fx::contact(slow,true,false) && Fx::gain(slow.motion)>Fx::gain(g.motion),"hard contact");
        verify(g.motion.score()==96 && g.newBest && g.cleared()==3*a+b+1,"score and pair lifetime");
        g.start();finish(g,6,true);
        verify(!g.passage(),"retry retracts passage");
        verify(!g.newBest && g.best[g.pair()]==96 && g.motion.gap==0 && g.motion.ticks==576,"same result at 10 and 30 fps");
        g.start();finish(g,1,false);
        verify(g.motion.score()==96 && g.motion.ticks==576,"same result at 60 fps");
    }
    g.start();g.drive(.1,true,false);g.pause();g.drive(.3,true,false);
    verify(g.paused() && g.motion.ticks==6 && g.lever.notch==0,"pause releases controls");
    g.resume();g.drive(0.,true,false);
    verify(g.motion.ticks==6 && g.lever.notch==1,"zero dt input");
    g.drive(1.,false,false);verify(g.paused(),"protect against a lost frame");
    g.start();
    for(int i=0;i<100 && !g.ended();++i)g.drive(.16,true,false);
    verify(g.motion.result==Result::TooFast && g.joinedCars()==0 && !g.newBest,"hard impact");
    g.start();g.drive(1./60.,true,false);
    for(int i=0;i<160 && !g.ended();++i)g.drive(.1,false,true);
    verify(g.motion.result==Result::Timeout && g.tenths()==0 && !g.motion.score() && g.cleared()==9,"timeout");
    g.start();g.drive(.05,true,false);g.drive(.3,false,true);g.drive(.2,false,true);
    verify(!g.motion.speed && !g.ended(),"stopped short");
    g.drive(.25,true,false);g.drive(.1,true,false);
    verify(g.motion.speed>0,"can reapply traction");
    g.close();verify(!g.active() && g.lever.notch==0,"closed");
    using Handle=MasterController;
    verify(!Handle::wheelStep(0,true,false,1.f) && !Handle::wheelStep(5,true,false),"opt-in input");
    verify(Handle::wheelStep(1,true,false,3.f)==1 && Handle::wheelStep(2,true,false)==-1,"one edge");
    verify(!Handle::wheelStep(1,true,true,4.f) && !Handle::wheelStep(1,false,false,.01f),"conflicts/jitter");
    verify(Handle::wheelStep(1,false,false,-.5f)==-1 && !Handle::wheelStep(2,false,false,std::numeric_limits<float>::quiet_NaN()),"axis");
    Handle h;
    for(int i=0;i<12;i++)h.detents(false,false,1,false,0,0);
    verify(h.notch==5,"clamp power");
    h.detents(false,true,1,false,0,0);verify(h.notch==4,"key wins duplicate edge");
    h.detents(true,true,1,false,0,0);verify(h.notch==0,"neutral");
    for(int i=0;i<20;i++)h.detents(false,false,-1,false,0,0);
    verify(h.notch==-8,"clamp brake");
    verify(h.detents(false,false,1,false,.3,.54).brake==.54 && h.notch==0,"trigger wins");
    ot::settings::Record pref,loaded;
    for(int mode=0;mode<3;++mode){
        pref.wheelMode=mode;
        verify(loaded.load(pref.encode()) && loaded.wheelMode==mode,"save wheel");
    }
    pref.navTheme={2,287,64,71};pref.english=1;pref.hdr=1;
    verify(loaded.load(pref.encode()) && loaded.navTheme==pref.navTheme && loaded.english==1 && loaded.hdr==1,"save navigator colour");
    verify(loaded.load("preset=0\nnav_theme=9\nnav_hue=900\nnav_sat=300\nnav_val=1\n") && loaded.navTheme==(ot::nav::Theme{0,359,100,20}),"broken navigator colour");
    verify(loaded.load("target_version=2\npreset=0\nmax_fps=0\n") && loaded.wheelMode==0 && !loaded.graphics.MaxFps,"old profile");
    verify(loaded.load("preset=0\nmaster_wheel=92\n") && loaded.wheelMode==0,"unknown setting");
    Game line;
    verify(!line.startTask(-1) && !line.startTask(int(Game::tasks.size())),"invalid work");
    verify(Game::task("svc_b3_gt_numazu_315")==-1 && Game::task("svc_b3_un_uno_113")==-1,"no unassigned services");
    for(int i:{0,1}){
        const auto& task=Game::tasks[i];
        int at=i?10:0;
        double m=i?35500.:0.;
        verify(Game::atStation(task.id,at,m,0.)==i && Game::atStation(task.id,at,m-1.,0.)==i,"station assignment");
        verify(Game::atStation(task.id,at,m,1.)<0 && Game::atStation(task.id,at+1,m,0.)<0 &&
               Game::atStation(task.id,at,m+6.,0.)<0,"exclude moving or wrong stop");
        verify(line.startTask(i) && !line.startTask(1-i) && line.pair()==9+i,"dedicated pairing");
        verify(line.location()+23.==m && line.joinedCars()==0,"station and formation");
        using ot::game::LinkSound;
        const std::string prefix=i?"OnceLink_G211_G313":"OnceLink_G313_G211";
        verify(LinkSound::cue(line,false)==prefix+"_Lock" && LinkSound::cue(line,true)==prefix+"_Hard","asset order");
        finish(line,6,false);
        verify(line.joinedCars()==5 && line.motion.score()==96 && line.cleared()==1+i && !line.hasPassage(),"station round");
        line.start();
        verify(!line.joinedCars() && line.pair()==9+i,"same job retry");
        line.close();
        verify(!line.active() && !line.onBranch() && line.cleared()==0,"do not leak to Uno");
    }
    for(int i:{2,3,4,5}){
        const auto& task=Game::tasks[i];
        const double m=i==5?0.:i==4?131100.:29700.;
        verify(task.m==m && Game::task(task.id)==i && Game::isYokokawa(i),"Yokokawa stop");
        verify(Game::atStation(task.id,task.stop,m,0.)==i && Game::atStation(task.id,task.stop,m,1.)<0 &&
               Game::atStation(task.id,task.stop+1,m,0.)<0,"Yokokawa arrival");
        verify(line.startTask(i) && line.pair()==9+i && line.rounds()==4 && line.cleared()==i-2,"bank engine round");
        verify(line.location()==(i==5?m:m-20.*Game::cars(line.waitingModel())) && line.fromAhead()==(i==5),"couple behind the standing train");
        finish(line,6,false);
        verify(line.joinedCars()==(i==3?5:11) && line.motion.score()==96 && !line.hasPassage(),"bank engines joined");
        verify(ot::game::LinkSound::cue(line,false)=="OnceLink_U113_U115_Lock","borrowed cue");
        line.close();
    }
    const auto& job=Game::tasks[Game::okayama];
    verify(Game::task("svc_b3_te_sunrise_285")==Game::okayama &&
           Game::task("svc_b3_ta_sunrise_285")==-1 && Game::task("svc_b3_zy_7")==-1,"only Okayama");
    verify(Game::atStation(job.id,18,88600.,0.)==Game::okayama &&
           Game::atStation(job.id,18,88600.,.5)<0 && Game::atStation(job.id,17,88600.,0.)<0,"Okayama terminal");
    for(int step:{1,2,6}){
        verify(line.startTask(Game::okayama) && line.atOkayama() && !line.atYokokawa() &&
               line.fromAhead() && line.view==Game::View::Side && line.rounds()==1,"Okayama camera and direction");
        verify(line.movingModel()==Game::sunrise && line.waitingModel()==Game::sunrise &&
               line.pair()==15 && std::abs(line.location()-88450.16)<.001,"two seven-car sets");
        verify(ot::game::LinkSound::cue(line,false)=="OnceLink_U113_U115_Lock","existing sound");
        verify(!line.hasPassage() && line.passage()==0.f,"separate noses before contact");
        finish(line,step,false);
        verify(line.joinedCars()==14 && line.motion.score()==96 && line.cleared()==1,"Okayama arrival");
        verify(line.hasPassage() && line.passage()==0.f,"Okayama latch before bellows");
        const auto ticks=line.motion.ticks;
        float previous=0.f;
        for(int i=0;i<90;i+=step){
            line.afterContact(step/60.);
            const auto progress=line.passage();
            verify(previous<=progress && progress<=1.f,"monotone passage");
            previous=progress;
            int rubber=0,metal=0;
            ot::game::sunrisePassage(progress,[&](int id,float x,float y,float z,float l,float w,float h,float yaw){
                const auto a=yaw*.01745329252f;
                const float dx=.5f*(l*std::abs(std::cos(a))+w*std::abs(std::sin(a)));
                const float dy=.5f*(l*std::abs(std::sin(a))+w*std::abs(std::cos(a)));
                verify(l>0 && w>0 && h>0,"positive gangway spans");
                verify(std::abs(x)+dx<=ot::game::sunriseInset+.0061f &&
                       std::abs(y)+dy<=.67f && z-.5f*h>1.13f && z+.5f*h<3.10f,
                       "gangway remains within nose opening");
                if(id==0 && std::abs(y)>.50f)
                    verify(std::abs(y)-dy<.45f && std::abs(y)+dy>.625f &&
                           std::abs(x)-dx<.20f && std::abs(x)+dx>.33f,"cab seal coverage");
                if(id==0)++rubber;else ++metal;
            });
            verify(rubber==42 && metal==(progress>.62f?8:7),"folds, rim and delayed footplate");
        }
        verify(previous==1.f && line.motion.ticks==ticks && line.motion.score()==96,"visual only");
        line.start();
        verify(!line.hasPassage() && !line.passage(),"retract on retry");
        verify(!line.joinedCars() && line.cleared()==1 && line.best[15]==96,"restart without losing score");
        for(int n=0;n<100 && !line.ended();++n)line.drive(.16,true,false);
        verify(line.ended() && line.joinedCars()==0 && line.best[15]==96,"hard contact does not join");
        line.afterContact(.2);
        verify(!line.hasPassage() && line.passage()==0.f,"no passage after hard contact");
        line.close();
        verify(!line.atOkayama() && !line.active() && !line.fromAhead(),"restore game");
    }
    std::cout<<"PASS 9 Uno, 2 Gotemba, 4 Usui and Okayama Sunrise pairs, 10/30/60 fps, pause, time, score, wheel, profile\n";
}
