#include "Data/OTDataValidator.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace ot::data;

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

bool hasDiagCode(const std::vector<Diagnostic>& diags, const std::string& code) {
	for (const auto& d : diags) {
		if (d.code == code) return true;
	}
	return false;
}

} // namespace

int main() {
	const std::string root = OT_REPO_ROOT;

	// 1. Validate read-only design fixture: examples/slice.json
	{
		std::string text = readFile(root + "/examples/slice.json");
		expect(!text.empty(), "read examples/slice.json");
		ScenarioBundle bundle;
		std::vector<Diagnostic> parseDiags;
		expect(loadScenarioBundleFromJson(text, bundle, parseDiags), "parse examples/slice.json");
		auto vres = validateScenarioBundle(bundle);
		expect(vres.ok, "validate examples/slice.json");
		expect(vres.resolvedPaths.size() == 1 && std::abs(vres.resolvedPaths[0].totalLengthM - 12000.0) < 1e-6,
			"slice.json totalLengthM == 12000");
		// The negative cases below mutate specific nodes, calls, edges and units.
		expect(bundle.nodes.size() >= 2 && bundle.edges.size() >= 2 &&
			!bundle.services.empty() && bundle.services[0].calls.size() >= 3 &&
			bundle.units.size() >= 2, "slice.json supports contract mutations");
		if (g_failed) return 1;

		// Invalid variants (schema version, duplicate node, gap, non-positive length, clock reversal, bad mix)
		{
			auto b2 = bundle;
			b2.schemaVersion = "2.0";
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "version"), "reject schemaVersion 2.0");
		}
		{
			auto b2 = bundle;
			b2.schemaVersion = "1.1";
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "version"), "reject unknown minor 1.1");
		}
		{
			auto b2 = bundle;
			b2.nodes[1].id = "taura";
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "duplicate"), "reject duplicate node id");
		}
		{
			auto b2 = bundle;
			b2.edges[1].fromNodeId = "taura";
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "gap"), "reject disconnected edge");
		}
		{
			auto b2 = bundle;
			b2.edges[0].lengthM = 0.0;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "length"), "reject zero edge length");
		}
		{
			auto b2 = bundle;
			b2.edges[0].lengthM = -5.0;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "length"), "reject negative edge length");
		}
		{
			auto b2 = bundle;
			b2.services[0].calls[2].arrS = 1;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "clock"), "reject reversed clock");
		}
		{
			auto b2 = bundle;
			b2.services[0].calls[1].nodeId = "zushi";
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "station"), "reject mismatched station");
		}
		{
			auto b2 = bundle;
			b2.fictionalMix = false;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "incompatible_mix"), "reject 113+E217 when fictionalMix=false");
		}
		{
			auto b2 = bundle;
			b2.units[1].series = TrainSeries::SeriesE235_1000;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "incompatible_mix"), "reject 113+E235_1000 even when fictionalMix=true");
		}
	}

	// 2. Validate Data/Slice/kurihama_zushi_slice.json
	{
		std::string text = readFile(root + "/Data/Slice/kurihama_zushi_slice.json");
		expect(!text.empty(), "read Data/Slice/kurihama_zushi_slice.json");
		ScenarioBundle bundle;
		std::vector<Diagnostic> parseDiags;
		expect(loadScenarioBundleFromJson(text, bundle, parseDiags), "parse kurihama_zushi_slice.json");
		auto vres = validateScenarioBundle(bundle);
		expect(vres.ok, "validate kurihama_zushi_slice.json");
		expect(bundle.tiles.size() >= 2 && !bundle.services.empty() &&
			!bundle.services[0].calls.empty(), "route slice supports contract mutations");
		if (g_failed) return 1;

		// Tile gap & overlap rejection
		{
			auto b2 = bundle;
			b2.tiles[1].startM = 510.0;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "tile_gap_or_overlap"), "reject tile gap");
		}
		{
			auto b2 = bundle;
			b2.tiles[1].startM = 490.0;
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "tile_gap_or_overlap"), "reject tile overlap");
		}
		// Overnight (day-crossing) & pass-through station (skipping intermediate stops)
		{
			auto b2 = bundle;
			b2.services[0].events.clear();
			b2.services[0].calls = {
				{0, "kurihama", 86100, 86100}, // 23:55:00
				{3, "taura", 86500, 86530},    // 24:01:40 (skipping kinugasa, yokosuka)
				{5, "zushi", 87000, 87000}     // 24:10:00 (skipping higashi_zushi)
			};
			auto r = validateScenarioBundle(b2);
			expect(r.ok, "accept pass-through stations and day-crossing timestamps");
		}
		// Missing endpoint call rejection
		{
			auto b2 = bundle;
			b2.services[0].events.clear();
			b2.services[0].calls.pop_back();
			auto r = validateScenarioBundle(b2);
			expect(!r.ok && hasDiagCode(r.diagnostics, "stops"), "reject calls missing terminus");
		}
	}

	// 3. Formation compatibility matrix: 3 series x 11/4/15, 113+E217 both orders, E235 forbidden
	{
		std::vector<Unit> units;
		auto makeUnit = [](const std::string& id, TrainSeries s, UnitRole r, size_t n) {
			Unit u{id, s, r, std::vector<std::string>(n, "c")};
			return u;
		};
		units.push_back(makeUnit("m113", TrainSeries::Series113, UnitRole::Main, 11));
		units.push_back(makeUnit("a113", TrainSeries::Series113, UnitRole::Addon, 4));
		units.push_back(makeUnit("m217", TrainSeries::SeriesE217, UnitRole::Main, 11));
		units.push_back(makeUnit("a217", TrainSeries::SeriesE217, UnitRole::Addon, 4));
		units.push_back(makeUnit("m235", TrainSeries::SeriesE235_1000, UnitRole::Main, 11));
		units.push_back(makeUnit("a235", TrainSeries::SeriesE235_1000, UnitRole::Addon, 4));

		auto tryCompose = [&](const std::vector<std::string>& uids, bool mix, size_t expectedCars) {
			Formation f{"test_f", {}};
			for (const auto& id : uids) f.units.push_back({id, false});
			ResolvedFormation rf;
			std::vector<Diagnostic> d;
			bool ok = composeFormation(f, units, {}, mix, 1, rf, d);
			if (ok) {
				expect(rf.cars.size() == expectedCars, "car count match");
				expect(std::abs(rf.totalLengthM - expectedCars * 20.0) < 1e-6, "length sum match");
				expect(std::abs(rf.totalMassKg - expectedCars * 35000.0) < 1e-6, "mass sum match");
			}
			return ok;
		};

		// Same-series 11 / 4 / 15
		expect(tryCompose({"m113"}, false, 11), "113 11-car");
		expect(tryCompose({"a113"}, false, 4), "113 4-car");
		expect(tryCompose({"m113", "a113"}, false, 15), "113 15-car");
		expect(tryCompose({"m217", "a217"}, false, 15), "E217 15-car");
		expect(tryCompose({"m235", "a235"}, false, 15), "E235 15-car");

		// 113 + E217 both orders
		expect(tryCompose({"m113", "a217"}, true, 15), "113(11)+E217(4) allowed with fictionalMix=true");
		expect(tryCompose({"m217", "a113"}, true, 15), "E217(11)+113(4) allowed with fictionalMix=true");
		expect(!tryCompose({"m113", "a217"}, false, 15), "113(11)+E217(4) rejected with fictionalMix=false");
		expect(!tryCompose({"m217", "a113"}, false, 15), "E217(11)+113(4) rejected with fictionalMix=false");

		// E235 mix always forbidden
		expect(!tryCompose({"m235", "a217"}, true, 15), "E235+E217 rejected");
		expect(!tryCompose({"m217", "a235"}, true, 15), "E217+E235 rejected");
		expect(!tryCompose({"m113", "a235"}, true, 15), "113+E235 rejected");
		expect(!tryCompose({"m235", "a113"}, true, 15), "E235+113 rejected");

		// Invalid unit combinations (11+11, 4+4)
		expect(!tryCompose({"m217", "m217"}, false, 22), "11+11 rejected");
		expect(!tryCompose({"a217", "a217"}, false, 8), "4+4 rejected");
	}

	// 4. Manifest dependency graph (valid, missing dep, cycle, local namespace protection)
	{
		Manifest core{"1.0", "core_base", 1, PackKind::Core, {}, {}, {"r_core"}};
		Manifest route{"1.0", "route_yokosuka", 1, PackKind::Route, {{"core_base", "1.0"}}, {}, {"r_route"}};
		expect(validateManifestGraph({core, route}).ok, "valid manifest graph");

		Manifest missingDep{"1.0", "route_x", 1, PackKind::Route, {{"absent_pack", "1.0"}}, {}, {}};
		auto rMissing = validateManifestGraph({missingDep});
		expect(!rMissing.ok && hasDiagCode(rMissing.diagnostics, "missing_dependency"), "reject missing dependency");

		Manifest cycA{"1.0", "pack_a", 1, PackKind::Route, {{"pack_b", "1.0"}}, {}, {}};
		Manifest cycB{"1.0", "pack_b", 1, PackKind::Route, {{"pack_a", "1.0"}}, {}, {}};
		auto rCyc = validateManifestGraph({cycA, cycB});
		expect(!rCyc.ok && hasDiagCode(rCyc.diagnostics, "dependency_cycle"), "reject dependency cycle");

		Manifest badLocal{"1.0", "route_override", 1, PackKind::Local, {}, {}, {}};
		auto rLocal = validateManifestGraph({badLocal});
		expect(!rLocal.ok && hasDiagCode(rLocal.diagnostics, "local_namespace"), "reject local pack outside local namespace");
	}

	std::cout << "N02 DataContract Tests: " << g_passed << " passed, " << g_failed << " failed\n";
	return g_failed == 0 ? 0 : 1;
}
