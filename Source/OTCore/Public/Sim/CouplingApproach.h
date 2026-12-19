#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ot::sim {

// A moving consist approaches a stationary one. Keep the main train at the
// station marker, integrating only the relative gap at 60 Hz.
struct CouplingApproach {
    enum class Result { Closing, TooFast, Timeout, Joined, InvalidFormation };
    static constexpr int duration = 15*60;
    static constexpr int unitsPerMetre = 3600000;
    static constexpr int initialGap = 8*unitsPerMetre;
    static constexpr int limitKmh = 4;
    uint64_t startTick = 0;
    int gap = initialGap;
    int speed = 0; // distance units per fixed tick, 60000 = 1 m/s
    int ticks = 0;
    Result result = Result::Closing;
    bool failed() const { return result!=Result::Closing && result!=Result::Joined; }
    double metres() const { return double(gap)/unitsPerMetre; }
    double kmh() const { return speed*3./50000.; }
    bool tooFast() const { return speed*3 > limitKmh*50000; }
    int score() const {
        if (result!=Result::Joined) return 0;
        const double ratio=kmh()/limitKmh;
        return 100-int(std::lround(99.*ratio*ratio));
    }
    void step(double power,double brake) {
        if (result!=Result::Closing) return;
        speed=std::max(0,speed+int(std::lround(power*1000.-brake*1600.))-20);
        gap=std::max(0,gap-speed);
        ++ticks;
        // Contact on the last tick counts. Stopping short permits a restart.
        if (!gap) result=tooFast()?Result::TooFast:Result::Joined;
        else if (ticks>=duration) result=Result::Timeout;
    }
};
}
