#include "Sim/CouplingApproach.h"
#include "Sim/OTSimulation.h"
#include "Sim/OfunaProfile.h"
#include "Data/OTDataValidator.h"

#include <algorithm>
#include <cmath>

namespace ot::sim {

bool Simulation::initialize(
	const data::ScenarioBundle& bundle,
	const std::string& serviceId,
	const std::string& runId,
	std::vector<data::Diagnostic>& outDiagnostics) {

	auto vres = data::validateScenarioBundle(bundle);
	if (!vres.ok) {
		outDiagnostics.insert(outDiagnostics.end(), vres.diagnostics.begin(), vres.diagnostics.end());
		return false;
	}

	const data::Service* foundSvc = nullptr;
	for (const auto& s : bundle.services) {
		if (s.id == serviceId) {
			foundSvc = &s;
			break;
		}
	}
	if (!foundSvc) {
		outDiagnostics.push_back({data::Severity::Error, "missing_service", "service." + serviceId, "service not found"});
		return false;
	}

	const data::ResolvedPath* foundPath = nullptr;
	for (const auto& rp : vres.resolvedPaths) {
		if (rp.id == foundSvc->pathId) {
			foundPath = &rp;
			break;
		}
	}
	if (!foundPath) {
		outDiagnostics.push_back({data::Severity::Error, "missing_path", "path." + foundSvc->pathId, "resolved path not found"});
		return false;
	}

	const data::Formation* foundForm = nullptr;
	for (const auto& f : bundle.formations) {
		if (f.id == foundSvc->formationId) {
			foundForm = &f;
			break;
		}
	}
	if (!foundForm) {
		outDiagnostics.push_back({data::Severity::Error, "missing_formation", "formation." + foundSvc->formationId, "formation not found"});
		return false;
	}

	data::ResolvedFormation rf;
	if (!data::composeFormation(*foundForm, bundle.units, bundle.carSpecs, bundle.fictionalMix, 0, rf, outDiagnostics)) {
		return false;
	}

	bundle_ = &bundle;
	service_ = *foundSvc;
	resolvedPath_ = *foundPath;
	currentFormation_ = *foundForm;
	resolvedFormation_ = std::move(rf);

	carSpecMap_.clear();
	for (const auto& cs : bundle.carSpecs) carSpecMap_[cs.id] = &cs;
	curveMap_.clear();
	for (const auto& fc : bundle.curves) curveMap_[fc.id] = &fc;
	nodeNames_.clear();
	for (const auto& n : bundle.nodes) nodeNames_[n.id] = n.name;

	runId_ = runId;
	tick_ = 0;
	scheduled_.clear();
	beyondEndM_ = 0;
	accumulatorS_ = 0.0;
	phase_ = RunPhase::Ready;
	phaseBeforePause_ = RunPhase::Ready;
	// A run normally begins at the first station of its path.
	pathM_ = service_.calls.empty() ? 0.0 : resolvedPath_.cumulativeM[static_cast<size_t>(service_.calls.front().vertex)];
	displayPathM_ = pathM_;
	speedMps_ = 0.0;
	appliedPower_ = appliedBrake_ = accelMps2_ = 0.0;
	responsive_ = false;
	response_ = resolvedFormation_.cars.empty() ? ControlResponse{} : ControlResponse::of(resolvedFormation_.cars.front().series);
	callIndex_ = 0;
	stopHoldCounter_ = 0;
	formationGeneration_ = 0;
	signalMode_ = SignalMode::Normal;
	commandMps_.reset();
	activeDoorCut_.reset();
	joinPrompt_.reset();
	failReason_.clear();
	timingFaultRecorded_ = false;
	consumedEventKeys_.clear();
	stopRecords_.clear();
	autoCutTriggerCount_ = 0;
	rhythmJoinSuccessCount_ = 0;

	rebuildSnapshot();
	prevSnapshot_ = snapshot_;
	return true;
}

double Simulation::evaluateCurve(const std::string& curveId, double speedMps, double fallbackForceN) const {
	auto it = curveMap_.find(curveId);
	if (it == curveMap_.end() || it->second->samples.empty()) {
		return fallbackForceN;
	}
	const auto& samples = it->second->samples;
	if (speedMps <= samples.front().speedMps) return samples.front().forceN;
	if (speedMps >= samples.back().speedMps) return samples.back().forceN;
	for (size_t i = 1; i < samples.size(); ++i) {
		if (speedMps <= samples[i].speedMps) {
			double v0 = samples[i - 1].speedMps;
			double v1 = samples[i].speedMps;
			double f0 = samples[i - 1].forceN;
			double f1 = samples[i].forceN;
			double t = (speedMps - v0) / (v1 - v0);
			return f0 + t * (f1 - f0);
		}
	}
	return samples.back().forceN;
}

void Simulation::computeTotalForces(double speedMps, double throttle, double brake, double& outNetForceN) const {
	double clampedT = std::clamp(throttle, 0.0, 1.0);
	double clampedB = std::clamp(brake, 0.0, 1.0);
	double sumForce = 0.0;
	for (const auto& car : resolvedFormation_.cars) {
		double driveN = 28000.0;
		double brakeN = 42000.0;
		double dragN = 400.0 + 3.0 * speedMps * speedMps;
		auto csit = carSpecMap_.find(car.carSpecId);
		if (csit != carSpecMap_.end()) {
			const auto* cs = csit->second;
			driveN = evaluateCurve(cs->driveCurveId, speedMps, driveN);
			brakeN = evaluateCurve(cs->brakeCurveId, speedMps, brakeN);
			dragN = evaluateCurve(cs->dragCurveId, speedMps, dragN);
		}
		double f = driveN * clampedT - brakeN * clampedB - (speedMps > 0.0 || clampedT > 0.0 ? dragN : 0.0);
		sumForce += f;
	}
	outNetForceN = sumForce;
}

int Simulation::advanceFrame(double frameDtS, const Command& cmd) {
	if (!std::isfinite(frameDtS) || frameDtS < 0.0) {
		return 0;
	}
	if (frameDtS > kMaxFrameDelayS) {
		if (phase_ != RunPhase::Paused) {
			phaseBeforePause_ = phase_;
			phase_ = RunPhase::Paused;
		}
		timingFaultRecorded_ = true;
		accumulatorS_ = 0.0;
		rebuildSnapshot();
		return 0;
	}

	if (cmd.pauseToggle) {
		if (phase_ == RunPhase::Paused) {
			phase_ = phaseBeforePause_;
		} else if (phase_ != RunPhase::Completed && phase_ != RunPhase::Failed) {
			phaseBeforePause_ = phase_;
			phase_ = RunPhase::Paused;
		}
		rebuildSnapshot();
		return 0;
	}

	if (phase_ == RunPhase::Paused || phase_ == RunPhase::Failed || phase_ == RunPhase::Completed)
		return 0;
	const auto target = cmd.targetTick ? cmd.targetTick : tick_ + 1;
	if (target > tick_ && (cmd.targetTick || !scheduled_.count(target) || cmd.joinInput || cmd.retryJoin)) {
		auto& queued = scheduled_[target];
		queued.targetTick = target;
		queued.throttle = cmd.throttle;
		queued.brake = cmd.brake;
		queued.joinInput |= cmd.joinInput;
		queued.retryJoin |= cmd.retryJoin;
	}
	return advanceTicks(frameDtS, [&](uint64_t next) {
		Command step;
		auto it = scheduled_.find(next);
		if (it != scheduled_.end()) {
			step = it->second;
			scheduled_.erase(it);
		} else if (!cmd.targetTick) {
			step.throttle = cmd.throttle;
			step.brake = cmd.brake;
		}
		stepFixedTick(step);
		return true;
	});
}

int Simulation::advanceTicks(double frameDtS, const std::function<bool(uint64_t)>& step) {
	if (!std::isfinite(frameDtS) || frameDtS < 0) return 0;
	if (frameDtS > kMaxFrameDelayS) return advanceFrame(frameDtS, {});
	if (phase_ == RunPhase::Paused || phase_ == RunPhase::Failed || phase_ == RunPhase::Completed)
		return 0;
	accumulatorS_ += frameDtS;
	int steps = 0;
	while (accumulatorS_ >= kFixedDt - 1e-12 && steps < kMaxSubstepsPerFrame) {
		const auto next = tick_ + 1;
		if (!step(next) || tick_ != next) break;
		accumulatorS_ = std::max(0.0, accumulatorS_ - kFixedDt);
		++steps;
		if (phase_ == RunPhase::Paused || phase_ == RunPhase::Failed || phase_ == RunPhase::Completed)
			break;
	}
	return steps;
}

void Simulation::stepFixedTick(const Command& cmd, CouplingApproach* approach) {
	prevSnapshot_ = snapshot_;

	if (phase_ == RunPhase::Paused || phase_ == RunPhase::Completed || phase_ == RunPhase::Failed) {
		return;
	}

	++tick_;

	if (phase_ == RunPhase::Joining) {
		handleJoinInput(cmd,approach);
		rebuildSnapshot();
		return;
	}

	// The blackout is deterministic and consumes no input. Its start is the
	// established stop tick, so pause/save/replay cannot restart the transition.
	if (snapshot_.detachBlackout) {
		const auto* event = pendingDetach();
		if (event && tick_-stopRecords_.back().tick == kDetachChangeTick) {
			data::Formation candidate=currentFormation_;
			data::ResolvedFormation resolved;
			std::vector<data::Diagnostic> errors;
			if (!data::detachUnit(candidate,*event) || !data::composeFormation(candidate,bundle_->units,
			        bundle_->carSpecs,bundle_->fictionalMix,formationGeneration_+1,resolved,errors)) {
				phase_=RunPhase::Failed;
				failReason_="detach:"+event->id;
			} else {
				currentFormation_=std::move(candidate);
				resolvedFormation_=std::move(resolved);
				++formationGeneration_;
				consumedEventKeys_.insert(runId_+":"+event->id);
			}
		}
		rebuildSnapshot();
		return;
	}

	// A reserved platform may be occupied by the partner. Neither manual
	// throttle nor an early auto departure may skip this stop transaction.
	if (phase_==RunPhase::Stopped && !stopRecords_.empty()) {
		const auto elapsed=tick_-stopRecords_.back().tick;
		for (const auto& ev:service_.events) {
			if (!ev.waitTicks || ev.callIndex!=int64_t(callIndex_)) continue;
			if (elapsed<uint64_t(ev.waitTicks)) { rebuildSnapshot(); return; }
			if (ev.kind==data::EventKind::RhythmJoin && elapsed==uint64_t(ev.waitTicks)) {
				triggerStoppedEvents(callIndex_);
				rebuildSnapshot();
				return;
			}
		}
	}

	// Departure from Ready or Stopped when throttle > 0 and brake == 0
	if (phase_ == RunPhase::Ready || phase_ == RunPhase::Stopped) {
		if (cmd.throttle > 0.0 && cmd.brake <= 0.0) {
			// Clear AutoCut on departure
			if (activeDoorCut_.has_value()) {
				activeDoorCut_.reset();
			}
			phase_ = RunPhase::Running;
			stopHoldCounter_ = 0;
		} else {
			rebuildSnapshot();
			return;
		}
	}

	// Backing out of a switchback station. The displayed distance keeps the
	// stop until the siding is reached, so a saved run knows which way it goes.
	if (backingOut()) {
		const double target = resolvedPath_.cumulativeM[static_cast<size_t>(service_.calls[callIndex_].vertex)] -
			service_.calls[callIndex_].switchbackM;
		const double left = pathM_ - target;
		const double before = speedMps_;
		speedMps_ = std::min({6.9, speedMps_ + 0.4 * kFixedDt, std::sqrt(2.0 * 0.35 * std::max(0.0, left)) + 0.03});
		pathM_ = std::max(target, pathM_ - speedMps_ * kFixedDt);
		accelMps2_ = (speedMps_ - before) / kFixedDt;
		appliedPower_ = appliedBrake_ = 0.0;
		if (pathM_ <= target + 1e-9) {
			displayPathM_ = pathM_ = target;
			speedMps_ = accelMps2_ = 0.0;
		}
		rebuildSnapshot();
		return;
	}

	// Physics integration (ARCHITECTURE.md):
	// a = sum(drive - brake - drag) / sum(mass)
	// v' = max(0, v + a*dt)
	// s' = min(end, s + (v + v')*dt/2)
	if (responsive_) {
		// Brake demand cuts traction, as on a real interlocked controller.
		const double power = cmd.brake > 0.0 ? 0.0 : std::clamp(cmd.throttle, 0.0, 1.0);
		appliedPower_ = ControlResponse::approach(appliedPower_, power, response_.powerRiseS, response_.powerFallS, kFixedDt);
		appliedBrake_ = ControlResponse::approach(appliedBrake_, std::clamp(cmd.brake, 0.0, 1.0), response_.brakeRiseS, response_.brakeFallS, kFixedDt);
	} else {
		appliedPower_ = cmd.throttle;
		appliedBrake_ = cmd.brake;
	}
	double netForceN = 0.0;
	computeTotalForces(speedMps_, appliedPower_, appliedBrake_, netForceN);
	double accel = netForceN / resolvedFormation_.totalMassKg;
	accel += ofuna::acceleration(resolvedPath_, resolvedFormation_, pathM_);
	double newV = std::max(0.0, speedMps_ + accel * kFixedDt);
	const double rawM = pathM_ + beyondEndM_ + 0.5 * (speedMps_ + newV) * kFixedDt;
	double newS = std::min(resolvedPath_.totalLengthM, rawM);
	beyondEndM_ = rawM - newS;

	accelMps2_ = (newV - speedMps_) / kFixedDt;
	speedMps_ = newV;
	pathM_ = newS;
	displayPathM_ = pathM_;

	// Next stop evaluation
	if (callIndex_ + 1 < service_.calls.size()) {
		size_t nextIdx = callIndex_ + 1;
		int64_t nextVertex = service_.calls[nextIdx].vertex;
		double targetM = resolvedPath_.cumulativeM[static_cast<size_t>(nextVertex)];
		double errM = rawM - targetM;

		if (errM > kStopToleranceM) {
			phase_ = RunPhase::Failed;
			failReason_ = "overshoot:" + service_.calls[nextIdx].nodeId;
			rebuildSnapshot();
			return;
		}

		if (std::abs(errM) <= kStopToleranceM && speedMps_ <= kStopSpeedThresholdMps) {
			++stopHoldCounter_;
			if (stopHoldCounter_ >= kStopHoldTicks) {
				establishStop(nextIdx,targetM,errM);
			}
		} else {
			stopHoldCounter_ = 0;
		}
	}

	rebuildSnapshot();
}

bool Simulation::backingOut() const {
	if (phase_ != RunPhase::Running || callIndex_ >= service_.calls.size()) return false;
	const auto& call = service_.calls[callIndex_];
	return call.switchbackM > 0.0 && displayPathM_ == resolvedPath_.cumulativeM[static_cast<size_t>(call.vertex)];
}

bool Simulation::correctOvershoot() {
    const size_t next=callIndex_+1;
    if(phase_!=RunPhase::Failed || next>=service_.calls.size() ||
       failReason_!="overshoot:"+service_.calls[next].nodeId)return false;
    pathM_=resolvedPath_.cumulativeM[size_t(service_.calls[next].vertex)];
    beyondEndM_=0.;
    failReason_.clear();
    scheduled_.clear();
    establishStop(next,pathM_,0.);
    rebuildSnapshot();
    return true;
}

void Simulation::establishStop(size_t nextIdx,double targetM,double errM) {
	// Stop established!
	stopHoldCounter_ = 0;
	speedMps_ = 0.0;
	appliedPower_ = appliedBrake_ = accelMps2_ = 0.0;
	callIndex_ = nextIdx;
	displayPathM_ = targetM; // Display distance snaps to stop point; actual pathM_ keeps real error
	stopRecords_.push_back({callIndex_, service_.calls[callIndex_].nodeId, errM, tick_});
	phase_ = RunPhase::Stopped;

	triggerArrivalEvents(callIndex_);
	triggerStoppedEvents(callIndex_);

	// Terminus check: transition to Completed only after final events are resolved
	bool isTerminus = (callIndex_ == service_.calls.size() - 1);
	if (isTerminus && phase_ != RunPhase::Joining) {
		phase_ = RunPhase::Completed;
	}
}

void Simulation::triggerArrivalEvents(size_t arrivedCallIndex) {
	for (const auto& ev : service_.events) {
		if (ev.callIndex != static_cast<int64_t>(arrivedCallIndex) || ev.trigger != data::EventTrigger::Arrival) {
			continue;
		}
		std::string key = runId_ + ":" + ev.id;
		if (consumedEventKeys_.count(key)) continue;

		if (ev.kind == data::EventKind::AutoCut) {
			activeDoorCut_ = ActiveDoorCut{ev.autoCut.carIndex, ev.autoCut.doorGroup};
			consumedEventKeys_.insert(key);
			++autoCutTriggerCount_;
		}
	}
}

const data::ServiceEvent* Simulation::pendingDetach() const {
	const auto phase=phase_==RunPhase::Paused ? phaseBeforePause_ : phase_;
	if (phase!=RunPhase::Stopped || stopRecords_.empty() ||
	    tick_-stopRecords_.back().tick>=kDetachBlackoutTicks) return nullptr;
	for (const auto& e : service_.events)
		if (e.kind==data::EventKind::Detach && e.callIndex==static_cast<int64_t>(callIndex_)) return &e;
	return nullptr;
}

void Simulation::triggerStoppedEvents(size_t stoppedCallIndex) {
	for (const auto& ev : service_.events) {
		if (ev.callIndex != static_cast<int64_t>(stoppedCallIndex) || ev.trigger != data::EventTrigger::Stopped) {
			continue;
		}
		std::string key = runId_ + ":" + ev.id;
		if (consumedEventKeys_.count(key)) continue;

		if (ev.kind == data::EventKind::RhythmJoin) {
			if (tick_-stopRecords_.back().tick < uint64_t(ev.waitTicks)) continue;
			// Pre-validate candidate formation before starting presentation
			data::Formation candidateForm = ev.joined(currentFormation_);
			data::ResolvedFormation dummy;
			std::vector<data::Diagnostic> diags;
			if (!data::composeFormation(
					candidateForm,
					bundle_->units,
					bundle_->carSpecs,
					bundle_->fictionalMix,
					formationGeneration_ + 1,
					dummy,
					diags)) {
				// Formation validation failed -> abort before presentation
				continue;
			}
			joinPrompt_ = JoinPromptState{
				ev.id,
				ev.rhythmJoin.unitId,
				tick_,
				ev.rhythmJoin.targetTick,
				ev.rhythmJoin.halfWindowTicks,
				0,
				false
			};
			phase_ = RunPhase::Joining;
			return;
		}
	}
}

void Simulation::handleJoinInput(const Command& cmd, CouplingApproach* approach) {
	if (!joinPrompt_.has_value()) {
		phase_ = RunPhase::Stopped;
		return;
	}
	auto& jp = *joinPrompt_;
	int64_t elapsed = static_cast<int64_t>(tick_ - jp.startTick);

	if (approach) {
		if (approach->startTick!=jp.startTick || (approach->failed() && cmd.retryJoin)) {
			*approach = CouplingApproach{};
			approach->startTick = jp.startTick;
			jp.lastAttemptFailed = false;
		}
		if (approach->failed()) return;
		approach->step(cmd.throttle,cmd.brake);
		if (approach->failed()) {
			++jp.attempts;
			jp.lastAttemptFailed = true;
		}
		if (approach->result!=CouplingApproach::Result::Joined) return;
	} else if (cmd.retryJoin) {
		jp.startTick = tick_;
		jp.lastAttemptFailed = false;
		return;
	}

	if (approach || cmd.joinInput) {
		++jp.attempts;
		int64_t diff = std::abs(elapsed - jp.targetTick);
		if (approach || diff <= jp.halfWindowTicks) {
			// Build candidate formation without mutating existing snapshot until validated
			const auto event = std::find_if(service_.events.begin(), service_.events.end(),
				[&](const auto& e){ return e.id == jp.eventId && e.kind == data::EventKind::RhythmJoin; });
			if (event == service_.events.end()) return;
			data::Formation candidateForm = event->joined(currentFormation_);
			data::ResolvedFormation candidateResolved;
			std::vector<data::Diagnostic> diags;
			if (data::composeFormation(
					candidateForm,
					bundle_->units,
					bundle_->carSpecs,
					bundle_->fictionalMix,
					formationGeneration_ + 1,
					candidateResolved,
					diags)) {
				currentFormation_ = std::move(candidateForm);
				resolvedFormation_ = std::move(candidateResolved);
				++formationGeneration_;
				consumedEventKeys_.insert(runId_ + ":" + jp.eventId);
				++rhythmJoinSuccessCount_;
				joinPrompt_.reset();
				bool isTerminus = (callIndex_ == service_.calls.size() - 1);
				phase_ = isTerminus ? RunPhase::Completed : RunPhase::Stopped;
				return;
			}
		}
		// Failed attempt: keep old formation and allow retry
		if (approach) {
			approach->result=CouplingApproach::Result::InvalidFormation;
			jp.lastAttemptFailed=true;
			return;
		}
		jp.lastAttemptFailed = true;
		jp.startTick = tick_;
		return;
	}

	// Timeout past window without input -> fail attempt and allow retry
	if (elapsed > jp.targetTick + jp.halfWindowTicks) {
		++jp.attempts;
		jp.lastAttemptFailed = true;
		jp.startTick = tick_;
	}
}

void Simulation::setSignalMode(SignalMode mode, std::optional<double> commandMps) {
	signalMode_ = mode;
	commandMps_ = commandMps;
	rebuildSnapshot();
}

void Simulation::retryFromLastStop() {
	if (phase_ != RunPhase::Failed) return;
	beyondEndM_ = 0;
	scheduled_.clear();
	int64_t v = service_.calls[callIndex_].vertex;
	pathM_ = resolvedPath_.cumulativeM[static_cast<size_t>(v)];
	displayPathM_ = pathM_;
	speedMps_ = 0.0;
	appliedPower_ = appliedBrake_ = accelMps2_ = 0.0;
	stopHoldCounter_ = 0;
	failReason_.clear();
	phase_ = (callIndex_ == 0) ? RunPhase::Ready : RunPhase::Stopped;
	rebuildSnapshot();
}

bool Simulation::curtail(size_t call) {
	if (call <= callIndex_ || call + 1 >= service_.calls.size() || phase_ == RunPhase::Completed) return false;
	service_.calls.resize(call + 1);
	service_.calls.back().depS = service_.calls.back().arrS;
	rebuildSnapshot();
	return true;
}

SaveState Simulation::exportSaveState() const {
	SaveState st;
	st.phaseBeforePause = phaseBeforePause_;
	st.accumulatorS = accumulatorS_;
	st.beyondEndM = beyondEndM_;
	st.appliedPower = appliedPower_;
	st.appliedBrake = appliedBrake_;
	st.accelMps2 = accelMps2_;
	for (const auto& entry : scheduled_) st.scheduled.push_back(entry.second);
	st.activeDoorCut = activeDoorCut_;
	st.joinPrompt = joinPrompt_;
	st.failReason = failReason_;
	st.timingFaultRecorded = timingFaultRecorded_;
	st.autoCutTriggerCount = autoCutTriggerCount_;
	st.rhythmJoinSuccessCount = rhythmJoinSuccessCount_;
	st.runId = runId_;
	st.serviceId = service_.id;
	st.seed = service_.seed;
	st.tick = tick_;
	st.phase = phase_;
	st.pathM = pathM_;
	st.displayPathM = displayPathM_;
	st.speedMps = speedMps_;
	st.callIndex = callIndex_;
	st.stopHoldCounter = stopHoldCounter_;
	st.currentFormation = currentFormation_;
	st.formationGeneration = formationGeneration_;
	st.consumedEventKeys = consumedEventKeys_;
	st.stopRecords = stopRecords_;
	st.mode = signalMode_;
	st.commandMps = commandMps_;
	return st;
}

bool Simulation::restoreSaveState(const SaveState& state, std::vector<data::Diagnostic>& outDiagnostics) {
	if (!bundle_ || state.serviceId != service_.id || state.seed != service_.seed) {
		outDiagnostics.push_back({data::Severity::Error, "save_mismatch", "saveState", "save serviceId or seed does not match loaded service"});
		return false;
	}
	const auto effectivePhase = (state.phase == RunPhase::Paused) ? state.phaseBeforePause : state.phase;
	if (state.callIndex >= service_.calls.size() || !std::isfinite(state.pathM) ||
	    !std::isfinite(state.displayPathM) || !std::isfinite(state.speedMps) ||
	    state.pathM < 0 || state.pathM > resolvedPath_.totalLengthM ||
	    state.displayPathM < 0 || state.displayPathM > resolvedPath_.totalLengthM ||
	    state.speedMps < 0 || !std::isfinite(state.accumulatorS) || state.accumulatorS < 0 ||
	    effectivePhase == RunPhase::Paused ||
	    (effectivePhase == RunPhase::Joining) != state.joinPrompt.has_value() ||
	    (state.joinPrompt && state.joinPrompt->startTick > state.tick) ||
	    (state.commandMps && !std::isfinite(*state.commandMps))) {
		outDiagnostics.push_back({data::Severity::Error, "save_invalid", "saveState", "inconsistent saved simulation"});
		return false;
	}
	auto valid = [&]() {
		if (!(state.appliedPower >= 0 && state.appliedPower <= 1 && state.appliedBrake >= 0 && state.appliedBrake <= 1) ||
		    !std::isfinite(state.accelMps2)) return false;
		if (state.runId.empty() || state.phase > RunPhase::Paused || state.phaseBeforePause >= RunPhase::Paused ||
		    state.mode > SignalMode::Atc || (state.commandMps && *state.commandMps < 0) ||
		    !std::isfinite(state.beyondEndM) || state.beyondEndM < 0 ||
		    (state.beyondEndM && state.pathM != resolvedPath_.totalLengthM) ||
		    (state.beyondEndM > kStopToleranceM && effectivePhase != RunPhase::Failed) ||
		    state.stopHoldCounter < 0 || state.stopHoldCounter >= kStopHoldTicks ||
		    state.stopRecords.size() != state.callIndex ||
		    (effectivePhase == RunPhase::Failed) != !state.failReason.empty() ||
		    (effectivePhase == RunPhase::Ready && (state.callIndex || state.pathM != resolvedPath_.cumulativeM[static_cast<size_t>(service_.calls.front().vertex)])) ||
		    (effectivePhase == RunPhase::Completed && state.callIndex+1 != service_.calls.size()) ||
		    (state.callIndex+1 == service_.calls.size() && effectivePhase != RunPhase::Completed &&
		     effectivePhase != RunPhase::Joining)) return false;
		uint64_t previous = state.tick;
		for (const auto& c : state.scheduled) {
			if (c.targetTick <= previous || !std::isfinite(c.throttle) || !std::isfinite(c.brake) ||
			    c.throttle < 0 || c.throttle > 1 || c.brake < 0 || c.brake > 1 || c.pauseToggle) return false;
			previous = c.targetTick;
		}
		previous = 0;
		for (size_t i=0; i<state.stopRecords.size(); ++i) {
			const auto& r = state.stopRecords[i];
			if (r.callIndex != i+1 || r.nodeId != service_.calls[i+1].nodeId ||
			    r.tick <= previous || r.tick > state.tick || !std::isfinite(r.errorM) ||
			    std::abs(r.errorM) > kStopToleranceM) return false;
			previous = r.tick;
		}
		double at = resolvedPath_.cumulativeM[service_.calls[state.callIndex].vertex];
		if (state.pathM < at-service_.calls[state.callIndex].switchbackM-kStopToleranceM) return false;
		if (effectivePhase != RunPhase::Running && effectivePhase != RunPhase::Failed &&
		    (std::abs(state.pathM-at)>kStopToleranceM || state.speedMps || state.displayPathM!=at)) return false;
		if (state.callIndex+1 < service_.calls.size() && effectivePhase != RunPhase::Failed &&
		    state.pathM > resolvedPath_.cumulativeM[service_.calls[state.callIndex+1].vertex]+kStopToleranceM) return false;

		data::Formation expected;
		for (const auto& f : bundle_->formations) if (f.id == service_.formationId) expected = f;
		std::set<std::string> keys;
		int cuts=0, joins=0, detaches=0;
		bool matchedJoin=false, matchedCut=false;
		for (size_t i=1; i<=state.callIndex; ++i) {
			for (const auto& e : service_.events) {
				if (e.callIndex != static_cast<int64_t>(i)) continue;
				if (e.waitTicks && state.tick-state.stopRecords[i-1].tick<uint64_t(e.waitTicks)) {
					if (i!=state.callIndex || effectivePhase!=RunPhase::Stopped) return false;
					if (e.kind==data::EventKind::RhythmJoin) continue;
				}
				if (e.kind == data::EventKind::AutoCut) {
					++cuts;
					if (state.activeDoorCut && i==state.callIndex &&
					    state.activeDoorCut->doorGroup == e.autoCut.doorGroup &&
					    state.activeDoorCut->carIndex == e.autoCut.carIndex &&
					    (effectivePhase == RunPhase::Stopped || effectivePhase == RunPhase::Joining ||
					     effectivePhase == RunPhase::Completed)) matchedCut=true;
				} else if (e.kind==data::EventKind::Detach) {
					const auto elapsed=state.tick-state.stopRecords[i-1].tick;
					if (elapsed<kDetachBlackoutTicks && (i!=state.callIndex || effectivePhase!=RunPhase::Stopped)) return false;
					if (elapsed<kDetachChangeTick) continue;
					if (!data::detachUnit(expected,e)) return false;
					++detaches;
				} else if (state.joinPrompt && i==state.callIndex && state.joinPrompt->eventId==e.id) {
					const auto& p=*state.joinPrompt;
					if (p.addonUnitId!=e.rhythmJoin.unitId || p.targetTick!=e.rhythmJoin.targetTick ||
					    p.halfWindowTicks!=e.rhythmJoin.halfWindowTicks || p.attempts<0 ||
					    p.startTick<state.stopRecords.back().tick ||
					    p.startTick-state.stopRecords.back().tick<uint64_t(e.waitTicks)) return false;
					matchedJoin=true;
					continue;
				} else {
					++joins;
					expected = e.joined(expected);
				}
				keys.insert(state.runId+":"+e.id);
			}
		}
		if (matchedJoin!=bool(state.joinPrompt) || matchedCut!=bool(state.activeDoorCut) ||
		    keys!=state.consumedEventKeys || cuts!=state.autoCutTriggerCount ||
		    joins!=state.rhythmJoinSuccessCount || uint32_t(joins+detaches)!=state.formationGeneration ||
		    expected.id!=state.currentFormation.id || expected.units.size()!=state.currentFormation.units.size()) return false;
		for (size_t i=0;i<expected.units.size();++i)
			if (expected.units[i].unitId!=state.currentFormation.units[i].unitId ||
			    expected.units[i].reverse!=state.currentFormation.units[i].reverse) return false;
		return true;
	};
	if (!valid()) {
		outDiagnostics.push_back({data::Severity::Error,"save_history","saveState","invalid stop, event or formation history"});
		return false;
	}
	data::ResolvedFormation rf;
	if (!data::composeFormation(
			state.currentFormation,
			bundle_->units,
			bundle_->carSpecs,
			bundle_->fictionalMix,
			state.formationGeneration,
			rf,
			outDiagnostics)) {
		return false;
	}
	runId_ = state.runId;
	tick_ = state.tick;
	phase_ = state.phase;
	pathM_ = state.pathM;
	displayPathM_ = state.displayPathM;
	speedMps_ = state.speedMps;
	callIndex_ = state.callIndex;
	stopHoldCounter_ = state.stopHoldCounter;
	currentFormation_ = state.currentFormation;
	resolvedFormation_ = std::move(rf);
	formationGeneration_ = state.formationGeneration;
	consumedEventKeys_ = state.consumedEventKeys;
	stopRecords_ = state.stopRecords;
	signalMode_ = state.mode;
	commandMps_ = state.commandMps;
	accumulatorS_ = state.accumulatorS;
	beyondEndM_ = state.beyondEndM;
	appliedPower_ = state.appliedPower;
	appliedBrake_ = state.appliedBrake;
	accelMps2_ = state.accelMps2;
	scheduled_.clear();
	for (const auto& cmd : state.scheduled) scheduled_[cmd.targetTick] = cmd;
	phaseBeforePause_ = state.phaseBeforePause;
	joinPrompt_ = state.joinPrompt;
	activeDoorCut_ = state.activeDoorCut;
	failReason_ = state.failReason;
	timingFaultRecorded_ = state.timingFaultRecorded;
	autoCutTriggerCount_ = state.autoCutTriggerCount;
	rhythmJoinSuccessCount_ = state.rhythmJoinSuccessCount;
	rebuildSnapshot();
	prevSnapshot_ = snapshot_;
	return true;
}

void Simulation::refreshSpeedAndNotice() {
	snapshot_.limitMps.reset();
	snapshot_.notice.reset();

	bool isTerminus = (callIndex_ == service_.calls.size() - 1) &&
	                  (phase_ == RunPhase::Completed || phase_ == RunPhase::Stopped || phase_ == RunPhase::Joining);

	for (const auto& sb : service_.speedBands) {
		bool inBand = (pathM_ >= sb.startM && pathM_ < sb.endM) ||
		              (std::abs(pathM_ - resolvedPath_.totalLengthM) < 1e-6 && std::abs(sb.endM - resolvedPath_.totalLengthM) < 1e-6);
		if (inBand) {
			snapshot_.limitMps = sb.limitMps;
		}
		if (!isTerminus && sb.noticeM.has_value()) {
			if (pathM_ >= *sb.noticeM && pathM_ < sb.startM) {
				snapshot_.notice = SpeedNotice{sb.startM, sb.limitMps};
			}
		}
	}
}

void Simulation::rebuildSnapshot() {
	snapshot_.runId = runId_;
	snapshot_.tick = tick_;
	snapshot_.detachBlackout = pendingDetach()!=nullptr;
	snapshot_.phase = phase_;
	snapshot_.pathM = pathM_;
	snapshot_.displayPathM = displayPathM_;
	snapshot_.speedMps = speedMps_;
	snapshot_.formationId = resolvedFormation_.formationId;
	snapshot_.generation = formationGeneration_;
	snapshot_.carCount = resolvedFormation_.cars.size();
	snapshot_.totalLengthM = resolvedFormation_.totalLengthM;
	snapshot_.totalMassKg = resolvedFormation_.totalMassKg;
	snapshot_.callIndex = callIndex_;
	snapshot_.mode = signalMode_;
	snapshot_.commandMps = commandMps_;
	snapshot_.activeDoorCut = activeDoorCut_;
	snapshot_.joinPrompt = joinPrompt_;
	snapshot_.failReason = failReason_;
	snapshot_.timingFaultRecorded = timingFaultRecorded_;
	snapshot_.appliedPower = appliedPower_;
	snapshot_.appliedBrake = appliedBrake_;
	snapshot_.accelMps2 = accelMps2_;
	refreshSpeedAndNotice();
}

} // namespace ot::sim
