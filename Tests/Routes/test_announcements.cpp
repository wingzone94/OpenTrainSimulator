#include "Announcement.h"
#include <cstdlib>
#include <iostream>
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
    for(const auto& row:sentences)check(sentence(row.from,row.to)==&row);
    std::cout<<"PASS announcement changes, mute, seek, resume, delayed loads and terminal\n";
}
