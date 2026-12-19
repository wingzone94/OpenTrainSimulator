// Probe only during an explicit menu benchmark. The external mac_guard
// continues to supervise automated runs in a separate process.
#include "Drive/BenchHealth.h"
#import <Foundation/Foundation.h>
#import <IOKit/pwr_mgt/IOPM.h>
#import <IOKit/pwr_mgt/IOPMLib.h>
#include <sys/sysctl.h>
#include <chrono>

namespace ot::bench {
Health macHealth() {
    using Clock=std::chrono::steady_clock;
    const auto begin=Clock::now();
    Health h;
    h.thermal=int([NSProcessInfo processInfo].thermalState);
    CFDictionaryRef cpu=nullptr;
    if(IOPMCopyCPUPowerStatus(&cpu)==kIOReturnSuccess && cpu) {
        const auto key=CFSTR(kIOPMCPUPowerLimitProcessorSpeedKey);
        auto speed=static_cast<CFNumberRef>(CFDictionaryGetValue(cpu,key));
        if(speed && CFGetTypeID(speed)==CFNumberGetTypeID())
            CFNumberGetValue(speed,kCFNumberIntType,&h.cpuSpeed);
    }
    if(cpu)CFRelease(cpu);
    auto read=[](const char* name) {
        int value=-1;
        size_t bytes=sizeof(value);
        if(sysctlbyname(name,&value,&bytes,nullptr,0)!=0 || bytes!=sizeof(value))return -1;
        return value;
    };
    h.pressure=read("kern.memorystatus_vm_pressure_level");
    h.freePercent=read("kern.memorystatus_level");
    h.delayMs=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
    return h;
}
}
