#include "Announcement.h"
#include <cstdlib>
#include <iostream>
#include <set>
#include <cmath>
using namespace ot::audio;
static void check(bool b){if(!b){std::cerr<<"announcement assertion failed\n";std::exit(1);}}
int main() {
    const auto* n=sentence("musashi_kosugi","nishi_oi");
    const auto* y=sentence("yokohama","shin_kawasaki");
    check(n && std::string(n->asset)=="OnceNext_nishi_oi");
    check(y && !sentence("musashi_kosugi","../nishi_oi") && !sentence("nishi_oi","nishi_oi"));
    Announcer a;
    check(a.select(1,9,n,-.1) && a.pending());
    check(!a.take(1,true,true,true) && !a.take(12,false,true,true));
    check(!a.take(12,true,true,false) && a.take(15,true,true,true));
    check(!a.take(16,true,true,true) && !a.select(1,9,n,16) && !a.take(17,true,true,true));
    check(a.select(2,9,n,15) && !a.take(16,true,true,true)); // resume
    check(a.select(3,9,n,0) && a.select(3,9,y,4) && !a.take(14,true,true,false));
    check(a.select(3,9,n,16) && !a.take(16,true,true,true)); // stop list changed
    check(a.select(3,10,y,0) && !a.take(20,true,false,true) && !a.take(21,true,true,true));
    check(a.select(3,11,n,0) && !a.take(75,true,true,true));
    check(a.select(4,9,n,0) && a.take(12,true,true,true)); // restart at station
    check(a.select(4,10,nullptr,0) && !a.take(12,true,true,true));
    std::set<std::string> clips;
    for(const auto& row:sentences) {
        check(sentence(row.from,row.to)==&row);
        check(std::string(row.from)!=row.to);
        for(int m=0;m<3;++m)for(bool near:{false,true}) {
            const char* f=row.clip(m,near);
            check(f && std::string(f).rfind("Once",0)==0);
            clips.insert(f);
            check(std::string(f)==(near?(m==1?row.approach:row.crew):(m==2?row.asset:row.automatic)));
        }
        check(!row.clip(3,false) && !row.clip(3,true));
        check(!row.clip(-1,true) && !row.clip(4,true));
        Announcer early,late;
        const double at=approachAt(1600.);
        check(at==1065.);
        check(early.select(1,1,&row,0,0));
        check(late.select(1,1,&row,0,0,at,1508.));
        check(!early.take(4,true,true,true) && !late.take(4,true,true,true));
        check(early.take(24,true,true,true) && !late.take(24,true,true,true));
        check(!early.take(29,true,true,true) && !late.take(at-1,true,true,true));
        check(!late.take(at,false,true,true));
        check(!late.take(at+4,true,true,false));
        check(late.take(at+13,true,true,true) && !late.take(at+14,true,true,true));
        check(late.select(2,1,&row,at+16,1,at,1508.) && !late.take(at+20,true,true,true));
        check(late.select(2,1,&row,at+25,3,at,1508.) && !late.pending());
        check(late.select(3,1,&row,at-26,2,at,1508.) && !late.take(at+20,true,false,true));
        check(!late.take(at+40,true,true,true));
        check(late.select(4,1,&row,at-26,1,at,1508.) && !late.take(1509,true,true,true));
        check(early.select(4,0,&row,15,0) && !early.pending());
        check(early.select(4,0,&row,16,2) && !early.pending());
    }
    check(clips.size()==1004);
    for(const auto& row:terminals){
        const auto* local=sentence(row.from,row.to,false);
        check(local && &row!=local && &row==sentence(row.from,row.to,true));
        for(int mode=0;mode<3;++mode){
            check(std::string(row.clip(mode,false))==local->clip(mode,false));
            check(std::string(row.clip(mode,true))==std::string(local->clip(mode,true))+"_final");
            clips.insert(row.clip(mode,true));
        }
    }
    check(clips.size()==1032);
    check(std::string(sentence("hp_sabae","hp_fukui",true)->crew)=="OnceCrew_hp_fukui_final");
    check(std::string(sentence("hp_sabae","hp_fukui",false)->crew)=="OnceCrew_hp_fukui");
    check(std::string(sentence("so_hiranumabashi","so_yokohama",true)->crew)=="OnceCrew_yokohama_final");
    check(std::string(sentence("ab_shimousamanzaki","ab_narita",true)->approach)=="OnceApproach_narita_final");
    check(sentence("hp_tsuruga","hp_nanjo") && sentence("hp_nanjo","hp_takefu"));
    check(sentence("chiba","na_tsuga") && !sentence("chiba","na_higashichiba"));
    check(sentence("na_terminal2","narita_airport") && sentence("ab_shimousamanzaki","ab_narita"));
    check(!sentence("so_ebina","hp_nanjo"));
    const auto* through=sentence("ng_sakuragicho","ng_yokohama");
    check(through && std::string(through->crew)=="OnceCrew_yokohama");
    check(sentence("ng_sakuragicho","ng_yokohama",true)==through);
    std::cout<<"PASS "<<sizeof(sentences)/sizeof(sentences[0])<<" directed stop pairs, "<<clips.size()<<" clips, 4 styles\n";
    std::cout<<"PASS announcement changes, mute, seek, resume, delayed loads and terminal\n";
}
