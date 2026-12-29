#pragma once

#include "OTCoreExport.h"

#include "Data/OTDataTypes.h"
#include "Sim/OTSimTypes.h"
#include "Sim/ControlResponse.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ot::sim {

struct CouplingApproach;

class OTCORE_API Simulation {
public:
	// Initialize from a validated ScenarioBundle and a chosen serviceId.
	bool initialize(
		const data::ScenarioBundle& bundle,
		const std::string& serviceId,
		const std::string& runId,
		std::vector<data::Diagnostic>& outDiagnostics);

	// Advance by variable frame delta time using 60Hz fixed-step accumulator.
	// Max 4 substeps per frame; if frameDt > 0.5s, transitions to Paused and records timing fault.
	// Returns number of fixed ticks executed.
	int advanceFrame(double frameDtS, const Command& cmd);
	// Callback must consume exactly the supplied tick, or return false at end of tape.
	int advanceTicks(double frameDtS, const std::function<bool(uint64_t)>& step);

	// Execute exactly one fixed 60Hz tick.
	void stepFixedTick(const Command& cmd, CouplingApproach* approach=nullptr);

	// External ATC / command speed injection (independent of track SpeedBand).
	void setSignalMode(SignalMode mode, std::optional<double> commandMps);

	// End the working early, at a later call of the same service.
	bool curtail(size_t call);

	// Reset / Retry from Failed state back to previous station or start.
	bool correctOvershoot();
	void retryFromLastStop();

	// Save & Restore (prevents duplicate event execution on resume).
	SaveState exportSaveState() const;
	bool restoreSaveState(const SaveState& state, std::vector<data::Diagnostic>& outDiagnostics);

	// Off by default: earlier saves replay with instantaneous effort. Choose it
	// once after initialize(), before the first tick.
	void setControlResponse(bool enabled) { responsive_ = enabled; }
	bool controlResponse() const { return responsive_; }
	const ControlResponse& response() const { return response_; }

	// Read-only accessors
	const Snapshot& currentSnapshot() const { return snapshot_; }
	const Snapshot& previousSnapshot() const { return prevSnapshot_; }
	const data::ResolvedPath& resolvedPath() const { return resolvedPath_; }
	const data::ResolvedFormation& resolvedFormation() const { return resolvedFormation_; }
	const data::Service& service() const { return service_; }
	const std::vector<StopRecord>& stopRecords() const { return stopRecords_; }
	const std::map<std::string, std::string>& nodeNames() const { return nodeNames_; }
	bool backingOut() const; // in reverse, towards the siding of a switchback
	int autoCutTriggerCount() const { return autoCutTriggerCount_; }
	int rhythmJoinSuccessCount() const { return rhythmJoinSuccessCount_; }

private:
	double evaluateCurve(const std::string& curveId, double speedMps, double fallbackForceN) const;
	void computeTotalForces(double speedMps, double throttle, double brake, double& outNetForceN) const;
	void refreshSpeedAndNotice();
	void establishStop(size_t nextIdx,double targetM,double errM);
	void triggerArrivalEvents(size_t arrivedCallIndex);
	void triggerStoppedEvents(size_t stoppedCallIndex);
	const data::ServiceEvent* pendingDetach() const;
	void handleJoinInput(const Command& cmd, CouplingApproach* approach);
	void rebuildSnapshot();

	const data::ScenarioBundle* bundle_ = nullptr;
	data::Service service_;
	data::ResolvedPath resolvedPath_;
	data::Formation currentFormation_;
	data::ResolvedFormation resolvedFormation_;
	std::map<std::string, const data::CarSpec*> carSpecMap_;
	std::map<std::string, const data::ForceCurve*> curveMap_;
	std::map<std::string, std::string> nodeNames_;

	std::string runId_;
	uint64_t tick_ = 0;
	double accumulatorS_ = 0.0;
	std::map<uint64_t, Command> scheduled_;
	double beyondEndM_ = 0.0;
	RunPhase phase_ = RunPhase::Ready;
	RunPhase phaseBeforePause_ = RunPhase::Running;
	double pathM_ = 0.0;
	double displayPathM_ = 0.0;
	double speedMps_ = 0.0;
	size_t callIndex_ = 0;
	int stopHoldCounter_ = 0;
	bool responsive_ = false;
	ControlResponse response_;
	double appliedPower_ = 0.0;
	double appliedBrake_ = 0.0;
	double accelMps2_ = 0.0;
	uint32_t formationGeneration_ = 0;

	SignalMode signalMode_ = SignalMode::Normal;
	std::optional<double> commandMps_;
	std::optional<ActiveDoorCut> activeDoorCut_;
	std::optional<JoinPromptState> joinPrompt_;
	std::string failReason_;
	bool timingFaultRecorded_ = false;

	std::set<std::string> consumedEventKeys_;
	std::vector<StopRecord> stopRecords_;
	int autoCutTriggerCount_ = 0;
	int rhythmJoinSuccessCount_ = 0;

	Snapshot prevSnapshot_;
	Snapshot snapshot_;
};

} // namespace ot::sim
