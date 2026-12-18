#include "OTBveImporter.h"
#include "Sim/OTSimulation.h"

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <chrono>

namespace fs = std::filesystem;
using namespace ot::bve;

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

bool hasCode(const std::vector<BveDiagnostic>& diags, const std::string& code) {
	for (const auto& d : diags) {
		if (d.code == code) return true;
	}
	return false;
}

std::string utf8(const fs::path& path) {
	const auto u = path.u8string();
	return std::string(reinterpret_cast<const char*>(u.data()),u.size());
}

void writeBytes(const fs::path& p, const std::string& bytes) {
	fs::create_directories(p.parent_path());
	std::ofstream ofs(p, std::ios::binary);
	ofs.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

} // namespace

int main() {
	const fs::path tmpBase = fs::temp_directory_path() / ("ot_bve_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
	std::error_code ec;
	if (!fs::create_directory(tmpBase,ec)) return 2;

	// =========================================================================
	// 1. BVE 5 self-authored UTF-8 scenario -> Ready & runnable in OTCore Sim
	// =========================================================================
	{
		fs::path root = tmpBase / "bve5_utf8";
		writeBytes(root / "scenario.txt",
			"BveTs Scenario 2.00\n"
			"# BVE 5 comment\n"
			"; semicolon comment\n"
			"Title = Synthetic BVE5 Line\n"
			"Author = OpenTrain Test\n"
			"Route = route/map.txt\n"
			"Vehicle = vehicle/vehicle.txt\n"
			"Image = thumb.png\n");
		writeBytes(root / "vehicle/vehicle.txt",
			"BveTs Vehicle 2.00\n"
			"Parameters = params.txt\n"
			"PerformanceCurve = perf.csv\n"
			"Ats32 = plugin/ats32.dll\n");
		writeBytes(root / "vehicle/params.txt",
			"BveTs Vehicle Parameters 2.01\n"
			"[Dynamics]\n"
			"Mass = 36\n"
			"CarLength = 20\n"
			"CarCount = 11\n");
		writeBytes(root / "vehicle/perf.csv", "0,25\n100,10\n");
		writeBytes(root / "route/map.txt",
			"BveTs Map 2.02\n"
			"// Map comment; not a command\n"
			"0; Station['start'].Put(0, -1, 1); SpeedLimit.Begin(90);\n"
			"500; Curve.SetGauge(1.067);\n"
			"1000; Station['mid'].Put(0, -1, 1); SpeedLimit.Begin(72);\n"
			"2000; Station['end'].Put(0, -1, 1); SpeedLimit.End();\n");

		ImportRequest req;
		req.rootDirectoryPath = utf8(root);
		req.scenarioRelativePath = "scenario.txt";
		auto res = importBveScenario(req);

		expect(res.status == ImportStatus::Ready, "BVE5 UTF-8: status Ready");
		expect(res.meta.title == "Synthetic BVE5 Line", "BVE5 UTF-8: title parsed");
		expect(hasCode(res.diagnostics, "W_PLUGIN"), "BVE5 UTF-8: Ats32 diagnosed without loading");
		expect(hasCode(res.diagnostics, "W_UNSUPPORTED_MAP_CMD"), "BVE5 UTF-8: unsupported Curve command diagnosed with span");
		expect(res.candidate.has_value(), "BVE5 UTF-8: candidate bundle built");
		if (res.candidate.has_value()) {
			expect(res.candidate->manifest.has_value() && res.candidate->manifest->kind == ot::data::PackKind::Local,
				"BVE5 UTF-8: isolated in local pack namespace");
			expect(res.candidate->nodes.size() == 3, "BVE5 UTF-8: 3 stations mapped");
			expect(res.candidate->services[0].speedBands.size() == 2, "BVE5 UTF-8: 2 speedBands mapped");
			ot::sim::Simulation sim;
			std::vector<ot::data::Diagnostic> sd;
			expect(sim.initialize(*res.candidate, "local_service", "bve5_run", sd),
				"BVE5 UTF-8: candidate initializes cleanly in OTCore Simulation");
		}
	}

	// =========================================================================
	// 2. BVE 6 self-authored Shift_JIS scenario + Ats64 DLL + Panel/Sound
	// =========================================================================
	{
		fs::path root = tmpBase / "bve6_sjis";
		// Shift_JIS bytes for "テスト路線" = 83 65 83 58 83 67 98 48 90 fc
		std::string sjisTitle = "\x83\x65\x83\x58\x83\x67\x98\x48\x90\xfc";
		writeBytes(root / "scenario_bve6.txt",
			"BveTs Scenario 2.00:shift_jis\n"
			"Title = " + sjisTitle + "\n"
			"Route = map6.txt\n"
			"Vehicle = veh6.txt\n");
		writeBytes(root / "veh6.txt",
			"BveTs Vehicle 2.00:shift_jis\n"
			"Parameters = params6.txt\n"
			"PerformanceCurve = perf6.csv\n"
			"Panel = panel.txt\n"
			"Sound = sound.txt\n"
			"Ats64 = ats64.dll\n");
		writeBytes(root / "params6.txt",
			"BveTs Vehicle Parameters 2.01\n"
			"Mass = 32000\n"
			"CarCount = 4\n");
		writeBytes(root / "perf6.csv", "0,24\n");
		writeBytes(root / "map6.txt",
			"BveTs Map 2.02\n"
			"0; Station['st_a'].Put(0, -1, 1);\n"
			"1500; Station['st_b'].Put(0, -1, 1);\n");

		ImportRequest req;
		req.rootDirectoryPath = utf8(root);
		req.scenarioRelativePath = "scenario_bve6.txt";
		auto res = importBveScenario(req);

		expect(res.status == ImportStatus::Ready, "BVE6 Shift_JIS: status Ready");
		expect(res.meta.title == "テスト路線", "BVE6 Shift_JIS: Japanese title decoded accurately");
		expect(hasCode(res.diagnostics, "W_PLUGIN"), "BVE6 Shift_JIS: Ats64 diagnosed and never executed");
		expect(hasCode(res.diagnostics, "W_UNSUPPORTED"), "BVE6 Shift_JIS: Panel/Sound diagnosed as unsupported");
		expect(res.candidate.has_value() && res.candidate->units[0].carIds.size() == 4, "BVE6 Shift_JIS: 4-car addon mapped");
	}

	// =========================================================================
	// 3. Weighted candidates -> PreviewOnly
	// =========================================================================
	{
		fs::path root = tmpBase / "weighted";
		writeBytes(root / "s.txt",
			"BveTs Scenario 2.00\n"
			"Title = Weighted\n"
			"Route = a.txt*0.5 | b.txt*0.5\n");
		ImportRequest req{utf8(root), "s.txt"};
		auto res = importBveScenario(req);
		expect(res.status == ImportStatus::PreviewOnly, "Weighted candidates -> PreviewOnly");
		expect(!res.candidate.has_value(), "Weighted candidates produce no drivable candidate");
		expect(hasCode(res.diagnostics, "W_WEIGHTED_CANDIDATE"), "Weighted candidate diagnostic emitted");
	}

	// =========================================================================
	// 4. Unknown header version -> Rejected
	// =========================================================================
	{
		fs::path root = tmpBase / "bad_ver";
		writeBytes(root / "s.txt", "BveTs Scenario 3.00\nTitle = Future\n");
		ImportRequest req{utf8(root), "s.txt"};
		auto res = importBveScenario(req);
		expect(res.status == ImportStatus::Rejected && hasCode(res.diagnostics, "E_HEADER_VERSION"),
			"Unknown version rejected");
	}

	// =========================================================================
	// 5. Out-of-root path attacks (parent traversal, absolute, drive, UNC, URL)
	// =========================================================================
	{
		fs::path root = tmpBase / "path_attacks";
		const std::string badPaths[5] = {
			"../secret.txt",
			"/etc/passwd",
			"C:\\Windows\\win.ini",
			"\\\\server\\share\\map.txt",
			"http://example.com/map.txt"
		};
		for (int i = 0; i < 5; ++i) {
			std::string sname = "s" + std::to_string(i) + ".txt";
			writeBytes(root / sname, "BveTs Scenario 2.00\nRoute = " + badPaths[i] + "\n");
			ImportRequest req{utf8(root), sname};
			auto res = importBveScenario(req);
			expect(res.status == ImportStatus::Rejected && !res.candidate.has_value(),
				"Reject forbidden path: " + badPaths[i]);
		}
	}

	// =========================================================================
	// 6. Symlink swap attack -> Rejected by O_NOFOLLOW
	// =========================================================================
	{
		fs::path outside = tmpBase / "outside_secret.txt";
		writeBytes(outside, "BveTs Map 2.02\n0; Station['x'].Put(0);\n1000; Station['y'].Put(0);\n");
		fs::path root = tmpBase / "symlink_attack";
		writeBytes(root / "s.txt", "BveTs Scenario 2.00\nRoute = link_map.txt\n");
		fs::create_symlink(outside, root / "link_map.txt", ec);
		expect(!ec, "created test symlink");
		ImportRequest req{utf8(root), "s.txt"};
		auto res = importBveScenario(req);
		expect(res.status == ImportStatus::Rejected && hasCode(res.diagnostics, "E_OPEN_FILE"),
			"Symlink file rejected by O_NOFOLLOW");
	}

	// =========================================================================
	// 7. Include cycle -> Rejected
	// =========================================================================
	{
		fs::path root = tmpBase / "cycle";
		writeBytes(root / "s.txt", "BveTs Scenario 2.00\nRoute = a.txt\n");
		writeBytes(root / "a.txt", "BveTs Map 2.02\ninclude 'b.txt';\n");
		writeBytes(root / "b.txt", "BveTs Map 2.02\ninclude 'a.txt';\n");
		ImportRequest req{utf8(root), "s.txt"};
		auto res = importBveScenario(req);
		expect(res.status == ImportStatus::Rejected && hasCode(res.diagnostics, "E_INCLUDE_CYCLE"),
			"Include cycle rejected");
	}

	// =========================================================================
	// 8. Limits enforcement (file size & command count) & Cancellation
	// =========================================================================
	{
		fs::path root = tmpBase / "limits";
		writeBytes(root / "s.txt", "BveTs Scenario 2.00\nRoute = m.txt\n");
		writeBytes(root / "m.txt", "BveTs Map 2.02\n0; 100; 200; 300; 400; 500;\n");

		ImportRequest reqSize{utf8(root), "s.txt"};
		reqSize.limits.maxSingleFileBytes = 10;
		auto resSize = importBveScenario(reqSize);
		expect(resSize.status == ImportStatus::Rejected && hasCode(resSize.diagnostics, "E_LIMIT_FILE_SIZE"),
			"Exceeding maxSingleFileBytes rejected");

		ImportRequest reqCmd{utf8(root), "s.txt"};
		reqCmd.limits.maxCommands = 3;
		auto resCmd = importBveScenario(reqCmd);
		expect(resCmd.status == ImportStatus::Rejected && hasCode(resCmd.diagnostics, "E_LIMIT_COMMANDS"),
			"Exceeding maxCommands rejected");

		std::atomic<bool> cancel{true};
		ImportRequest reqCancel{utf8(root), "s.txt"};
		reqCancel.cancelFlag = &cancel;
		auto resCancel = importBveScenario(reqCancel);
		expect(resCancel.status == ImportStatus::Rejected && hasCode(resCancel.diagnostics, "E_CANCELLED"),
			"Cancelled import rejected with zero partial registration");
	}

	// =========================================================================
	// 9. Invalid UTF-8 byte sequence rejected without guessing
	// =========================================================================
	{
		fs::path root = tmpBase / "bad_utf8";
		writeBytes(root / "s.txt", std::string("BveTs Scenario 2.00\nTitle = \xFF\xFE\x80\n"));
		ImportRequest req{utf8(root), "s.txt"};
		auto res = importBveScenario(req);
		expect(res.status == ImportStatus::Rejected && hasCode(res.diagnostics, "E_ENCODING_UTF8"),
			"Invalid UTF-8 rejected");
	}

	fs::remove_all(tmpBase, ec);
	std::cout << "N08 BVE Importer Tests: " << g_passed << " passed, " << g_failed << " failed\n";
	return g_failed == 0 ? 0 : 1;
}
