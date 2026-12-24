#pragma once
#include "Sim/OTSimulation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ot::game {
// Marks for each run between two stops. A pure observer of committed 60 Hz
// ticks: it never changes the motion, the timetable or the save format.
class DriveReview {
public:
    struct Leg {
        size_t call=0;
        double errorM=0.;       // positive is past the marker
        int lateS=0;            // against the timetable arrival
        int excusedS=0;         // delay ordered by the dispatcher so far
        double overKmh=0.;      // worst excess over the limit
        double overS=0.;        // time spent over the limit
        double roughS=0.;       // time with an uncomfortable change of acceleration
        double stopShock=0.;    // deceleration still acting at the moment of rest
        int retries=0;
        bool assisted=false;    // any part was driven automatically
        int stop=0,time=0,speed=0,comfort=0;
        int total() const {return std::max(0,stop+time+speed+comfort-10*retries);}
    };
    // Points available: 40 stop, 20 time, 20 speed, 20 comfort.
    static constexpr double ToleranceKmh=1.,RoughJerk=1.2;

    const std::vector<Leg>& legs() const {return done;}
    const Leg* latest() const {return done.empty()?nullptr:&done.back();}
    int scored() const {
        return int(std::count_if(done.begin(),done.end(),[](const Leg& leg){return !leg.assisted;}));
    }
    // Average over manually driven legs. Negative when there are none.
    int average() const {
        const int n=scored();
        if(!n)return -1;
        int sum=0;
        for(const auto& leg:done)if(!leg.assisted)sum+=leg.total();
        return int(std::lround(double(sum)/n));
    }
    static const char* grade(int points) {
        return points>=90?"S":points>=80?"A":points>=65?"B":points>=50?"C":"D";
    }
    void retry() {
        const int again=current.retries+1;
        const bool helped=current.assisted;
        begin();
        current.retries=again;
        current.assisted=helped;
    }
    void observe(const sim::Simulation& run,bool assisted) {
        using sim::RunPhase;
        const auto& a=run.previousSnapshot();
        const auto& b=run.currentSnapshot();
        if(b.tick!=a.tick+1)return;
        if(b.phase==RunPhase::Running || b.callIndex!=a.callIndex) {
            current.assisted|=assisted;
            if(b.limitMps) {
                const double over=(b.speedMps-*b.limitMps)*3.6;
                if(over>ToleranceKmh) {
                    current.overKmh=std::max(current.overKmh,over);
                    current.overS+=sim::kFixedDt;
                }
            }
        }
        // A commanded speed below the line limit costs time on every later
        // leg. The driver is not marked down for that part of the delay.
        if(b.phase==RunPhase::Running && b.commandMps && b.limitMps && *b.limitMps>0. && *b.commandMps<*b.limitMps-.01)
            ordered+=sim::kFixedDt*std::clamp(1.-b.speedMps/ *b.limitMps,0.,1.);
        if(b.phase==RunPhase::Running) {
            // A quarter-second window ignores one-tick quantization but still
            // sees a slammed handle. Do not compare across a station stop.
            const double before=window[head];
            window[head]=b.accelMps2;
            head=(head+1)%window.size();
            if(filled<window.size())++filled;
            else if(b.speedMps>.1 && std::abs(b.accelMps2-before)/(window.size()*sim::kFixedDt)>RoughJerk)
                current.roughS+=sim::kFixedDt;
            if(a.speedMps>.05 && b.speedMps<=.05)
                current.stopShock=std::max(0.,-(a.accelMps2));
        }
        if(b.callIndex!=a.callIndex && !run.stopRecords().empty()) {
            const auto& record=run.stopRecords().back();
            const auto& calls=run.service().calls;
            current.call=record.callIndex;
            current.errorM=record.errorM;
            // Relative times, as services may start at midnight or at zero.
            current.lateS=int(std::lround(double(record.tick)/60.
                -(double(calls.at(record.callIndex).arrS)-double(calls.front().depS))));
            current.excusedS=int(std::lround(ordered));
            mark(current);
            done.push_back(current);
            begin();
        }
    }
    static void mark(Leg& leg) {
        const double miss=std::abs(leg.errorM);
        leg.stop=int(std::lround(40.*std::clamp((2.-miss)/1.8,0.,1.)));
        // Being early is as unhelpful as being late. Fifteen seconds is free.
        const double late=leg.lateS>0?std::max(0.,double(leg.lateS-leg.excusedS)):double(leg.lateS);
        const double off=std::max(0.,std::abs(late)-15.);
        leg.time=int(std::lround(20.*std::clamp(1.-off/75.,0.,1.)));
        leg.speed=int(std::lround(20.*std::clamp(1.-leg.overKmh/20.-leg.overS/30.,0.,1.)));
        leg.comfort=int(std::lround(20.*std::clamp(1.-leg.roughS/6.-std::max(0.,leg.stopShock-.35)/.9,0.,1.)));
    }
private:
    void begin() {
        current=Leg{};
        window.fill(0.);
        head=filled=0;
    }
    std::vector<Leg> done;
    Leg current;
    double ordered=0.;
    std::array<double,15> window{};
    size_t head=0,filled=0;
};
} // namespace ot::game
