#include "Data/OTDataValidator.h"
#include "Sim/OTSimulation.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace ot::data;
using namespace ot::sim;

namespace {

int g_passed = 0;
int g_failed = 0;

void expect(bool cond, const std::string& label) {
	if (cond) {
		++g_passed;
	} else {
		++g_failed;
		std::cerr << "[FAIL] " << label << "\n";
	}
}

std::string readFile(const std::string& path) {
	std::ifstream ifs(path);
	std::ostringstream oss;
	oss << ifs.rdbuf();
	return oss.str();
}

// Deterministic autopilot controller that drives from station to station and stops within +-2m.
Command computeAutopilotCommand(const Simulation& sim) {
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

} // namespace

int main() {
	const std::string root = OT_REPO_ROOT;
	std::string text = readFile(root + "/Data/Slice/kurihama_zushi_slice.json");
	ScenarioBundle bundle;
	std::vector<Diagnostic> diags;
	expect(loadScenarioBundleFromJson(text, bundle, diags), "load kurihama_zushi_slice.json");

	// =========================================================================
	// 1. G1-02: Fixed-input determinism across 60fps, 30fps, and variable frame dt
	// =========================================================================
	struct RunTrace {
		std::vector<Command> recordedCommands;
		std::vector<double> posByTick;
		std::vector<double> speedByTick;
		bool anyNegativeSpeed = false;
	};

	RunTrace refTrace;
	{
		Simulation sim;
		std::vector<Diagnostic> d;
		expect(sim.initialize(bundle, "g1_local_113_mix", "run_ref", d), "init reference sim");

		bool sawTauraDoorCut = false;
		bool tauraDoorCutClearedAfterDepart = false;
		for (int i = 0; i < 60000 && sim.currentSnapshot().phase != RunPhase::Completed && sim.currentSnapshot().phase != RunPhase::Failed; ++i) {
			Command cmd = computeAutopilotCommand(sim);
			refTrace.recordedCommands.push_back(cmd);
			sim.stepFixedTick(cmd);
			const auto& snap = sim.currentSnapshot();
			refTrace.posByTick.push_back(snap.pathM);
			refTrace.speedByTick.push_back(snap.speedMps);
			if (snap.speedMps < 0.0) refTrace.anyNegativeSpeed = true;

			if (snap.callIndex == 3 && snap.activeDoorCut.has_value()) {
				sawTauraDoorCut = true;
			}
			if (sawTauraDoorCut && snap.callIndex == 3 && snap.phase == RunPhase::Running && !snap.activeDoorCut.has_value()) {
				tauraDoorCutClearedAfterDepart = true;
			}
		}

		expect(sim.currentSnapshot().phase == RunPhase::Completed, "G1-02: reference run completed all 6 stations");
		expect(!refTrace.anyNegativeSpeed, "G1-02: zero negative speed samples");
		expect(sim.stopRecords().size() == 5, "G1-02: stopped at 4 intermediate + 1 terminus stations");
		for (const auto& sr : sim.stopRecords()) {
			expect(std::abs(sr.errorM) <= 2.0, "G1-02: stop error within +-2m at " + sr.nodeId);
		}
		expect(sawTauraDoorCut && tauraDoorCutClearedAfterDepart, "G1-05: Taura AutoCut triggered on arrival and cleared on departure");
		expect(sim.autoCutTriggerCount() == 1, "G1-05: Taura AutoCut triggered exactly once");
		expect(sim.rhythmJoinSuccessCount() == 1, "G1-05: Zushi RhythmJoin succeeded once");
		expect(sim.currentSnapshot().carCount == 15, "G1-05: formation updated from 11 to 15 cars");
		expect(std::abs(sim.currentSnapshot().totalLengthM - 300.0) < 1e-6, "G1-05: 15-car totalLengthM == 300m");
		// 11 * 38000 + 4 * 32000 = 418000 + 128000 = 546000 kg
		expect(std::abs(sim.currentSnapshot().totalMassKg - 546000.0) < 1e-6, "G1-05: 15-car totalMassKg == 546000kg");
	}

	// Replay identical tick-indexed commands under 30fps (1/30s) and variable dt
	auto replayWithFrameSchedule = [&](const std::string& label, const std::vector<double>& frameDts) {
		Simulation sim;
		std::vector<Diagnostic> d;
		expect(sim.initialize(bundle, "g1_local_113_mix", "run_replay", d), label + " init");
		size_t cmdIdx = 0;
		size_t dtIdx = 0;
		double maxPosDiff = 0.0;
		double maxSpdDiff = 0.0;
		bool negSpeed = false;

		double accum = 0.0;
		while (cmdIdx < refTrace.recordedCommands.size()) {
			double dt = frameDts[dtIdx % frameDts.size()];
			++dtIdx;
			accum += dt;
			int steps = 0;
			while (accum >= kFixedDt - 1e-12 && steps < kMaxSubstepsPerFrame && cmdIdx < refTrace.recordedCommands.size()) {
				sim.stepFixedTick(refTrace.recordedCommands[cmdIdx]);
				const auto& snap = sim.currentSnapshot();
				maxPosDiff = std::max(maxPosDiff, std::abs(snap.pathM - refTrace.posByTick[cmdIdx]));
				maxSpdDiff = std::max(maxSpdDiff, std::abs(snap.speedMps - refTrace.speedByTick[cmdIdx]));
				if (snap.speedMps < 0.0) negSpeed = true;
				accum = std::max(0.0, accum - kFixedDt);
				++steps;
				++cmdIdx;
			}
		}
		expect(maxPosDiff <= 0.1, label + ": max position diff <= 0.1m");
		expect(maxSpdDiff <= 0.01, label + ": max speed diff <= 0.01m/s");
		expect(!negSpeed, label + ": zero negative speed");
		expect(sim.currentSnapshot().phase == RunPhase::Completed, label + ": completed identically");
	};

	replayWithFrameSchedule("G1-02_30fps", {1.0 / 30.0});
	replayWithFrameSchedule("G1-02_variable_dt", {0.011, 0.025, 0.033, 0.016, 0.048, 0.019, 0.029});

	// =========================================================================
	// 2. G1-05: RhythmJoin exact boundary ticks (113/114/120/126/127) + Save/Resume
	// =========================================================================
	{
		const int64_t testTicks[5] = {113, 114, 120, 126, 127};
		const bool expectedPass[5] = {false, true, true, true, false};

		// Drive once to Zushi stop (entering Joining phase) and snapshot SaveState
		Simulation baseSim;
		std::vector<Diagnostic> d;
		baseSim.initialize(bundle, "g1_local_113_mix", "run_join_boundary", d);
		for (int i = 0; i < 60000 && baseSim.currentSnapshot().phase != RunPhase::Joining; ++i) {
			Command cmd = computeAutopilotCommand(baseSim);
			baseSim.stepFixedTick(cmd);
		}
		expect(baseSim.currentSnapshot().phase == RunPhase::Joining, "reached Zushi Joining phase");
		expect(baseSim.currentSnapshot().carCount == 11, "11 cars before join");

		SaveState preJoinSave = baseSim.exportSaveState();

		for (int t = 0; t < 5; ++t) {
			Simulation s;
			std::vector<Diagnostic> sd;
			s.initialize(bundle, "g1_local_113_mix", "run_join_boundary", sd);
			// Drive to Zushi joining cleanly via recorded commands up to Joining
			for (int i = 0; i < 60000 && s.currentSnapshot().phase != RunPhase::Joining; ++i) {
				s.stepFixedTick(computeAutopilotCommand(s));
			}
			int64_t inputAt = testTicks[t];
			for (int64_t k = 1; k <= inputAt; ++k) {
				Command c;
				if (k == inputAt) c.joinInput = true;
				s.stepFixedTick(c);
			}
			bool succeeded = (s.currentSnapshot().carCount == 15 && s.currentSnapshot().phase == RunPhase::Completed);
			expect(succeeded == expectedPass[t], "G1-05 Zushi tick " + std::to_string(inputAt));
			if (!expectedPass[t]) {
				expect(s.currentSnapshot().carCount == 11, "G1-05 failed join preserves 11 cars");
				expect(s.currentSnapshot().phase == RunPhase::Joining, "G1-05 failed join allows retry");
				// Verify retry succeeds on targetTick 120
				for (int64_t k = 1; k <= 120; ++k) {
					Command c;
					if (k == 120) c.joinInput = true;
					s.stepFixedTick(c);
				}
				expect(s.currentSnapshot().carCount == 15 && s.currentSnapshot().phase == RunPhase::Completed,
					"G1-05 retry succeeds after failure");
			} else {
				// Save after success & restore -> ensure no duplicate join or autocut
				SaveState postJoinSave = s.exportSaveState();
				Simulation resumed;
				std::vector<Diagnostic> rd;
				resumed.initialize(bundle, "g1_local_113_mix", "run_join_boundary", rd);
				expect(resumed.restoreSaveState(postJoinSave, rd), "restore post-join save");
				expect(resumed.currentSnapshot().carCount == 15, "resumed keeps 15 cars");
				expect(resumed.currentSnapshot().phase == RunPhase::Completed, "resumed keeps Completed");
			}
		}
		(void)preJoinSave;
	}

	// =========================================================================
	// 3. G1-05: Sakura RhythmJoin uses the exact same contract
	// =========================================================================
	{
		ScenarioBundle sakuraBundle = bundle;
		sakuraBundle.nodes = {{"chiba", "千葉", NodeKind::Station}, {"sakura", "佐倉", NodeKind::Junction}};
		sakuraBundle.tiles.clear();
		sakuraBundle.edges = {{"e_cs", "chiba", "sakura", 1000.0, "g_cs", {}, {"fictional_sobu"}}};
		sakuraBundle.paths = {{"p_cs", {"e_cs"}}};
		sakuraBundle.services[0].pathId = "p_cs";
		sakuraBundle.services[0].calls = {
			{0, "chiba", 0, 0},
			{1, "sakura", 120, 120}
		};
		sakuraBundle.services[0].events = {
			{"sakura_join", 1, EventTrigger::Stopped, EventKind::RhythmJoin, {}, {"u_e217_4", 120, 6}}
		};
		sakuraBundle.services[0].speedBands = {{0.0, 1000.0, 25.0, std::nullopt}};

		Simulation sim;
		std::vector<Diagnostic> d;
		expect(sim.initialize(sakuraBundle, "g1_local_113_mix", "run_sakura", d), "init Sakura contract test");
		for (int i = 0; i < 20000 && sim.currentSnapshot().phase != RunPhase::Completed; ++i) {
			sim.stepFixedTick(computeAutopilotCommand(sim));
		}
		expect(sim.currentSnapshot().phase == RunPhase::Completed && sim.currentSnapshot().carCount == 15,
			"G1-05 Sakura RhythmJoin completed with 15 cars");
	}

	// =========================================================================
	// 4. Frame delay > 0.5s pauses and records timing fault; Overshoot -> Failed -> Retry
	// =========================================================================
	{
		Simulation sim;
		std::vector<Diagnostic> d;
		sim.initialize(bundle, "g1_local_113_mix", "run_faults", d);
		Command go;
		go.throttle = 1.0;
		sim.advanceFrame(0.6, go);
		expect(sim.currentSnapshot().phase == RunPhase::Paused && sim.currentSnapshot().timingFaultRecorded,
			"frameDt > 0.5s pauses and records timing fault");

		// Unpause and intentionally overshoot Kinugasa
		Command unpause;
		unpause.pauseToggle = true;
		sim.advanceFrame(1.0 / 60.0, unpause);
		expect(sim.currentSnapshot().phase != RunPhase::Paused, "unpause restores phase");

		for (int i = 0; i < 20000 && sim.currentSnapshot().phase != RunPhase::Failed; ++i) {
			sim.stepFixedTick(go);
		}
		expect(sim.currentSnapshot().phase == RunPhase::Failed, "overshoot transitions to Failed");
		sim.retryFromLastStop();
		expect(sim.currentSnapshot().phase == RunPhase::Ready && sim.currentSnapshot().pathM == 0.0,
			"retryFromLastStop recovers cleanly");
	}

	std::cout << "N03 Sim Determinism & Events Tests: " << g_passed << " passed, " << g_failed << " failed\n";
	return g_failed == 0 ? 0 : 1;
}
