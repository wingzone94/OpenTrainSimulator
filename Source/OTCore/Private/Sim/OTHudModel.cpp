#include "Sim/OTHudModel.h"

#include <algorithm>
#include <cmath>

namespace ot::sim {

namespace {

int32_t mpsToKmhRounded(double mps) {
	return static_cast<int32_t>(std::llround(std::max(0.0, mps * 3.6)));
}

} // namespace

HudDisplayState buildHudDisplay(
	const Snapshot& snap,
	const data::Service& service,
	const data::ResolvedPath& path,
	const std::map<std::string, std::string>& nodeNames) {

	HudDisplayState out;
	out.speedKmh = mpsToKmhRounded(snap.speedMps);
	out.seekInteractive = false;

	const size_t nCalls = service.calls.size();
	const bool atTerminus = (nCalls == 0) || (snap.callIndex + 1 >= nCalls);

	if (path.totalLengthM > 0.0) {
		out.routeRatio = std::clamp(snap.displayPathM / path.totalLengthM, 0.0, 1.0);
	} else {
		out.routeRatio = 0.0;
	}

	if (atTerminus) {
		out.nextStationName.reset();
		out.remainingM.reset();
		out.legRatio = 1.0;
	} else {
		const auto& prevCall = service.calls[snap.callIndex];
		const auto& nextCall = service.calls[snap.callIndex + 1];
		double prevM = path.cumulativeM[static_cast<size_t>(prevCall.vertex)];
		double nextM = path.cumulativeM[static_cast<size_t>(nextCall.vertex)];

		auto nit = nodeNames.find(nextCall.nodeId);
		out.nextArrivalS = nextCall.arrS;
		out.nextStationName = (nit != nodeNames.end()) ? nit->second : nextCall.nodeId;
		out.remainingM = std::max(0.0, nextM - snap.displayPathM);

		double denom = nextM - prevM;
		if (denom > 0.0) {
			out.legRatio = std::clamp((snap.displayPathM - prevM) / denom, 0.0, 1.0);
		} else {
			out.legRatio = 0.0;
		}
	}

	// Track speed limit
	out.limitLabel = "制限";
	out.limitShape = HudIndicatorShape::WhiteCircle;
	if (snap.limitMps.has_value()) {
		out.limitKmh = mpsToKmhRounded(*snap.limitMps);
	}

	// ATC command speed (distinct from track speed limit, distinguishes 0 from absent)
	if (snap.mode == SignalMode::Atc) {
		out.showAtcBadge = true;
		out.commandLabel = "指示";
		out.commandShape = HudIndicatorShape::BlueDiamond;
		if (snap.commandMps.has_value()) {
			out.commandKmh = mpsToKmhRounded(*snap.commandMps);
		} else {
			out.commandKmh.reset();
		}
	} else {
		out.showAtcBadge = false;
		out.commandKmh.reset();
	}

	// Speed limit preview (only when explicitly active and not at terminus)
	if (!atTerminus && snap.notice.has_value()) {
		out.showPreview = true;
		out.previewRemainingM = std::max(0.0, snap.notice->atM - snap.displayPathM);
		out.previewLimitKmh = mpsToKmhRounded(snap.notice->limitMps);
	} else {
		out.showPreview = false;
		out.previewRemainingM.reset();
		out.previewLimitKmh.reset();
	}

	return out;
}

} // namespace ot::sim
