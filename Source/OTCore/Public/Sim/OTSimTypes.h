#pragma once

#include "Data/OTDataTypes.h"

#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace ot::sim {

constexpr double kFixedDt = 1.0 / 60.0;
constexpr int kMaxSubstepsPerFrame = 4;
constexpr double kMaxFrameDelayS = 0.5;
constexpr double kStopToleranceM = 2.0;
constexpr double kStopSpeedThresholdMps = 0.1;
constexpr int kStopHoldTicks = 30;
constexpr uint64_t kDetachChangeTick = 30;
constexpr uint64_t kDetachBlackoutTicks = 60;

enum class RunPhase : uint8_t {
	Ready,
	Running,
	Stopped,
	Joining,
	Completed,
	Failed,
	Paused
};

enum class SignalMode : uint8_t {
	Normal,
	Atc
};

struct Command {
	uint64_t targetTick = 0;
	double throttle = 0.0; // [0, 1]
	double brake = 0.0;    // [0, 1]
	bool joinInput = false;
	bool pauseToggle = false;
	bool retryJoin = false;
};

struct SpeedNotice {
	double atM = 0.0;
	double limitMps = 0.0;
};

struct ActiveDoorCut {
	int64_t carIndex = 0;
	std::string doorGroup;
};

struct JoinPromptState {
	std::string eventId;
	std::string addonUnitId;
	uint64_t startTick = 0;
	int64_t targetTick = 120;
	int64_t halfWindowTicks = 6;
	int attempts = 0;
	bool lastAttemptFailed = false;
};

struct StopRecord {
	size_t callIndex = 0;
	std::string nodeId;
	double errorM = 0.0;
	uint64_t tick = 0;
};

// Read-only Snapshot emitted every tick (DATA_SCHEMA.md)
struct Snapshot {
	std::string runId;
	uint64_t tick = 0;
	RunPhase phase = RunPhase::Ready;
	double pathM = 0.0;
	double displayPathM = 0.0;
	double speedMps = 0.0;
	std::string formationId;
	uint32_t generation = 0;
	size_t carCount = 0;
	double totalLengthM = 0.0;
	double totalMassKg = 0.0;
	size_t callIndex = 0;
	SignalMode mode = SignalMode::Normal;
	std::optional<double> limitMps;
	std::optional<double> commandMps;
	std::optional<SpeedNotice> notice;
	std::optional<ActiveDoorCut> activeDoorCut;
	std::optional<JoinPromptState> joinPrompt;
	std::string failReason;
	bool timingFaultRecorded = false;
	bool detachBlackout = false;
	// Effort at the wheels. Equal to the command unless the response model is on.
	double appliedPower = 0.0;
	double appliedBrake = 0.0;
	double accelMps2 = 0.0;
};

struct SaveState {
	RunPhase phaseBeforePause = RunPhase::Ready;
	double accumulatorS = 0;
	double beyondEndM = 0;
	double appliedPower = 0;
	double appliedBrake = 0;
	double accelMps2 = 0;
	std::vector<Command> scheduled;
	std::optional<ActiveDoorCut> activeDoorCut;
	std::optional<JoinPromptState> joinPrompt;
	std::string failReason;
	bool timingFaultRecorded = false;
	int autoCutTriggerCount = 0;
	int rhythmJoinSuccessCount = 0;
	std::string runId;
	std::string serviceId;
	uint64_t seed = 0;
	uint64_t tick = 0;
	RunPhase phase = RunPhase::Ready;
	double pathM = 0.0;
	double displayPathM = 0.0;
	double speedMps = 0.0;
	size_t callIndex = 0;
	int stopHoldCounter = 0;
	data::Formation currentFormation;
	uint32_t formationGeneration = 0;
	std::set<std::string> consumedEventKeys;
	std::vector<StopRecord> stopRecords;
	SignalMode mode = SignalMode::Normal;
	std::optional<double> commandMps;
};

} // namespace ot::sim
