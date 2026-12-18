#include "../Sim/TestDriver.h"
#include "Data/OTDataValidator.h"
#include "Sim/OTReplay.h"
#include "Sim/OTHudModel.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace ot::sim;
using namespace ot::data;

namespace {
struct Expected {
    const char* id;
    const char* terminus;
    const char* joinAt;
    bool taura;
    size_t cars;
    TrainSeries first, last;
    double meters, kg;
    const char* sequence;
};

bool run(const ScenarioBundle& bundle, const Expected& e) {
    Simulation live, replay;
    std::vector<Diagnostic> d;
    if (!live.initialize(bundle, e.id, "live", d) || !replay.initialize(bundle, e.id, "replay", d))
        return false;
    ReplayTape tape(live.service());
    std::string joined;
    bool cut = false;
    while (tape.size() < 600000 && live.currentSnapshot().phase != RunPhase::Completed) {
        const auto& a = live.currentSnapshot();
        const auto& b = replay.currentSnapshot();
        if (a.tick == 100) live.setSignalMode(SignalMode::Atc, 22.0);
        if (a.tick == 500) live.setSignalMode(SignalMode::Normal, std::nullopt);
        if (a.phase == RunPhase::Joining) {
            joined = live.service().calls[a.callIndex].nodeId;
            if (a.carCount != 11 || !a.joinPrompt) return false;
        }
        if (a.activeDoorCut) {
            if (live.service().calls[a.callIndex].nodeId != "taura" ||
                a.activeDoorCut->carIndex != 0 || a.activeDoorCut->doorGroup != "front_cut") return false;
            cut = true;
        }
        // Resume into a different simulation during the door and coupling events.
        if (a.activeDoorCut || (a.joinPrompt && a.tick == a.joinPrompt->startTick + 60)) {
            auto checkpoint = live.exportSaveState();
            auto invalid = checkpoint;
            invalid.callIndex = live.service().calls.size();
            if (replay.restoreSaveState(invalid, d) || replay.currentSnapshot().tick != a.tick) return false;
            if (!replay.restoreSaveState(checkpoint, d) || bool(a.activeDoorCut) != bool(b.activeDoorCut)
                || bool(a.joinPrompt) != bool(b.joinPrompt) ||
                live.autoCutTriggerCount() != replay.autoCutTriggerCount()) return false;
            if (a.joinPrompt && a.joinPrompt->startTick != b.joinPrompt->startTick) return false;
            Command pause;
            pause.pauseToggle = true;
            replay.advanceFrame(0.0, pause);
            const auto paused = replay.exportSaveState();
            Simulation resumed;
            if (!resumed.initialize(bundle, e.id, "paused", d) || !resumed.restoreSaveState(paused, d))
                return false;
            resumed.advanceFrame(0.0, pause);
            if (resumed.currentSnapshot().phase != a.phase) return false;
            replay.advanceFrame(0.0, pause);
        }
        if (!tape.recordStep(live, computeAutopilotCommand(live)) || !tape.playStep(replay)) return false;
        if (a.tick != b.tick || a.phase != b.phase || a.pathM != b.pathM || a.speedMps != b.speedMps ||
            a.generation != b.generation || a.carCount != b.carCount || a.callIndex != b.callIndex ||
            a.detachBlackout != b.detachBlackout || a.totalMassKg != b.totalMassKg ||
            a.mode != b.mode || a.commandMps != b.commandMps ||
            bool(a.activeDoorCut) != bool(b.activeDoorCut) || bool(a.joinPrompt) != bool(b.joinPrompt)) return false;
    }
    const auto& stops = live.stopRecords();
    const auto& cars = live.resolvedFormation().cars;
    std::cout << e.id << " ticks=" << tape.size() << " stops=" << stops.size()
              << " join=" << joined << " cut=" << cut << " cars=" << cars.size() << "\n";
    if (live.currentSnapshot().phase != RunPhase::Completed || tape.playStep(replay) ||
        stops.size()+1 != live.service().calls.size() || stops.empty() || stops.back().nodeId != e.terminus ||
        cut != e.taura || live.autoCutTriggerCount() != int(e.taura) || joined != e.joinAt ||
        live.rhythmJoinSuccessCount() != int(!joined.empty()) || cars.size() != e.cars ||
        cars.front().series != e.first || cars.back().series != e.last) return false;
    const auto& snap = live.currentSnapshot();
    const auto hud = buildHudDisplay(snap, live.service(), live.resolvedPath(), live.nodeNames());
    if (hud.nextStationName || hud.showPreview || snap.totalMassKg!=e.kg ||
        snap.totalLengthM!=e.cars*20 || live.resolvedPath().totalLengthM!=e.meters ||
        snap.generation!=unsigned(*e.joinAt!=0 || e.cars==4)) return false;
    for (size_t i=0;i<cars.size();++i)
        if (cars[i].series!=(i<11?e.first:e.last)) return false;
    std::istringstream names(e.sequence);
    std::string station;
    for (size_t i=0; i<stops.size(); ++i) {
        if (!(names>>station) || station!=stops[i].nodeId || stops[i].callIndex!=i+1 ||
            replay.stopRecords().size()!=stops.size() || replay.stopRecords()[i].tick!=stops[i].tick) return false;
        if (stops[i].nodeId != live.service().calls[i+1].nodeId || std::abs(stops[i].errorM)>kStopToleranceM)
            return false;
    }
    return !(names>>station);
}
}

int main() {
    using TS = TrainSeries;
    const auto a=TS::Series113, b=TS::SeriesE217, c=TS::SeriesE235_1000;
    const Expected cases[] = {
        {"svc_narita_airport_e217","narita_airport","sakura",true,15,b,b,78500,480000,"taura zushi yokohama tokyo chiba sakura narita narita_airport"},
        {"svc_kashima_jingu_113mix","kashima_jingu","sakura",false,15,a,b,92000,546000,"zushi tokyo chiba sakura narita sawara kashima_jingu"},
        {"svc_kimitsu_e235","kimitsu","zushi",false,15,c,c,81000,465000,"zushi tokyo chiba soga kisarazu kimitsu"},
        {"svc_tateyama_113_classic","tateyama","",false,4,b,b,98500,128000,"tokyo chiba kisarazu kimitsu tateyama"},
        {"svc_kazusa_ichinomiya_e217","kazusa_ichinomiya","",false,15,b,b,79000,480000,"tokyo chiba soga kazusa_ichinomiya"},
        {"svc_ohara_e235","ohara","",false,15,c,c,86000,465000,"tokyo chiba kazusa_ichinomiya ohara"},
        {"svc_katsuura_113","katsuura","",false,11,a,a,92500,418000,"tokyo chiba kazusa_ichinomiya ohara katsuura"}
    };
    std::ifstream file(OT_REPO_ROOT "/Data/Routes/yokosuka_sobu_network.json");
    std::ostringstream text;
    text << file.rdbuf();
    ScenarioBundle bundle;
    std::vector<Diagnostic> errors;
    if (!loadScenarioBundleFromJson(text.str(), bundle, errors)) return 2;
    int passed=0;
    for (const auto& e : cases) {
        if (run(bundle, e)) ++passed;
        else std::cerr << "[FAIL] " << e.id << "\n";
    }
    std::cout << "M5 Through runs and replay: " << passed << " passed, " << 7-passed << " failed\n";
    return passed==7 ? 0 : 1;
}
