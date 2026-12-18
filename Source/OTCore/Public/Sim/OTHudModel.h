#pragma once

#include "OTCoreExport.h"

#include "Data/OTDataTypes.h"
#include "Sim/OTSimTypes.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace ot::sim {

enum class HudIndicatorShape : uint8_t {
	WhiteCircle,
	BlueDiamond
};

// Pure read-only HUD view model derived from Snapshot (DATA_SCHEMA.md).
// Intentionally provides zero write-back or seek mutation APIs.
struct HudDisplayState {
	int32_t speedKmh = 0;

	std::optional<std::string> nextStationName;
	std::optional<double> remainingM;
	std::optional<int64_t> nextArrivalS; // Scheduled seconds on the service time axis, not a speed estimate.

	double legRatio = 0.0;
	double routeRatio = 0.0;

	// Track speed limit ("制限" + WhiteCircle)
	std::string limitLabel = "制限";
	HudIndicatorShape limitShape = HudIndicatorShape::WhiteCircle;
	std::optional<int32_t> limitKmh;

	// ATC command speed ("指示" + BlueDiamond), shown only in ATC mode
	bool showAtcBadge = false;
	std::string commandLabel = "指示";
	HudIndicatorShape commandShape = HudIndicatorShape::BlueDiamond;
	std::optional<int32_t> commandKmh; // nullopt when absent; 0 when 0 m/s

	// Explicit speed preview (hidden when unset, expired, or at terminus)
	bool showPreview = false;
	std::optional<double> previewRemainingM;
	std::optional<int32_t> previewLimitKmh;

	// Display-only bar enforcement flag
	bool seekInteractive = false;
};

OTCORE_API HudDisplayState buildHudDisplay(
	const Snapshot& snap,
	const data::Service& service,
	const data::ResolvedPath& path,
	const std::map<std::string, std::string>& nodeNames);

} // namespace ot::sim
