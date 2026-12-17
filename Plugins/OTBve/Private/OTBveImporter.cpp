#include "OTBveImporter.h"
#include "OTBveSecureFs.h"
#include "Data/OTDataValidator.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>

namespace ot::bve {

namespace {

void addDiag(
	std::vector<BveDiagnostic>& out,
	ot::data::Severity sev,
	const std::string& code,
	const SourceSpan& span,
	const std::string& msg,
	const std::string& rem) {
	out.push_back({sev, code, span, msg, rem});
}

std::string trim(std::string_view s) {
	size_t b = 0;
	while (b < s.size() && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
	size_t e = s.size();
	while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
	return std::string(s.substr(b, e - b));
}

std::string toLowerAscii(std::string_view s) {
	std::string out(s);
	for (char& c : out) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	}
	return out;
}

std::string sanitizeId(std::string_view raw, const std::string& fallback) {
	std::string out;
	for (char c : raw) {
		if (c >= 'A' && c <= 'Z') out.push_back(static_cast<char>(c - 'A' + 'a'));
		else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-') out.push_back(c);
		else if (c == ' ' || c == '.') out.push_back('_');
	}
	if (out.empty()) return fallback;
	return out;
}

bool isCancelled(const ImportRequest& req) {
	return req.cancelFlag != nullptr && req.cancelFlag->load();
}

struct HeaderInfo {
	std::string kind;     // "Scenario", "Vehicle", "Vehicle Parameters", "Map"
	std::string version;  // "2.00", "2.01", "2.02"
	std::string encoding; // empty (default UTF-8) or explicit
};

bool parseHeaderLine(
	std::string_view rawFirstLine,
	const std::string& expectedKind,
	const std::string& expectedVersion,
	const std::string& relPath,
	HeaderInfo& outInfo,
	std::vector<BveDiagnostic>& diags) {

	std::string line = trim(rawFirstLine);
	// Strip UTF-8 BOM if present at start of raw first line
	if (line.size() >= 3 &&
	    static_cast<unsigned char>(line[0]) == 0xEF &&
	    static_cast<unsigned char>(line[1]) == 0xBB &&
	    static_cast<unsigned char>(line[2]) == 0xBF) {
		line = trim(line.substr(3));
	}

	std::string encoding;
	auto colon = line.find(':');
	std::string headPart = line;
	if (colon != std::string::npos) {
		headPart = trim(line.substr(0, colon));
		encoding = trim(line.substr(colon + 1));
	}

	const std::string prefix = "BveTs ";
	if (headPart.rfind(prefix, 0) != 0) {
		addDiag(diags, ot::data::Severity::Error, "E_HEADER_MISSING", {relPath, 1, 1},
			"BveTsヘッダーが見つかりません。", "BVE 5/6公開仕様のヘッダー行を確認してください。");
		return false;
	}
	std::string rest = trim(headPart.substr(prefix.size()));
	auto lastSpace = rest.rfind(' ');
	if (lastSpace == std::string::npos) {
		addDiag(diags, ot::data::Severity::Error, "E_HEADER_FORMAT", {relPath, 1, 1},
			"BveTsヘッダーのバージョン形式が不正です。", "書式名とバージョンを確認してください。");
		return false;
	}
	std::string kind = trim(rest.substr(0, lastSpace));
	std::string version = trim(rest.substr(lastSpace + 1));

	if (toLowerAscii(kind) != toLowerAscii(expectedKind)) {
		addDiag(diags, ot::data::Severity::Error, "E_HEADER_KIND", {relPath, 1, 1},
			"期待される書式(" + expectedKind + ")と異なります: " + kind, "参照ファイルの種類を確認してください。");
		return false;
	}
	if (version != expectedVersion) {
		addDiag(diags, ot::data::Severity::Error, "E_HEADER_VERSION", {relPath, 1, 1},
			"未対応の書式バージョンです: " + kind + " " + version, "対応版(" + expectedVersion + ")を使用してください。");
		return false;
	}

	outInfo = {kind, version, encoding};
	return true;
}

bool splitLinesChecked(
	std::string_view utf8,
	const std::string& relPath,
	size_t maxLineBytes,
	std::vector<std::string>& outLines,
	std::vector<BveDiagnostic>& diags) {

	outLines.clear();
	size_t pos = 0;
	size_t lineNo = 1;
	while (pos <= utf8.size()) {
		auto nl = utf8.find('\n', pos);
		if (nl == std::string_view::npos) nl = utf8.size();
		size_t len = nl - pos;
		if (len > maxLineBytes) {
			addDiag(diags, ot::data::Severity::Error, "E_LIMIT_LINE_LEN", {relPath, lineNo, 1},
				"行長が上限(64 KiB)を超えました。", "長い行を分割してください。");
			return false;
		}
		std::string line(utf8.substr(pos, len));
		if (!line.empty() && line.back() == '\r') line.pop_back();
		outLines.push_back(std::move(line));
		if (nl == utf8.size()) break;
		pos = nl + 1;
		++lineNo;
	}
	return true;
}

// Scenario/Vehicle comment stripping: '#' or ';' starts a line comment.
std::string stripIniComment(std::string_view line) {
	for (size_t i = 0; i < line.size(); ++i) {
		if (line[i] == '#' || line[i] == ';') {
			return trim(line.substr(0, i));
		}
	}
	return trim(line);
}

bool parseDoubleStrict(std::string_view s, double& out) {
	std::string t = trim(s);
	if (t.empty()) return false;
	char* end = nullptr;
	double v = std::strtod(t.c_str(), &end);
	if (end != t.c_str() + t.size() || !std::isfinite(v)) return false;
	out = v;
	return true;
}

struct ParsedVehicle {
	bool hasParameters = false;
	bool hasPerformanceCurve = false;
	double carMassKg = 35000.0;
	double carLengthM = 20.0;
	int carCount = 11;
	bool hasValidMass = false;
};

struct ParsedStation {
	std::string id;
	std::string name;
	double distanceM = 0.0;
};

struct ParsedSpeedLimit {
	double startM = 0.0;
	double endM = 0.0;
	double limitMps = 0.0;
};

struct ParsedMap {
	std::vector<ParsedStation> stations;
	std::vector<ParsedSpeedLimit> speedLimits;
	double maxDistanceM = 0.0;
	size_t commandCount = 0;
};

bool loadAndDecodeBveFile(
	SecureRootReader& reader,
	const std::string& relPath,
	const std::string& expectedKind,
	const std::string& expectedVersion,
	const ImportRequest& req,
	std::string& outUtf8,
	std::string& outRawBytes,
	std::vector<BveDiagnostic>& diags) {

	if (!reader.readTextFile(relPath, outRawBytes, {relPath, 1, 1}, diags)) {
		return false;
	}
	auto firstNl = outRawBytes.find('\n');
	std::string_view rawFirstLine(outRawBytes.data(), firstNl == std::string::npos ? outRawBytes.size() : firstNl);
	HeaderInfo hdr;
	if (!parseHeaderLine(rawFirstLine, expectedKind, expectedVersion, relPath, hdr, diags)) {
		return false;
	}
	if (!decodeTextToUtf8(outRawBytes, hdr.encoding, outUtf8, {relPath, 1, 1}, diags)) {
		return false;
	}
	(void)req;
	return true;
}

bool parseVehicleFile(
	SecureRootReader& reader,
	const std::string& vehicleRelPath,
	const ImportRequest& req,
	ParsedVehicle& outVehicle,
	std::string& hashAcc,
	std::vector<BveDiagnostic>& diags) {

	std::string utf8, raw;
	if (!loadAndDecodeBveFile(reader, vehicleRelPath, "Vehicle", "2.00", req, utf8, raw, diags)) {
		return false;
	}
	hashAcc += sha256Hex(raw);

	std::vector<std::string> lines;
	if (!splitLinesChecked(utf8, vehicleRelPath, req.limits.maxLineBytes, lines, diags)) {
		return false;
	}

	std::string paramsRel, perfRel;
	for (size_t i = 1; i < lines.size(); ++i) {
		if (isCancelled(req)) return false;
		std::string cleaned = stripIniComment(lines[i]);
		if (cleaned.empty()) continue;
		auto eq = cleaned.find('=');
		if (eq == std::string::npos) continue;
		std::string key = toLowerAscii(trim(cleaned.substr(0, eq)));
		std::string val = trim(cleaned.substr(eq + 1));
		SourceSpan span{vehicleRelPath, i + 1, 1};

		if (key == "ats32" || key == "ats64" || key == "ats") {
			addDiag(diags, ot::data::Severity::Warning, "W_PLUGIN", span,
				"外部機能(" + key + ")は使用できません。車両情報のみ表示します。",
				"外部DLLはロードされません。標準の運行機能のみ使用可能です。");
			continue; // Never open or execute!
		}
		if (key == "panel" || key == "sound" || key == "motornoise") {
			addDiag(diags, ot::data::Severity::Warning, "W_UNSUPPORTED", span,
				"未対応項目(" + key + ")のためスキップしました。", "初期版では基本車両パラメータのみ対応します。");
			continue;
		}
		if (key == "parameters") {
			if (!reader.resolveRelative(vehicleRelPath, val, paramsRel, span, diags)) return false;
			outVehicle.hasParameters = true;
		} else if (key == "performancecurve") {
			if (!reader.resolveRelative(vehicleRelPath, val, perfRel, span, diags)) return false;
			outVehicle.hasPerformanceCurve = true;
		}
	}

	if (outVehicle.hasParameters) {
		std::string pUtf8, pRaw;
		if (!loadAndDecodeBveFile(reader, paramsRel, "Vehicle Parameters", "2.01", req, pUtf8, pRaw, diags)) {
			return false;
		}
		hashAcc += sha256Hex(pRaw);
		std::vector<std::string> pLines;
		if (!splitLinesChecked(pUtf8, paramsRel, req.limits.maxLineBytes, pLines, diags)) {
			return false;
		}
		for (size_t i = 1; i < pLines.size(); ++i) {
			std::string cleaned = stripIniComment(pLines[i]);
			if (cleaned.empty() || cleaned.front() == '[') continue;
			auto eq = cleaned.find('=');
			if (eq == std::string::npos) continue;
			std::string key = toLowerAscii(trim(cleaned.substr(0, eq)));
			std::string val = trim(cleaned.substr(eq + 1));
			double num = 0.0;
			if (key == "mass" || key == "carmass" || key == "motorcarmass") {
				if (parseDoubleStrict(val, num) && num > 0.0) {
					// BVE Parameters often specify tonnes (< 500) or kg (>= 500)
					outVehicle.carMassKg = (num < 500.0) ? (num * 1000.0) : num;
					outVehicle.hasValidMass = true;
				}
			} else if (key == "carlength") {
				if (parseDoubleStrict(val, num) && num > 5.0 && num < 50.0) {
					outVehicle.carLengthM = num;
				}
			} else if (key == "carcount" || key == "numberofcars") {
				if (parseDoubleStrict(val, num)) {
					int cnt = static_cast<int>(std::llround(num));
					if (cnt == 4 || cnt == 11 || cnt == 15) {
						outVehicle.carCount = cnt;
					}
				}
			}
		}
	}

	if (outVehicle.hasPerformanceCurve) {
		// Verify file exists and is readable within sandbox
		std::string cRaw;
		if (!reader.readTextFile(perfRel, cRaw, {vehicleRelPath, 1, 1}, diags)) {
			return false;
		}
		hashAcc += sha256Hex(cRaw);
	}

	return true;
}

bool parseMapFileRecursive(
	SecureRootReader& reader,
	const std::string& mapRelPath,
	const ImportRequest& req,
	std::set<std::string>& activeStack,
	ParsedMap& outMap,
	std::string& hashAcc,
	std::vector<BveDiagnostic>& diags) {

	if (activeStack.count(mapRelPath)) {
		addDiag(diags, ot::data::Severity::Error, "E_INCLUDE_CYCLE", {mapRelPath, 1, 1},
			"Mapファイルに循環参照を検出しました。", "includeの循環を解消してください。");
		return false;
	}
	if (activeStack.size() >= req.limits.maxDepth) {
		addDiag(diags, ot::data::Severity::Error, "E_LIMIT_DEPTH", {mapRelPath, 1, 1},
			"include階層が上限を超えました。", "階層を16以下にしてください。");
		return false;
	}
	activeStack.insert(mapRelPath);

	std::string utf8, raw;
	if (!loadAndDecodeBveFile(reader, mapRelPath, "Map", "2.02", req, utf8, raw, diags)) {
		activeStack.erase(mapRelPath);
		return false;
	}
	hashAcc += sha256Hex(raw);

	std::vector<std::string> lines;
	if (!splitLinesChecked(utf8, mapRelPath, req.limits.maxLineBytes, lines, diags)) {
		activeStack.erase(mapRelPath);
		return false;
	}

	double currentDistM = 0.0;
	bool hasOpenSpeedLimit = false;
	double openSpeedStartM = 0.0;
	double openSpeedMps = 25.0;

	// Map 2.02 uses ';' as statement terminator; '//' and '#' are line comments.
	for (size_t i = 1; i < lines.size(); ++i) {
		if (isCancelled(req)) {
			activeStack.erase(mapRelPath);
			return false;
		}
		std::string line = lines[i];
		// Strip '//' or '#' comments (NOT ';')
		for (size_t c = 0; c < line.size(); ++c) {
			if (line[c] == '#') {
				line = line.substr(0, c);
				break;
			}
			if (c + 1 < line.size() && line[c] == '/' && line[c + 1] == '/') {
				line = line.substr(0, c);
				break;
			}
		}

		size_t start = 0;
		while (start < line.size()) {
			auto semi = line.find(';', start);
			if (semi == std::string::npos) break;
			std::string stmt = trim(line.substr(start, semi - start));
			size_t col = start + 1;
			start = semi + 1;
			if (stmt.empty()) continue;

			++outMap.commandCount;
			if (outMap.commandCount > req.limits.maxCommands) {
				addDiag(diags, ot::data::Severity::Error, "E_LIMIT_COMMANDS", {mapRelPath, i + 1, col},
					"Map命令数が上限(50万)を超過しました。", "マップサイズを縮小してください。");
				activeStack.erase(mapRelPath);
				return false;
			}

			SourceSpan span{mapRelPath, i + 1, col};
			std::string lower = toLowerAscii(stmt);

			// 1. Distance marker (pure number before ';')
			double distVal = 0.0;
			if (parseDoubleStrict(stmt, distVal) && distVal >= 0.0) {
				currentDistM = distVal;
				if (currentDistM > outMap.maxDistanceM) outMap.maxDistanceM = currentDistM;
				continue;
			}

			// 2. include 'path'
			if (lower.rfind("include", 0) == 0) {
				auto q1 = stmt.find('\'');
				auto q2 = (q1 != std::string::npos) ? stmt.find('\'', q1 + 1) : std::string::npos;
				if (q1 != std::string::npos && q2 != std::string::npos) {
					std::string incRef = stmt.substr(q1 + 1, q2 - q1 - 1);
					std::string incRel;
					if (!reader.resolveRelative(mapRelPath, incRef, incRel, span, diags)) {
						activeStack.erase(mapRelPath);
						return false;
					}
					if (!parseMapFileRecursive(reader, incRel, req, activeStack, outMap, hashAcc, diags)) {
						activeStack.erase(mapRelPath);
						return false;
					}
				} else {
					addDiag(diags, ot::data::Severity::Warning, "W_UNSUPPORTED_MAP_CMD", span,
						"解析できないinclude構文です。", "シングルクォート形式の相対パスを確認してください。");
				}
				continue;
			}

			// 3. Station['id'].Put(...)
			if (lower.rfind("station[", 0) == 0 && lower.find("].put") != std::string::npos) {
				auto q1 = stmt.find('\'');
				auto q2 = (q1 != std::string::npos) ? stmt.find('\'', q1 + 1) : std::string::npos;
				if (q1 != std::string::npos && q2 != std::string::npos) {
					std::string rawId = stmt.substr(q1 + 1, q2 - q1 - 1);
					std::string sid = sanitizeId(rawId, "st_" + std::to_string(outMap.stations.size()));
					outMap.stations.push_back({sid, rawId, currentDistM});
					if (currentDistM > outMap.maxDistanceM) outMap.maxDistanceM = currentDistM;
				}
				continue;
			}

			// 4. SpeedLimit.Begin(kmh) / SpeedLimit.End()
			if (lower.rfind("speedlimit.begin(", 0) == 0) {
				auto lp = stmt.find('(');
				auto rp = stmt.find(')', lp);
				if (lp != std::string::npos && rp != std::string::npos) {
					double kmh = 0.0;
					if (parseDoubleStrict(stmt.substr(lp + 1, rp - lp - 1), kmh) && kmh >= 0.0) {
						if (hasOpenSpeedLimit && currentDistM > openSpeedStartM) {
							outMap.speedLimits.push_back({openSpeedStartM, currentDistM, openSpeedMps});
						}
						hasOpenSpeedLimit = true;
						openSpeedStartM = currentDistM;
						openSpeedMps = kmh / 3.6;
					}
				}
				continue;
			}
			if (lower.rfind("speedlimit.end(", 0) == 0) {
				if (hasOpenSpeedLimit && currentDistM > openSpeedStartM) {
					outMap.speedLimits.push_back({openSpeedStartM, currentDistM, openSpeedMps});
				}
				hasOpenSpeedLimit = false;
				continue;
			}

			// 5. Unsupported map statements -> record diagnostic with SourceSpan
			addDiag(diags, ot::data::Severity::Warning, "W_UNSUPPORTED_MAP_CMD", span,
				"未対応のMap命令をスキップしました: " + stmt.substr(0, 48),
				"初期版では距離程・駅・単純速度制限のみ変換対象です。");
		}
	}

	if (hasOpenSpeedLimit && outMap.maxDistanceM > openSpeedStartM) {
		outMap.speedLimits.push_back({openSpeedStartM, outMap.maxDistanceM, openSpeedMps});
	}

	activeStack.erase(mapRelPath);
	return true;
}

} // namespace

ImportResult importBveScenario(const ImportRequest& request) {
	ImportResult result;
	result.parserVersion = kParserVersion;

	if (isCancelled(request)) {
		addDiag(result.diagnostics, ot::data::Severity::Error, "E_CANCELLED", {"", 0, 0},
			"取込がキャンセルされました。", "必要に応じて再度取り込んでください。");
		result.status = ImportStatus::Rejected;
		return result;
	}

	SecureRootReader reader;
	if (!reader.openRoot(request.rootDirectoryPath, request.limits, result.diagnostics)) {
		result.status = ImportStatus::Rejected;
		return result;
	}

	std::string scenarioRel;
	if (!reader.resolveRelative("", request.scenarioRelativePath, scenarioRel, {request.scenarioRelativePath, 1, 1}, result.diagnostics)) {
		result.status = ImportStatus::Rejected;
		return result;
	}

	std::string scenarioUtf8, scenarioRaw;
	if (!loadAndDecodeBveFile(reader, scenarioRel, "Scenario", "2.00", request, scenarioUtf8, scenarioRaw, result.diagnostics)) {
		result.status = ImportStatus::Rejected;
		return result;
	}

	std::string hashAcc = sha256Hex(scenarioRaw);

	std::vector<std::string> lines;
	if (!splitLinesChecked(scenarioUtf8, scenarioRel, request.limits.maxLineBytes, lines, result.diagnostics)) {
		result.status = ImportStatus::Rejected;
		return result;
	}

	bool forcePreviewOnly = false;
	for (size_t i = 1; i < lines.size(); ++i) {
		if (isCancelled(request)) {
			result.status = ImportStatus::Rejected;
			result.candidate.reset();
			addDiag(result.diagnostics, ot::data::Severity::Error, "E_CANCELLED", {scenarioRel, i + 1, 1},
				"取込がキャンセルされました。", "仮結果を破棄しました。");
			return result;
		}
		std::string cleaned = stripIniComment(lines[i]);
		if (cleaned.empty()) continue;
		auto eq = cleaned.find('=');
		if (eq == std::string::npos) continue;
		std::string key = toLowerAscii(trim(cleaned.substr(0, eq)));
		std::string val = trim(cleaned.substr(eq + 1));
		SourceSpan span{scenarioRel, i + 1, 1};

		if (key == "title") result.meta.title = val;
		else if (key == "author") result.meta.author = val;
		else if (key == "routetitle") result.meta.routeTitle = val;
		else if (key == "vehicletitle") result.meta.vehicleTitle = val;
		else if (key == "comment") result.meta.comment = val;
		else if (key == "image") {
			// Intentionally do not read images per COMPATIBILITY.md
			addDiag(result.diagnostics, ot::data::Severity::Info, "I_IMAGE_SKIPPED", span,
				"シナリオ画像は初期版では読み込みません。", "表示情報のみ取り込みます。");
		} else if (key == "route" || key == "vehicle") {
			if (val.find('*') != std::string::npos || val.find('|') != std::string::npos) {
				result.meta.hasWeightedCandidates = true;
				forcePreviewOnly = true;
				addDiag(result.diagnostics, ot::data::Severity::Warning, "W_WEIGHTED_CANDIDATE", span,
					"重み付き複数候補(" + key + ")はプレビュー専用です。", "単一ファイル指定にすると運転候補に変換できます。");
				continue;
			}
			std::string resolved;
			if (!reader.resolveRelative(scenarioRel, val, resolved, span, result.diagnostics)) {
				result.status = ImportStatus::Rejected;
				return result;
			}
			if (key == "route") result.meta.routeRelPath = resolved;
			else result.meta.vehicleRelPath = resolved;
		}
	}

	ParsedVehicle vehicle;
	if (!result.meta.vehicleRelPath.empty()) {
		if (!parseVehicleFile(reader, result.meta.vehicleRelPath, request, vehicle, hashAcc, result.diagnostics)) {
			result.status = ImportStatus::Rejected;
			return result;
		}
		if (!vehicle.hasPerformanceCurve || !vehicle.hasValidMass) {
			forcePreviewOnly = true;
			addDiag(result.diagnostics, ot::data::Severity::Warning, "W_VEHICLE_INCOMPLETE", {result.meta.vehicleRelPath, 1, 1},
				"車両パラメータまたは性能曲線が不足しているためプレビュー専用です。",
				"ParametersとPerformanceCurveを両方指定してください。");
		}
	} else {
		forcePreviewOnly = true;
	}

	ParsedMap mapData;
	if (!result.meta.routeRelPath.empty()) {
		std::set<std::string> activeStack;
		if (!parseMapFileRecursive(reader, result.meta.routeRelPath, request, activeStack, mapData, hashAcc, result.diagnostics)) {
			result.status = ImportStatus::Rejected;
			return result;
		}
	} else {
		forcePreviewOnly = true;
	}

	result.sourceHash = sha256Hex(hashAcc);

	if (isCancelled(request)) {
		result.status = ImportStatus::Rejected;
		result.candidate.reset();
		return result;
	}

	// Sort stations by distance and require >= 2 stations with positive edge lengths to be drivable
	std::sort(mapData.stations.begin(), mapData.stations.end(), [](const ParsedStation& a, const ParsedStation& b) {
		return a.distanceM < b.distanceM;
	});

	if (forcePreviewOnly || mapData.stations.size() < 2) {
		if (mapData.stations.size() < 2 && !result.meta.routeRelPath.empty()) {
			addDiag(result.diagnostics, ot::data::Severity::Warning, "W_ROUTE_INCOMPLETE", {result.meta.routeRelPath, 1, 1},
				"運転に必要な2駅以上の停車点が見つからないためプレビュー専用です。",
				"Map内に2つ以上のStation.Putを配置してください。");
		}
		result.status = ImportStatus::PreviewOnly;
		return result;
	}

	// Build isolated local OTCore ScenarioBundle candidate
	ot::data::ScenarioBundle bundle;
	bundle.schemaVersion = "1.0";
	bundle.fixtureOnly = false;
	bundle.fictionalMix = false;

	ot::data::Manifest mf;
	mf.schemaVersion = "1.0";
	mf.packId = "local_bve_" + result.sourceHash.substr(0, 12);
	mf.revision = 1;
	mf.kind = ot::data::PackKind::Local;
	bundle.manifest = mf;

	ot::data::Path path;
	path.id = "local_path";
	ot::data::Service svc;
	svc.id = "local_service";
	svc.pathId = path.id;
	svc.formationId = "local_formation";
	svc.seed = request.seed;
	svc.era = "local_bve";
	svc.serviceClass = "local";

	double baseDist = mapData.stations.front().distanceM;
	int64_t timeCursor = 0;
	for (size_t i = 0; i < mapData.stations.size(); ++i) {
		const auto& st = mapData.stations[i];
		std::string nid = "st_" + std::to_string(i) + "_" + st.id;
		bundle.nodes.push_back({nid, st.name, ot::data::NodeKind::Station});
		if (i > 0) {
			double segLen = st.distanceM - mapData.stations[i - 1].distanceM;
			if (segLen <= 0.0) {
				addDiag(result.diagnostics, ot::data::Severity::Warning, "W_STATION_DIST", {result.meta.routeRelPath, 1, 1},
					"駅間距離が0以下のためプレビュー専用です。", "駅の距離程を昇順にしてください。");
				result.status = ImportStatus::PreviewOnly;
				return result;
			}
			std::string eid = "edge_" + std::to_string(i - 1);
			bundle.edges.push_back({eid, bundle.nodes[i - 1].id, nid, segLen, "local_geom", {}, {"local_bve"}});
			path.edgeIds.push_back(eid);
			timeCursor += 180;
		}
		svc.calls.push_back({static_cast<int64_t>(i), nid, timeCursor, timeCursor + (i == 0 || i + 1 == mapData.stations.size() ? 0 : 20)});
		if (i > 0 && i + 1 < mapData.stations.size()) timeCursor += 20;
	}
	bundle.paths.push_back(std::move(path));

	for (const auto& sl : mapData.speedLimits) {
		double s0 = std::max(0.0, sl.startM - baseDist);
		double s1 = std::max(0.0, sl.endM - baseDist);
		if (s1 > s0) {
			svc.speedBands.push_back({s0, s1, sl.limitMps, std::nullopt});
		}
	}

	// Default vehicle curves & unit matching extracted parameters
	bundle.curves.push_back({"local_drive", {{0.0, 26000.0}, {25.0, 16000.0}}});
	bundle.curves.push_back({"local_brake", {{0.0, 40000.0}, {30.0, 36000.0}}});
	bundle.curves.push_back({"local_drag", {{0.0, 400.0}, {25.0, 2400.0}}});
	bundle.carSpecs.push_back({"local_car", ot::data::TrainSeries::SeriesE217, vehicle.carLengthM, vehicle.carMassKg,
		"local_drive", "local_brake", "local_drag", {"all_doors"}, "local_graybox"});

	if (vehicle.carCount == 4) {
		bundle.units.push_back({"local_u4", ot::data::TrainSeries::SeriesE217, ot::data::UnitRole::Addon, std::vector<std::string>(4, "local_car")});
		bundle.formations.push_back({"local_formation", {{"local_u4", false}}});
	} else if (vehicle.carCount == 15) {
		bundle.units.push_back({"local_u11", ot::data::TrainSeries::SeriesE217, ot::data::UnitRole::Main, std::vector<std::string>(11, "local_car")});
		bundle.units.push_back({"local_u4", ot::data::TrainSeries::SeriesE217, ot::data::UnitRole::Addon, std::vector<std::string>(4, "local_car")});
		bundle.formations.push_back({"local_formation", {{"local_u11", false}, {"local_u4", false}}});
	} else {
		bundle.units.push_back({"local_u11", ot::data::TrainSeries::SeriesE217, ot::data::UnitRole::Main, std::vector<std::string>(11, "local_car")});
		bundle.formations.push_back({"local_formation", {{"local_u11", false}}});
	}

	bundle.services.push_back(std::move(svc));

	// Pass through common OTCore validator before marking Ready
	auto vres = ot::data::validateScenarioBundle(bundle);
	if (!vres.ok) {
		for (const auto& d : vres.diagnostics) {
			addDiag(result.diagnostics, ot::data::Severity::Warning, "W_CORE_VALIDATION_" + d.code, {scenarioRel, 1, 1},
				d.message, "BVEデータ内容を確認してください。");
		}
		result.status = ImportStatus::PreviewOnly;
		return result;
	}

	result.candidate = std::move(bundle);
	result.status = ImportStatus::Ready;
	return result;
}

} // namespace ot::bve
