#pragma once
#include "AutoDrive.h"
#include "BranchLines.h"
#include "RunSession.h"
#include <cmath>
#include <string>
#include <vector>

namespace ot::game {
// Which order holds the train now, and through which equipment it is watched.
// The table names only the kind of system. It is a simplification for the
// display, not a survey of where each installation begins and ends.
struct LimitSource {
    enum class Kind : uint8_t { Ats, Atc, Signal };
    Kind kind=Kind::Ats;
    int kmh=-1; // no limit known
    static bool cabSignal(const std::string& id,double m) {
        const auto* line=expansion::serviceInfo(id);
        if(!line)return false;
        if(line->route==expansion::Route::Negishi)return true;
        // Digital cab signals on the Yamanote, Keihin-Tohoku and Yokohama lines, and
        // those of the Tozai line between Nakano and Nishi-Funabashi.
        using R=expansion::Route;
        if(expansion::yamanote(line->route) || expansion::keihin(line->route) || line->route==R::YokohamaLine)return true;
        if(expansion::chiyoda(line->route) || expansion::toyoko(line->route) || expansion::meguro(line->route))return true; // both halves of the through line
        if(line->route==R::TozaiThrough)return m>=9400. && m<40200.;
        if(line->route==R::ToyoThrough)return m>=9400.;
        if(!expansion::sotokyu(line->route))return false;
        const auto at=[&](std::string_view stop){return expansion::stopAt(line->stops,line->count,stop);};
        if(expansion::sotokyuJr(line->route)) // by radio between Ikebukuro and Omiya
            return m>=at("sk_ikebukuro") && m<at("sk_omiya");
        return m>=at("sk_shinyokohama");
    }
    static LimitSource read(const sim::Snapshot& s,const std::string& id) {
        LimitSource out;
        const bool cab=cabSignal(id,s.displayPathM);
        out.kind=cab?Kind::Atc:Kind::Ats;
        if(s.limitMps)out.kmh=int(std::lround(*s.limitMps*3.6));
        if(s.mode==sim::SignalMode::Atc && s.commandMps) {
            const int order=int(std::lround(*s.commandMps*3.6));
            if(out.kmh<0 || order<out.kmh) {
                out.kmh=order;
                out.kind=cab?Kind::Atc:Kind::Signal;
            }
        }
        return out;
    }
};
// Reads a limit once when it changes, or ahead of a lower one.
class LimitCall {
public:
    using List=std::vector<std::string>;
    static bool spoken(int kmh){return kmh==0 || (kmh>=5 && kmh<=130 && kmh%5==0);}
    // Reduced 70, caution 45, restricted 25: called by the name of the aspect.
    static bool aspect(int kmh){return kmh==70 || kmh==45 || kmh==25;}
    void reset(){*this=LimitCall{};}
    // preview: a lower limit ahead that the display already shows, or -1.
    List step(uint64_t session,const sim::Snapshot& s,const LimitSource& now,int preview,char voice) {
        if(session!=run || s.tick<tick)reset();
        run=session;tick=s.tick;
        if(s.phase!=sim::RunPhase::Running)return {};
        List out;
        const auto say=[&](const char* what){out.push_back(std::string("Say")+voice+"_"+what);};
        const auto number=[&](int v){say(v?("Limit_"+std::to_string(v)).c_str():"LimitStop");};
        const bool order=now.kind==LimitSource::Kind::Signal;
        if(now.kmh!=last || order!=ordered) {
            const bool told=now.kmh==ahead && !order;
            last=now.kmh;ordered=order;ahead=-1;
            if(!told && spoken(now.kmh)) {
                if(order && aspect(now.kmh))say(("Signal_"+std::to_string(now.kmh)).c_str());
                else number(now.kmh);
            }
        } else if(preview>0 && preview<now.kmh && preview!=ahead && spoken(preview)) {
            ahead=preview;
            say("LimitAhead");number(preview);
        }
        return out;
    }
private:
    uint64_t run=0,tick=0;
    int last=-1,ahead=-1;
    bool ordered=false;
};
// Runs the clock to a few seconds before the departure. Every tick still goes
// through the session, so a tape or a save cannot tell the wait was skipped.
struct WaitSkip {
    static constexpr double LeaveS=5.,OfferS=8.;
    static constexpr int TicksPerFrame=900;
    bool on=false;
    static double wait(const sim::Simulation& run) {
        const auto& s=run.currentSnapshot();
        if(s.phase!=sim::RunPhase::Stopped || s.joinPrompt || s.detachBlackout || s.activeDoorCut ||
           s.callIndex+1>=run.service().calls.size())return 0.;
        return waitForDeparture(run);
    }
    static bool offered(const RunSession& run){return !run.replaying() && wait(run.state())>OfferS;}
    void start(const RunSession& run){on=offered(run);}
    int advance(RunSession& run) {
        // Any lever input would hand an automatic run back to the driver.
        sim::Command hold;hold.brake=run.automatic()?0.:1.;
        int steps=0;
        while(on && steps<TicksPerFrame) {
            const double left=wait(run.state())-LeaveS;
            if(left<=0.){on=false;break;}
            const int made=run.advance(sim::kFixedDt*sim::kMaxSubstepsPerFrame,hold);
            if(made<=0)on=false;
            steps+=made;
        }
        return steps;
    }
};
}
