#pragma once

#include "OTBveTypes.h"

#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace ot::bve {

// Secure root-jailed read-only file accessor (COMPATIBILITY.md).
// Opens each path segment with O_NOFOLLOW relative to the root directory handle.
// Rejects absolute paths, drive letters, UNC, URLs, parent traversal (..), NUL,
// symlinks, non-regular files, multi-hardlink files, and limit violations.
class SecureRootReader {
public:
	SecureRootReader() = default;
	~SecureRootReader();

	SecureRootReader(const SecureRootReader&) = delete;
	SecureRootReader& operator=(const SecureRootReader&) = delete;

	bool openRoot(const std::string& rootPath, const ImportLimits& limits, std::vector<BveDiagnostic>& outDiags);
	void close();

	// Resolve a reference relative to a base file's parent directory within root.
	// Conservatively rejects any ".." traversal per COMPATIBILITY.md.
	bool resolveRelative(
		std::string_view baseFileRelPath,
		std::string_view rawRef,
		std::string& outNormalizedRelPath,
		const SourceSpan& span,
		std::vector<BveDiagnostic>& outDiags) const;

	// Read a regular text file inside root, enforcing size, file count, depth, and symlink rules.
	bool readTextFile(
		std::string_view normalizedRelPath,
		std::string& outRawBytes,
		const SourceSpan& span,
		std::vector<BveDiagnostic>& outDiags);

	size_t filesRead() const { return filesRead_; }
	size_t totalBytesRead() const { return totalBytesRead_; }

private:
	int rootFd_ = -1;
	uint64_t rootDev_ = 0;
	ImportLimits limits_;
	size_t filesRead_ = 0;
	size_t totalBytesRead_ = 0;
};

// Decode raw file bytes to UTF-8 according to explicit encoding ("utf-8" default, or "shift_jis"/"cp932").
// Rejects invalid byte sequences without guessing.
bool decodeTextToUtf8(
	std::string_view rawBytes,
	std::string_view encodingName,
	std::string& outUtf8,
	const SourceSpan& span,
	std::vector<BveDiagnostic>& outDiags);

// Pure C++20 SHA-256 hex digest (no external crypto dependency).
std::string sha256Hex(std::string_view data);

} // namespace ot::bve
