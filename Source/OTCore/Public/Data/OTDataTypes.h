#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ot::data {

// --- Diagnostics ---
enum class Severity : uint8_t {
	Info,
	Warning,
	Error
};

struct Diagnostic {
	Severity severity = Severity::Error;
	std::string code;
	std::string path;
	std::string message;
};

// --- Manifest (DATA_SCHEMA.md) ---
enum class PackKind : uint8_t {
	Core,
	Route,
	Vehicle,
	Local
};

struct PackDependency {
	std::string packId;
	std::string schemaVersion;
};

struct PackFileEntry {
	std::string relativePath;
	std::string sha256;
};

struct Manifest {
	std::string schemaVersion; // "major.minor" (v1.0)
	std::string packId;
	int64_t revision = 0;
	PackKind kind = PackKind::Route;
	std::vector<PackDependency> requiresPacks;
	std::vector<PackFileEntry> files;
	std::vector<std::string> rightsIds;
};

// --- Route Graph & Geometry ---
enum class NodeKind : uint8_t {
	Station,
	Junction,
	Portal
};

struct Node {
	std::string id;
	std::string name;
	NodeKind kind = NodeKind::Station;
};

struct TileRange {
	std::string id;
	double startM = 0.0;
	double endM = 0.0;
	std::string assetId;
};

struct Edge {
	std::string id;
	std::string fromNodeId;
	std::string toNodeId;
	double lengthM = 0.0;
	std::string geometryId;
	std::vector<std::string> tileIds;
	std::vector<std::string> operatorIds;
};

struct Path {
	std::string id;
	std::vector<std::string> edgeIds;
};

// --- Vehicles & Formations ---
enum class TrainSeries : uint8_t {
	Series113,
	SeriesE217,
	SeriesE235_1000, SeriesE233_7000, Sotetsu12000, Sotetsu20000, Series521,
    Tokyu3020, Tokyu5050_4000, Tokyu3000, Tokyu3000Renewal, Tokyu5080,
    // Append only. Existing replay and save indices are stable.
    Series313_3000,
    Series211_5000,
    Series315_3000,
    SeriesE233_1000,
    SeriesE233_6000,
    Series205_Yokohama,
    Series113_Okayama,
    Series223_5000,
    Series227_500,
    SeriesE131_0,
    Series115_Okayama,
    Series223_0,
    Series227_500_L,
    Series115_Shinano,
    Series115_Nagano,
    Series115_Shonan,
    SeriesSR1,
    SeriesET127,
    Series189,
    // Tokyo - Shimonoseki.
    Series113_Shonan, Series185, SeriesE257_2000, Series211_3000, Series215, Series311, Series313_5000,
    Series113_Kansai, Series207, Series221, Series223_2000, Series225_0, Series321,
    SeriesE231_1000, SeriesE233_3000, SeriesE131_500, SeriesE131_1000,
    Series373, Series383, SeriesHC85, SeriesHOT7000, Series285,
    SeriesKiHa11_300,
    // Ten-car sets of the Tokaido line; the same bodies as the five-car sets.
    SeriesE231_1000_Ten, SeriesE233_3000_Ten,
    // Keihin-Tohoku, Yamanote, Chuo, Sobu, Tozai, Toyo, Tsurumi and Nambu lines.
    Series209_Keihin, Series209_500_Keihin, Series209_500, Series205_Yamanote, SeriesE231_500,
    SeriesE235_0, Series201, SeriesE233_0, SeriesE233_0_Four, SeriesE257_0,
    SeriesE353, SeriesE231_0, SeriesE231_900, SeriesE235_Sobu, SeriesE231_800,
    Metro05, Metro07, Metro15000, Toyo2000, Series103_Tsurumi,
    Series205_1100, Series101_Nambu, Series205_1000, SeriesE127_0, SeriesE131_200,
    Series211_Nagano,
    // Shonan, Odakyu, Chiyoda and Joban lines.
    Series183, Series251, SeriesE257_2500, Odakyu4000, Metro16000, SeriesE233_2000, SeriesE231_Joban, Odakyu60000,
    Tokyu5050_Renewal,
    Tokyu5050, Metro10000, Metro17000, Metro17000_8, Seibu6000, Seibu40000, Tobu9000, Tobu50070, Odakyu3000, SeriesE233_5000,
    // Appended to preserve the stored numeric values of all earlier trains.
    SeriesHK100,
    Series681,
    Series683_8000,
    SeriesKiHa120,
    SeriesKiHa52,
    SeriesE127_100,
    Series103_Keiyo,
    Series201_Keiyo,
    Series205_Keiyo,
    Series209_Keiyo,
    Series205_Musashino,
    Series209_Musashino,
    SeriesE231_Musashino,
    SeriesKiHa75,
    Series201_Yamatoji,
    Series521_Hokuriku,
    Series413,
    Series475,
    Series415_800,
    Series485,
    Series489,
    SeriesEF81_24,
    Count
};

enum class UnitRole : uint8_t {
	Main,
	Addon
};

struct CurveSample {
	double speedMps = 0.0;
	double forceN = 0.0;
};

struct ForceCurve {
	std::string id;
	std::vector<CurveSample> samples;
};

struct CarSpec {
	std::string id;
	TrainSeries series = TrainSeries::SeriesE217;
	double lengthM = 20.0;
	double massKg = 35000.0;
	std::string driveCurveId;
	std::string brakeCurveId;
	std::string dragCurveId;
	std::vector<std::string> doorGroups;
	std::string modelId;
};

struct Unit {
	std::string id;
	TrainSeries series = TrainSeries::SeriesE217;
	UnitRole role = UnitRole::Main;
	std::vector<std::string> carIds;
};

struct FormationUnitRef {
	std::string unitId;
	bool reverse = false;
};

struct Formation {
	std::string id;
	std::vector<FormationUnitRef> units;
};

// --- Service, Calls, SpeedBands, Events ---
struct Call {
	int64_t vertex = 0;
	std::string nodeId;
	int64_t arrS = 0;
	int64_t depS = 0;
	// A dead-end platform beside a grade: the train first backs this far
	// into the refuge siding, then goes on past the station.
	double switchbackM = 0.0;
};

struct SpeedBand {
	double startM = 0.0;
	double endM = 0.0;
	double limitMps = 0.0;
	std::optional<double> noticeM;
};

enum class EventTrigger : uint8_t {
	Arrival,
	Stopped,
	Departure
};

enum class EventKind : uint8_t {
	AutoCut,
	RhythmJoin,
	Detach
};

struct AutoCutPayload {
	int64_t carIndex = 0;
	std::string doorGroup;
};

struct RhythmJoinPayload {
	std::string unitId;
	int64_t targetTick = 120;
	int64_t halfWindowTicks = 6;
	bool atFront = false;
	bool reverse = false;
};

struct ServiceEvent {
	std::string id;
	int64_t callIndex = 0;
	EventTrigger trigger = EventTrigger::Arrival;
	EventKind kind = EventKind::AutoCut;
	AutoCutPayload autoCut;
	RhythmJoinPayload rhythmJoin;
	std::string detachUnitId{};
	// Minimum elapsed stop ticks before joining, or before leaving after detachment.
	int64_t waitTicks = 0;

	// Validation, actual contact and replay must produce the same unit order.
	Formation joined(Formation current) const {
		current.id += "_joined_" + id;
		FormationUnitRef ref{rhythmJoin.unitId, rhythmJoin.reverse};
		current.units.insert(rhythmJoin.atFront ? current.units.begin() : current.units.end(), ref);
		return current;
	}
};

struct Service {
	std::string id;
	std::string pathId;
	std::string formationId;
	std::vector<Call> calls;
	std::vector<ServiceEvent> events;
	std::vector<SpeedBand> speedBands;
	uint64_t seed = 0;
	std::string era;
	std::string serviceClass;
};

struct HudCase {
	double pathM = 0.0;
	int64_t callIndex = 0;
	std::optional<std::string> nextName;
	double legRatio = 0.0;
	double routeRatio = 0.0;
	bool preview = false;
};

// --- Complete Data Bundle ---
struct ScenarioBundle {
	std::string schemaVersion;
	bool fixtureOnly = false;
	std::optional<Manifest> manifest;
	std::vector<Node> nodes;
	std::vector<Edge> edges;
	std::vector<TileRange> tiles;
	std::vector<Path> paths;
	std::vector<ForceCurve> curves;
	std::vector<CarSpec> carSpecs;
	std::vector<Unit> units;
	std::vector<Formation> formations;
	bool fictionalMix = false;
	std::vector<Service> services;
	std::vector<HudCase> hudCases; // optional regression cases (e.g. examples/slice.json)
};

// --- Resolved Read-Only Runtime Structures ---
struct ResolvedPath {
	std::string id;
	std::vector<std::string> edgeIds;
	std::vector<std::string> vertexNodeIds; // size = edgeIds.size() + 1
	std::vector<double> cumulativeM;        // D[0] = 0, D[i+1] = D[i] + lengthM[i]
	double totalLengthM = 0.0;
};

struct PhysicalCar {
	std::string physicalId; // generation:unitIdx:carIdx
	std::string carSpecId;
	TrainSeries series = TrainSeries::SeriesE217;
	double lengthM = 20.0;
	double massKg = 35000.0;
	bool reversed = false;
	UnitRole unitRole = UnitRole::Main;
	int32_t unitNumber = 0; // number within the original unit, retained through reversal
	int32_t unitCars = 0;
};

struct ResolvedFormation {
	std::string formationId;
	uint32_t generation = 0;
	std::vector<PhysicalCar> cars;
	double totalLengthM = 0.0;
	double totalMassKg = 0.0;
};

struct ValidationResult {
	bool ok = false;
	std::vector<Diagnostic> diagnostics;
	std::vector<ResolvedPath> resolvedPaths;
};

} // namespace ot::data
