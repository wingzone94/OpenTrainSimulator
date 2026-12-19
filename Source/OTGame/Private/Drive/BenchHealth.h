#pragma once
namespace ot::bench {
struct Health {
    int cpuSpeed=-1,pressure=-1,freePercent=-1,thermal=-1;
    double delayMs=0;
    bool ok() const {
        return cpuSpeed==100 && pressure==1 && freePercent>=12 && freePercent<=100 &&
            (thermal==0 || thermal==1) && delayMs>=0 && delayMs<2000.;
    }
};
#if defined(__APPLE__)
Health macHealth();
#endif
}
