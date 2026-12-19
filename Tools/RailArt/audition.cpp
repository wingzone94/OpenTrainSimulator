// Generate gain/rate controls using the same code as the UE audio components.
#include "../../Source/OTGame/Private/Drive/TractionMix.h"
#include <cstdio>
#include <cmath>
#include <cstdlib>

int main() {
    for(int series=0;series<3;++series) {
        for (int j=0;j<=5200;++j) {
            const float t=j*.01f;
            // Short comparison script with a power cut and a brake application.
            const float v=std::clamp(std::min((t-1.5f)*.924f,(49.5f-t)*1.062f),0.f,20.f);
            const float power=ot::audio::ramp(t,1.5f,1.9f)*(1.f-ot::audio::ramp(t,22.7f,23.2f));
            const float brake=ot::audio::ramp(t,30.4f,30.9f)*(1.f-ot::audio::ramp(t,49.f,49.58f));
            const auto mix=ot::audio::mix(series,v,power,brake,true,false);
            std::printf("%d %.4f %.5f %.6f %.6f %.6f %.6f %.6f %.6f %.6f\n",
                series,t,v,brake,mix.runGain,mix.runRate,mix.crawlGain,mix.crawlRate,mix.driveGain,mix.driveRate);
        }
    }
}
