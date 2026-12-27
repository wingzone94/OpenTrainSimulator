// Incident talk: it fits the stop, answers every call, never repeats and joins
// a loaded run silently.
#include "Disruption.h"
#include "RadioTalk.h"
#include "RadioCaptions.h"
#include "IncidentIcon.h"
#include "RunSession.h"
#include <algorithm>
#include <iostream>
using namespace ot;
#define REQUIRE(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<std::endl;return 1;}}while(false)
int main(){
    using D=game::Disruption;using R=audio::RadioDirector;using V=std::vector<std::string>;
    const auto has=[](const V& v,const std::string& s){return std::any_of(v.begin(),v.end(),[&](const std::string& x){return x.rfind("Radio_"+s,0)==0;});};
    int full=0,cut=0;
    for(int k=0;k<int(D::Kind::Count);++k){
        const bool stops=D::stops(D::Kind(k));
        REQUIRE(audio::radio(k,audio::RadioStage::Clear));
        REQUIRE(bool(audio::radio(k,audio::RadioStage::Hold))==stops && audio::radio(k,audio::RadioStage::Slow));
        // The shortest and longest stops of Disruption::plan.
        for(int hold=45;hold<150 && stops;++hold){
            if(hold<D::wait(D::Kind(k)).least || hold>=D::wait(D::Kind(k)).least+D::wait(D::Kind(k)).more)continue;
            R r;uint64_t g=7;
            REQUIRE(r.step(g,R::Seen::Clear,0,0,0,"yokohama").empty());
            const bool told=D::Kind(k)==D::Kind::Injury || D::Kind(k)==D::Kind::Gale || D::Kind(k)==D::Kind::Gates; // by the dispatcher
            const auto o=r.step(g,R::Seen::Order,k,hold,0,"yokohama");
            REQUIRE(has(o,"D_Order") && o.size()==(told?2u:1u) && has(o,"C_Order")==told);
            const auto a=r.step(g,R::Seen::Hold,k,hold,hold,"yokohama");
            REQUIRE(has(a,"D_Call") && has(a,"C_Answer") && has(a,"D_Report") && has(a,"C_Reply") && has(a,"D_Repeat") && has(a,"P_Notice"));
            REQUIRE(has(a,"D_Tell")==has(a,"T_Yes"));
            (has(a,"D_Where_yokohama")?full:cut)++;
            int calls=0,at=0;
            for(int left=hold;left>=0;--left){const auto b=r.step(g,R::Seen::Hold,k,hold,left,"yokohama");if(!b.empty()){++calls;at=left;REQUIRE(has(b,"C_Go") && has(b,"D_Go") && b.size()==2);}}
            REQUIRE(calls==1 && at>=8 && at<=30);
            const auto s=r.step(g,R::Seen::Caution,k,hold,0,"");
            REQUIRE(s.size()==1 && has(s,"P_Resume"));
            const auto c=r.step(g,R::Seen::Clear,k,0,0,"");
            REQUIRE(c.size()==2 && r.step(g,R::Seen::Clear,k,0,0,"").empty());
            // A save loaded in the middle says nothing until the next incident.
            R late;REQUIRE(late.step(9,R::Seen::Hold,k,hold,hold-9,"").empty() && late.step(9,R::Seen::Hold,k,hold,3,"").empty());
            REQUIRE(late.step(9,R::Seen::Caution,k,hold,0,"").empty() && late.step(9,R::Seen::Clear,k,0,0,"").empty());
        }
        if(!stops){
            R r;r.step(1,R::Seen::Clear,0,0,0,"");
            const auto a=r.step(1,R::Seen::Caution,k,0,0,"");
            REQUIRE(has(a,"C_Slow") && has(a,"D_Slow") && has(a,"P_Notice") && r.step(1,R::Seen::Clear,k,0,0,"").size()==2);
        }
    }
    REQUIRE(full>0);
    // The clock runs down to nought and the bar with it.
    using namespace ot::incident;
    REQUIRE(countdown(85.,100.).clock=="1:25" && countdown(84.2,100.).clock=="1:25" && countdown(60.,100.).clock=="1:00");
    REQUIRE(countdown(0.,100.).clock=="0:00" && countdown(-3.,100.).share==0.f && countdown(5.,0.).share==0.f);
    REQUIRE(countdown(10.,20.).last && !countdown(10.5,20.).last && countdown(10.,20.).share==.5f);
    // Every line fits two rows a page, and nothing of the wording is lost.
    for(const auto& t:audio::radioTexts) {
        std::string all;
        for(const auto& l:captionLines(t.text)){REQUIRE(letters(l)>0 && letters(l)<=CaptionWide);all+=l;}
        REQUIRE(all==t.text);
    }
    for(const auto& row:audio::radioRows)for(int i=0;i<row.count;++i)if(row.lines[i].clip[0]!='@')
        REQUIRE(std::any_of(std::begin(audio::radioTexts),std::end(audio::radioTexts),[&](const auto& t){return std::string(t.clip)==row.lines[i].clip;}));
    for(const auto act:{D::Option::Act::Wait,D::Option::Act::Slow,D::Option::Act::End,D::Option::Act::Change})
        REQUIRE(std::any_of(std::begin(audio::radioTexts),std::end(audio::radioTexts),[&](const auto& t){return std::string(t.clip)==Captions::reply({act,0,""});}));
    // Each recording begins once, in order, with its caption and after the end
    // of the one before; announcements wait until the last word.
    const auto length=[](const std::string& clip){
        for(const auto& t:audio::radioTexts)if("Radio_"+std::string(t.clip)==clip)return t.seconds;
        for(const auto& row:audio::radioRows)for(int i=0;i<row.count;++i)if(row.lines[i].clip[0]=='@')return row.lines[i].seconds;
        return 0.;
    };
    for(int k=0;k<int(D::Kind::Count);++k)for(const auto stage:{audio::RadioStage::Order,audio::RadioStage::Hold,audio::RadioStage::Resume,audio::RadioStage::Slow,audio::RadioStage::Clear}) {
        const auto want=audio::radioTalk(k,stage,"yokohama",200.);
        if(want.empty())continue;
        Captions talk;talk.begin(want,10.,"横浜");
        REQUIRE(talk.clips()==want && !talk.cue(9.9));
        V heard;int last=0;double free=0.;
        for(double now=10.;now<210.;now+=1./60.) {
            const auto* c=talk.cue(now);
            if(!c || c->number==last)continue;
            REQUIRE(c->number>last && now+1.e-6>=free && talk.at(now) && talk.at(now)->who==c->who && talk.talking(now));
            last=c->number;free=now+length(c->clip);heard.push_back(c->clip);
        }
        REQUIRE(heard==want && !talk.talking(209.));
    }
    // A pictogram for every kind: clear of the edge, no two alike, always
    // moving, joined end to start and without flashes of the whole sign.
    REQUIRE(IconKinds==int(D::Kind::Count) && iconFrame(-3.)==0 && iconFrame(IconLoop)==0 && iconFrame(IconLoop-.001)==IconFrames-1);
    const auto apart=[](const std::vector<uint8_t>& a,const std::vector<uint8_t>& b){
        double d=0.;for(size_t i=0;i<a.size();++i)d+=std::abs(int(a[i])-int(b[i]))/255.;return d/(48.*48.);
    };
    std::vector<std::vector<uint8_t>> signs;
    for(int k=0;k<IconKinds;++k) {
        std::vector<std::vector<uint8_t>> loop;
        double most=0.,moved=0.;
        for(int f=0;f<IconFrames;++f) {
            loop.push_back(iconPicture(k,48,float(f)/IconFrames));
            const auto& p=loop.back();
            double sum=0.;for(auto v:p)sum+=v/255.;
            if(sum<48*48*.08 || sum>48*48*.5)std::cerr<<"ink "<<k<<" "<<f<<" "<<sum/(48*48)<<std::endl;
            REQUIRE(sum>48*48*.08 && sum<48*48*.5);
            for(int i=0;i<48;++i)if(p[size_t(i)] || p[size_t(47*48+i)] || p[size_t(i*48)] || p[size_t(i*48+47)]){std::cerr<<"edge "<<k<<" "<<f<<std::endl;return 1;}
        }
        for(int f=0;f<IconFrames;++f){const double a=apart(loop[size_t(f)],loop[size_t((f+1)%IconFrames)]);most=std::max(most,a);moved+=a;}
        if(most>.12 || moved<.06)std::cerr<<"motion "<<k<<" "<<most<<" "<<moved<<std::endl;
        REQUIRE(most<=.12 && moved>=.06);
        for(const auto& other:signs)REQUIRE(apart(loop[0],other)>.12);
        signs.push_back(loop[0]);
    }
    REQUIRE(inks(-1,0.f).empty() && inks(IconKinds,0.f).empty());
    std::cout<<"PASS incident talk, place named "<<full<<", shortened "<<cut<<std::endl;
    return 0;
}
