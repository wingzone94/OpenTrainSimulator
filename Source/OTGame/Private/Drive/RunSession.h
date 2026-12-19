#pragma once

#include "Sim/OTSimulation.h"
#include "Sim/CouplingApproach.h"
#include <memory>

namespace ot::game {

// Heap-stable, immutable pack. Destruction order keeps all curve pointers valid.
class RunSession final {
public:
    using Pack = std::shared_ptr<const data::ScenarioBundle>;
    static std::unique_ptr<RunSession> start(Pack pack, std::string digest,
        const std::string& service, const std::string& run);
    static std::unique_ptr<RunSession> open(Pack pack, const std::string& digest,
        const std::string& service, const std::string& bytes, bool playback);
    RunSession(const RunSession&) = delete;
    RunSession& operator=(const RunSession&) = delete;
    const sim::Simulation& state() const { return simulation; }
    const Pack& pack() const { return bundle; }
    const std::string& hash() const { return packHash; }
    bool replaying() const { return playing; }
    bool finished() const;
    bool automatic() const { return assistance; }
    bool setAutomatic(bool on);
    const sim::Command& controls() const { return held; }
    void signal(sim::SignalMode mode, std::optional<double> speed);
    void retry();
    int advance(double dt, sim::Command controls, bool manualJoin=false);
    const sim::CouplingApproach& coupling() const { return approach; }
    bool distanceMode() const { return heldDistance; }
    std::string save() const;
private:
    friend class StationTravel;
    RunSession(Pack pack, std::string digest);
    enum class Op { Controls, Signal, Pause, Retry, TimingFault };
    struct Entry {
        uint64_t tick;
        Op op;
        double a, b;
        int flags;
    };
    void append(Op op, double a=0, double b=0, int flags=0);
    bool apply();
    bool consume();
    Pack bundle;
    std::string packHash;
    sim::Simulation simulation;
    std::vector<Entry> log;
    size_t cursor = 0;
    uint64_t endTick = 0;
    sim::Command held, pending;
    sim::CouplingApproach approach;
    bool heldDistance = false;
    bool playing = false, assistance = false, refreshAssist = false;
};

} // namespace ot::game
