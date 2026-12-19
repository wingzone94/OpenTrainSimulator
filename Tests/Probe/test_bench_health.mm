#include "Drive/BenchHealth.h"
#include <cstdio>
int main() {
    auto sample=ot::bench::macHealth();
    std::printf("speed=%d pressure=%d free=%d thermal=%d elapsed=%.3fms\n",
        sample.cpuSpeed,sample.pressure,sample.freePercent,sample.thermal,sample.delayMs);
    return sample.ok()?0:83;
}
