#pragma once

#include "OTCoreExport.h"

#include "Data/OTDataTypes.h"
#include "Data/OTJson.h"

#include <string>
#include <string_view>
#include <vector>

namespace ot::data {

// Supported schema version: 1.0
constexpr int kSupportedSchemaMajor = 1;
constexpr int kSupportedSchemaMinor = 0;

// ID validation: lowercase alphanumeric, hyphen, underscore, non-empty.
OTCORE_API bool isValidId(std::string_view id);

// Parse "major.minor" and verify against supported version.
OTCORE_API bool parseAndCheckSchemaVersion(std::string_view version, int& outMajor, int& outMinor);

// Series string conversion ("113", "e217", "e235_1000").
OTCORE_API bool parseTrainSeries(std::string_view s, TrainSeries& out);
OTCORE_API std::string_view trainSeriesToString(TrainSeries s);

// Compatibility check per DATA_SCHEMA.md:
// - Same series: always allowed
// - 113 + E217 (either order): allowed ONLY if fictionalMix == true
// - Any mix with E235_1000: forbidden
OTCORE_API bool isUnitMixAllowed(TrainSeries a, TrainSeries b, bool fictionalMix);

// Compose formation from units (11, 4, or 11+4 = 15 cars) and verify compatibility.
// Does not mutate any existing formation.
OTCORE_API bool composeFormation(
	const Formation& formation,
	const std::vector<Unit>& units,
	const std::vector<CarSpec>& carSpecs,
	bool fictionalMix,
	uint32_t generation,
	ResolvedFormation& outResolved,
	std::vector<Diagnostic>& outDiagnostics);

// Remove the specified unit from a two-unit train and keep the other unit's orientation.
OTCORE_API bool detachUnit(Formation& formation, const ServiceEvent& event);

// Validate manifest set for missing dependencies, dependency cycles, unknown versions,
// and local namespace protection.
OTCORE_API ValidationResult validateManifestGraph(const std::vector<Manifest>& manifests);

// Parse ScenarioBundle from JSON string (supports both full schema and examples/slice.json).
OTCORE_API bool loadScenarioBundleFromJson(
	std::string_view jsonText,
	ScenarioBundle& outBundle,
	std::vector<Diagnostic>& outDiagnostics);

// Validate ScenarioBundle according to DATA_SCHEMA.md v1.0.
OTCORE_API ValidationResult validateScenarioBundle(const ScenarioBundle& bundle);

} // namespace ot::data
