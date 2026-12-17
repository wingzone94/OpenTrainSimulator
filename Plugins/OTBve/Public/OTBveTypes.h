#pragma once

#include "Data/OTDataTypes.h"

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ot::bve {

constexpr const char* kParserVersion = "0.1.0";

struct SourceSpan {
	std::string relativePath;
	size_t line = 0;
	size_t column = 0;
};

struct BveDiagnostic {
	ot::data::Severity severity = ot::data::Severity::Warning;
	std::string code;
	SourceSpan span;
	std::string message;
	std::string remediation;
};

enum class ImportStatus : uint8_t {
	Ready,
	PreviewOnly,
	Rejected
};

struct ImportLimits {
	size_t maxSingleFileBytes = 8u * 1024u * 1024u;  // 8 MiB
	size_t maxTotalBytes = 64u * 1024u * 1024u;      // 64 MiB
	size_t maxFiles = 256u;
	size_t maxDepth = 16u;
	size_t maxCommands = 500000u;
	size_t maxLineBytes = 64u * 1024u;               // 64 KiB
};

struct ImportRequest {
	std::string rootDirectoryPath;
	std::string scenarioRelativePath;
	std::string importerVersion = kParserVersion;
	uint64_t seed = 17;
	ImportLimits limits;
	const std::atomic<bool>* cancelFlag = nullptr;
};

struct BveScenarioMeta {
	std::string title;
	std::string author;
	std::string routeTitle;
	std::string vehicleTitle;
	std::string comment;
	std::string routeRelPath;
	std::string vehicleRelPath;
	bool hasWeightedCandidates = false;
};

struct ImportResult {
	ImportStatus status = ImportStatus::Rejected;
	std::string sourceHash;
	std::string parserVersion = kParserVersion;
	BveScenarioMeta meta;
	std::optional<ot::data::ScenarioBundle> candidate;
	std::vector<BveDiagnostic> diagnostics;
};

} // namespace ot::bve
