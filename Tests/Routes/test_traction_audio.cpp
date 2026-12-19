#include "TractionMix.h"
#include <iostream>

int main() {
    int pass=0,fail=0;
    using namespace ot::audio;
    for (int family=0;family<3;++family) {
        auto check=[&](bool b,const char* label) {
            std::cout<<(b?"PASS ":"FAIL ")<<family<<' '<<label<<'\n';
            (b?pass:fail)++;
        };
        const auto idle=mix(family,0.f,1.f,1.f,true,true);
        check(!idle.runGain && !idle.crawlGain && !idle.driveGain,"stationary traction silent");
        const auto low=mix(family,4.f,1,0,true,false),mid=mix(family,6.f,1,0,true,false),
                   high=mix(family,22.f,1,0,true,false);
        check(low.crawlGain>0 && !low.runGain && mid.crawlGain>0 && mid.runGain>0 &&
              !high.crawlGain && high.runGain>0,"both sample bands crossfade");
        check(std::abs(mid.crawlRate*CrawlMps-mid.runRate*CruiseMps)<1.e-6f,
              "same shaft speed at crossover");
        const auto coast=mix(family,22.f,0,0,true,false),brake=mix(family,22.f,0,1,true,false);
        check(high.driveGain>brake.driveGain && brake.driveGain>coast.driveGain &&
              high.runGain>brake.runGain && brake.runGain>coast.runGain,"power, coasting and braking differ");
        check(high.runGain<mix(family,22.f,1,0,true,true).runGain &&
              high.driveGain<mix(family,22.f,1,0,false,false).driveGain,"cab absorption and tunnel return");
        bool valid=true;
        for(int i=-100;i<=4000;++i) {
            const float v=.01f*i;
            const auto a=mix(family,v,1.1f,-.1f,false,true);
            for (float g:{a.crawlGain,a.runGain,a.driveGain})valid=valid && g>=0 && g<.6f;
            for (float r:{a.crawlRate,a.runRate,a.driveRate})valid=valid && r>=.225f && r<=2.1f;
            if(v>1.125f && v<37.5f) {
                if(a.runGain>0)valid=valid && std::abs(a.runRate*CruiseMps-v)<5.e-6f;
                if(a.crawlGain>0)valid=valid && std::abs(a.crawlRate*CrawlMps-v)<5.e-6f;
            }
        }
        check(valid,"bounded rates, gain and rotor speed through all transitions");
    }
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
