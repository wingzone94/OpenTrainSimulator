#pragma once

#include "Sim/OTSimulation.h"

namespace ot::sim {

// Record the inputs consumed by actual physics ticks. Paused wall time and
// camera motion are not part of the simulation clock. A retry from an earlier
// station starts a new recording. The scenario must outlive both simulations.
class ReplayTape {
public:
    explicit ReplayTape(const data::Service& service)
        : serviceId_(service.id), seed_(service.seed) {}

    bool recordStep(Simulation& sim, const Command& command) {
        const auto& before = sim.currentSnapshot();
        if (sim.service().id != serviceId_ || sim.service().seed != seed_
            || before.tick != frames_.size() || command.pauseToggle
            || before.phase == RunPhase::Paused || before.phase == RunPhase::Failed
            || before.phase == RunPhase::Completed) return false;
        frames_.push_back({command, before.mode, before.commandMps});
        sim.stepFixedTick(command);
        return true;
    }

    bool playStep(Simulation& sim) const {
        const auto tick = sim.currentSnapshot().tick;
        if (tick >= frames_.size() || sim.service().id != serviceId_ ||
            sim.service().seed != seed_ || sim.currentSnapshot().phase == RunPhase::Paused ||
            sim.currentSnapshot().phase == RunPhase::Failed ||
            sim.currentSnapshot().phase == RunPhase::Completed) return false;
        const auto& f = frames_[tick];
        if (sim.currentSnapshot().mode != f.mode || sim.currentSnapshot().commandMps != f.commandMps)
            sim.setSignalMode(f.mode, f.commandMps);
        sim.stepFixedTick(f.command);
        return sim.currentSnapshot().tick == tick + 1;
    }

    size_t size() const { return frames_.size(); }

private:
    struct Frame {
        Command command;
        SignalMode mode;
        std::optional<double> commandMps;
    };
    std::string serviceId_;
    uint64_t seed_;
    std::vector<Frame> frames_;
};

} // namespace ot::sim
