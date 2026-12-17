#include "Data/OTDataValidator.h"
#include "Sim/OTHudModel.h"
#include "Sim/OTSimulation.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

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

} // namespace

int main() {
	const std::string root = OT_REPO_ROOT;

	// 1. G1-04: Verify all 5 hudCases from read-only examples/slice.json (ratio tolerance <= 0.0001)
	{
		std::string text = readFile(root + "/examples/slice.json");
		ScenarioBundle bundle;
		std::vector<Diagnostic> diags;
		expect(loadScenarioBundleFromJson(text, bundle, diags), "load examples/slice.json");
		auto vres = validateScenarioBundle(bundle);
		expect(vres.ok, "validate examples/slice.json");

		std::map<std::string, std::string> nodeNames;
		for (const auto& n : bundle.nodes) nodeNames[n.id] = n.name;
		const auto& svc = bundle.services[0];
		const auto& rp = vres.resolvedPaths[0];

		expect(bundle.hudCases.size() == 5, "slice.json has 5 hudCases");
		for (size_t i = 0; i < bundle.hudCases.size(); ++i) {
			const auto& hc = bundle.hudCases[i];
			Snapshot snap;
			snap.pathM = hc.pathM;
			snap.displayPathM = hc.pathM;
			snap.callIndex = static_cast<size_t>(hc.callIndex);
			snap.speedMps = 20.0; // 72 km/h
			for (const auto& sb : svc.speedBands) {
				if (hc.pathM >= sb.startM && hc.pathM < sb.endM) snap.limitMps = sb.limitMps;
				if (sb.noticeM.has_value() && hc.pathM >= *sb.noticeM && hc.pathM < sb.startM) {
					snap.notice = SpeedNotice{sb.startM, sb.limitMps};
				}
			}

			HudDisplayState hud = buildHudDisplay(snap, svc, rp, nodeNames);
			expect(hud.speedKmh == 72, "speedKmh == 72");
			expect(hud.nextStationName == hc.nextName, "hudCase[" + std::to_string(i) + "] nextName");
			expect(std::abs(hud.legRatio - hc.legRatio) <= 0.0001, "hudCase[" + std::to_string(i) + "] legRatio");
			expect(std::abs(hud.routeRatio - hc.routeRatio) <= 0.0001, "hudCase[" + std::to_string(i) + "] routeRatio");
			expect(hud.showPreview == hc.preview, "hudCase[" + std::to_string(i) + "] preview");
			expect(!hud.seekInteractive, "hudCase[" + std::to_string(i) + "] seek bar is display-only");
		}
	}

	// 2. G1-04: Normal vs ATC mode, command absent vs 0, preview boundaries, across all 3 series
	{
		std::string text = readFile(root + "/Data/Slice/kurihama_zushi_slice.json");
		ScenarioBundle bundle;
		std::vector<Diagnostic> diags;
		expect(loadScenarioBundleFromJson(text, bundle, diags), "load kurihama_zushi_slice.json");

		const std::string formIds[3] = {"f_113_11", "f_e217_11", "f_e235_11"};
		for (const auto& fid : formIds) {
			ScenarioBundle b = bundle;
			b.services[0].formationId = fid;
			b.services[0].events.clear();

			Simulation sim;
			std::vector<Diagnostic> sd;
			expect(sim.initialize(b, "g1_local_113_mix", "hud_" + fid, sd), "init HUD test for " + fid);

			// Normal mode
			sim.setSignalMode(SignalMode::Normal, std::nullopt);
			auto hNorm = buildHudDisplay(sim.currentSnapshot(), sim.service(), sim.resolvedPath(), sim.nodeNames());
			expect(hNorm.limitLabel == "制限" && hNorm.limitShape == HudIndicatorShape::WhiteCircle, fid + ": normal limit badge");
			expect(!hNorm.showAtcBadge && !hNorm.commandKmh.has_value(), fid + ": no ATC badge in normal mode");
			expect(hNorm.limitKmh.has_value() && *hNorm.limitKmh == 90, fid + ": limit 25 m/s == 90 km/h");

			// ATC mode with command absent (nullopt)
			sim.setSignalMode(SignalMode::Atc, std::nullopt);
			auto hAtcNone = buildHudDisplay(sim.currentSnapshot(), sim.service(), sim.resolvedPath(), sim.nodeNames());
			expect(hAtcNone.showAtcBadge && hAtcNone.commandLabel == "指示" && hAtcNone.commandShape == HudIndicatorShape::BlueDiamond,
				fid + ": ATC badge shown with blue diamond");
			expect(hAtcNone.limitKmh.has_value() && *hAtcNone.limitKmh == 90, fid + ": track limit retained in ATC mode");
			expect(!hAtcNone.commandKmh.has_value(), fid + ": absent ATC command stays nullopt");

			// ATC mode with command == 0 m/s (must distinguish 0 from absent)
			sim.setSignalMode(SignalMode::Atc, 0.0);
			auto hAtcZero = buildHudDisplay(sim.currentSnapshot(), sim.service(), sim.resolvedPath(), sim.nodeNames());
			expect(hAtcZero.commandKmh.has_value() && *hAtcZero.commandKmh == 0, fid + ": ATC 0 m/s distinct from absent");
		}
	}

	std::cout << "N03 HUD Contract Tests: " << g_passed << " passed, " << g_failed << " failed\n";
	return g_failed == 0 ? 0 : 1;
}
