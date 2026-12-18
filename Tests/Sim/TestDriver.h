#pragma once
#include "Sim/OTSimulation.h"
#include <algorithm>

namespace ot::sim {

// Deterministic autopilot controller that drives from station to station and stops within +-2m.
inline Command computeAutopilotCommand(const Simulation& sim) {
	Command cmd;
	const auto& snap = sim.currentSnapshot();
	if (snap.phase == RunPhase::Ready || snap.phase == RunPhase::Stopped) {
		cmd.throttle = 0.8;
		return cmd;
	}
	if (snap.phase == RunPhase::Joining) {
		const auto& jp = *snap.joinPrompt;
		int64_t elapsed = static_cast<int64_t>(snap.tick - jp.startTick);
		if (elapsed + 1 == jp.targetTick) {
			cmd.joinInput = true;
		}
		return cmd;
	}
	if (snap.phase != RunPhase::Running) {
		return cmd;
	}

	const auto& calls = sim.service().calls;
	size_t nextIdx = snap.callIndex + 1;
	if (nextIdx >= calls.size()) return cmd;
	double targetM = sim.resolvedPath().cumulativeM[static_cast<size_t>(calls[nextIdx].vertex)];
	double remM = targetM - snap.pathM;
	double v = snap.speedMps;

	// Conservative braking distance estimate (decel ~ 0.95 m/s^2 at full brake)
	double decel = 0.95;
	double brakeDist = (v * v) / (2.0 * decel);

	if (remM <= 1.2) {
		cmd.brake = 1.0;
	} else if (remM <= brakeDist + 15.0) {
		// Proportional braking to converge smoothly inside +-2m
		double desiredDecel = (v * v) / (2.0 * std::max(0.5, remM));
		cmd.brake = std::clamp(desiredDecel / 1.05, 0.15, 1.0);
	} else if (v < 20.0) {
		cmd.throttle = 0.85;
	} else if (v > 21.0) {
		cmd.brake = 0.2;
	}
	return cmd;
}

} // namespace ot::sim
