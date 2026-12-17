#include "Data/OTDataValidator.h"
#include "Sim/OTSimulation.h"

#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

using namespace ot::data;
using namespace ot::sim;

namespace {

int g_passed = 0;
int g_failed = 0;

void expect(bool cond, const std::string& label) {
	if (cond) ++g_passed;
	else {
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
	std::string text = readFile(root + "/Data/Routes/yokosuka_sobu_network.json");
	expect(!text.empty(), "read Data/Routes/yokosuka_sobu_network.json");

	ScenarioBundle bundle;
	std::vector<Diagnostic> diags;
	expect(loadScenarioBundleFromJson(text, bundle, diags), "parse yokosuka_sobu_network.json");
	auto vres = validateScenarioBundle(bundle);
	expect(vres.ok, "validate yokosuka_sobu_network.json");

	// Verify all 7 required Phase 1 destinations are present and initialize cleanly
	const std::set<std::string> expectedTermini = {
		"narita_airport", "kashima_jingu", "kimitsu", "tateyama",
		"kazusa_ichinomiya", "ohara", "katsuura"
	};
	std::set<std::string> foundTermini;
	for (const auto& svc : bundle.services) {
		Simulation sim;
		std::vector<Diagnostic> sd;
		expect(sim.initialize(bundle, svc.id, "m4_" + svc.id, sd), "init service: " + svc.id);
		expect(sim.resolvedPath().vertexNodeIds.front() == "kurihama", svc.id + " starts at Kurihama");
		foundTermini.insert(sim.resolvedPath().vertexNodeIds.back());
	}
	expect(foundTermini == expectedTermini, "all 7 Phase 1 through termini resolved");

	std::cout << "M4 Route Network Tests: " << g_passed << " passed, " << g_failed << " failed\n";
	return g_failed == 0 ? 0 : 1;
}
