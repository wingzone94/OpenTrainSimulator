#include "OTBveSecureFs.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fcntl.h>
#include <iconv.h>
#include <sys/stat.h>
#include <unistd.h>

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

std::string toLowerAscii(std::string_view s) {
	std::string out(s);
	for (char& c : out) {
		if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
	}
	return out;
}

bool isForbiddenExtension(std::string_view relPath) {
	auto dot = relPath.rfind('.');
	if (dot == std::string_view::npos) return false;
	std::string ext = toLowerAscii(relPath.substr(dot));
	return ext == ".dll" || ext == ".exe" || ext == ".so" || ext == ".dylib" ||
	       ext == ".bat" || ext == ".cmd" || ext == ".sh" || ext == ".ps1" || ext == ".vbs";
}

bool validateUtf8(std::string_view s) {
	size_t i = 0;
	while (i < s.size()) {
		unsigned char c = static_cast<unsigned char>(s[i]);
		if (c <= 0x7F) {
			++i;
		} else if ((c & 0xE0) == 0xC0) {
			if (i + 1 >= s.size()) return false;
			unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
			if ((c1 & 0xC0) != 0x80) return false;
			uint32_t cp = ((c & 0x1F) << 6) | (c1 & 0x3F);
			if (cp < 0x80) return false;
			i += 2;
		} else if ((c & 0xF0) == 0xE0) {
			if (i + 2 >= s.size()) return false;
			unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
			unsigned char c2 = static_cast<unsigned char>(s[i + 2]);
			if ((c1 & 0xC0) != 0x80 || (c2 & 0xC0) != 0x80) return false;
			uint32_t cp = ((c & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
			if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) return false;
			i += 3;
		} else if ((c & 0xF8) == 0xF0) {
			if (i + 3 >= s.size()) return false;
			unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
			unsigned char c2 = static_cast<unsigned char>(s[i + 2]);
			unsigned char c3 = static_cast<unsigned char>(s[i + 3]);
			if ((c1 & 0xC0) != 0x80 || (c2 & 0xC0) != 0x80 || (c3 & 0xC0) != 0x80) return false;
			uint32_t cp = ((c & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
			if (cp < 0x10000 || cp > 0x10FFFF) return false;
			i += 4;
		} else {
			return false;
		}
	}
	return true;
}

} // namespace

SecureRootReader::~SecureRootReader() {
	close();
}

void SecureRootReader::close() {
	if (rootFd_ >= 0) {
		::close(rootFd_);
		rootFd_ = -1;
	}
	rootDev_ = 0;
	filesRead_ = 0;
	totalBytesRead_ = 0;
}

bool SecureRootReader::openRoot(const std::string& rootPath, const ImportLimits& limits, std::vector<BveDiagnostic>& outDiags) {
	close();
	limits_ = limits;
	if (rootPath.empty()) {
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_EMPTY", {"", 0, 0},
			"選択フォルダが空です。", "存在するローカルフォルダを選択してください。");
		return false;
	}
	int fd = ::open(rootPath.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	if (fd < 0) {
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_OPEN", {rootPath, 0, 0},
			"選択フォルダを開けません（シンボリックリンクまたはアクセス不可）。", "実体のある通常フォルダを選択してください。");
		return false;
	}
	struct stat st {};
	if (::fstat(fd, &st) != 0 || !S_ISDIR(st.st_mode)) {
		::close(fd);
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_NOT_DIR", {rootPath, 0, 0},
			"選択対象がディレクトリではありません。", "フォルダを選択してください。");
		return false;
	}
	rootFd_ = fd;
	rootDev_ = static_cast<uint64_t>(st.st_dev);
	return true;
}

bool SecureRootReader::resolveRelative(
	std::string_view baseFileRelPath,
	std::string_view rawRef,
	std::string& outNormalizedRelPath,
	const SourceSpan& span,
	std::vector<BveDiagnostic>& outDiags) const {

	// Trim surrounding whitespace & quotes
	while (!rawRef.empty() && (rawRef.front() == ' ' || rawRef.front() == '\t' || rawRef.front() == '"')) rawRef.remove_prefix(1);
	while (!rawRef.empty() && (rawRef.back() == ' ' || rawRef.back() == '\t' || rawRef.back() == '"' || rawRef.back() == '\r')) rawRef.remove_suffix(1);

	if (rawRef.empty()) {
		addDiag(outDiags, ot::data::Severity::Error, "E_PATH_EMPTY", span,
			"参照パスが空です。", "相対ファイルパスを指定してください。");
		return false;
	}

	// Reject NUL, URL schemes, UNC, drive letters, alternate data streams (':'), leading slash
	for (char c : rawRef) {
		if (c == '\0') {
			addDiag(outDiags, ot::data::Severity::Error, "E_PATH_NUL", span,
				"パスにNUL文字が含まれています。", "不正なパスを除去してください。");
			return false;
		}
	}
	if (rawRef.find("://") != std::string_view::npos || rawRef.find(':') != std::string_view::npos) {
		addDiag(outDiags, ot::data::Severity::Error, "E_PATH_FORBIDDEN", span,
			"URL・ドライブ名・代替データ流を含むパスは禁止されています。", "選択フォルダ内の相対パスのみ使用してください。");
		return false;
	}
	if (rawRef.front() == '/' || rawRef.front() == '\\') {
		addDiag(outDiags, ot::data::Severity::Error, "E_PATH_ABSOLUTE", span,
			"絶対パスまたはUNCパスは禁止されています。", "選択フォルダ内の相対パスのみ使用してください。");
		return false;
	}

	// Normalize separators '\' -> '/'
	std::string norm(rawRef);
	std::replace(norm.begin(), norm.end(), '\\', '/');

	// Determine base directory from baseFileRelPath
	std::vector<std::string> segments;
	if (!baseFileRelPath.empty()) {
		std::string base(baseFileRelPath);
		std::replace(base.begin(), base.end(), '\\', '/');
		auto slash = base.rfind('/');
		if (slash != std::string::npos) {
			size_t start = 0;
			while (start < slash) {
				auto next = base.find('/', start);
				if (next == std::string::npos || next > slash) next = slash;
				std::string seg = base.substr(start, next - start);
				if (!seg.empty() && seg != ".") segments.push_back(std::move(seg));
				start = next + 1;
			}
		}
	}

	// Split norm into segments and conservatively reject any ".."
	size_t pos = 0;
	while (pos < norm.size()) {
		auto next = norm.find('/', pos);
		if (next == std::string::npos) next = norm.size();
		std::string seg = norm.substr(pos, next - pos);
		pos = next + 1;
		if (seg.empty() || seg == ".") continue;
		if (seg == "..") {
			addDiag(outDiags, ot::data::Severity::Error, "E_PATH_PARENT", span,
				"親ディレクトリへの遡り(..)は初版では禁止されています。", "選択フォルダ内からの下位相対パスに変更してください。");
			return false;
		}
		segments.push_back(std::move(seg));
	}

	if (segments.empty()) {
		addDiag(outDiags, ot::data::Severity::Error, "E_PATH_EMPTY", span,
			"有効なファイルパスになりません。", "ファイル名を指定してください。");
		return false;
	}
	if (segments.size() > limits_.maxDepth) {
		addDiag(outDiags, ot::data::Severity::Error, "E_LIMIT_DEPTH", span,
			"ディレクトリ階層が上限を超えています。", "階層を16以下にしてください。");
		return false;
	}

	outNormalizedRelPath.clear();
	for (size_t i = 0; i < segments.size(); ++i) {
		if (i > 0) outNormalizedRelPath.push_back('/');
		outNormalizedRelPath += segments[i];
	}

	if (isForbiddenExtension(outNormalizedRelPath)) {
		addDiag(outDiags, ot::data::Severity::Error, "E_EXEC_FORBIDDEN", span,
			"実行ファイル・DLL・スクリプト参照は開けません。", "外部バイナリ参照を除外してください。");
		return false;
	}
	return true;
}

bool SecureRootReader::readTextFile(
	std::string_view normalizedRelPath,
	std::string& outRawBytes,
	const SourceSpan& span,
	std::vector<BveDiagnostic>& outDiags) {

	if (rootFd_ < 0) {
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_CLOSED", span, "ルートハンドルが開かれていません。", "取込を再実行してください。");
		return false;
	}
	if (filesRead_ >= limits_.maxFiles) {
		addDiag(outDiags, ot::data::Severity::Error, "E_LIMIT_FILES", span,
			"読み込みファイル数が上限(256)を超えました。", "参照ファイル数を削減してください。");
		return false;
	}

	// Split normalizedRelPath and walk segment by segment with O_NOFOLLOW
	std::vector<std::string> segs;
	size_t pos = 0;
	while (pos < normalizedRelPath.size()) {
		auto next = normalizedRelPath.find('/', pos);
		if (next == std::string_view::npos) next = normalizedRelPath.size();
		std::string s(normalizedRelPath.substr(pos, next - pos));
		if (s.empty() || s == "." || s == "..") {
			addDiag(outDiags, ot::data::Severity::Error, "E_PATH_INVALID", span, "不正なパス要素です。", "相対パスを確認してください。");
			return false;
		}
		segs.push_back(std::move(s));
		pos = next + 1;
	}
	if (segs.empty() || segs.size() > limits_.maxDepth) {
		addDiag(outDiags, ot::data::Severity::Error, "E_LIMIT_DEPTH", span, "パス階層が不正または上限超過です。", "階層を確認してください。");
		return false;
	}

	int curDirFd = rootFd_;
	std::vector<int> openedDirFds;
	auto cleanupDirs = [&]() {
		for (int fd : openedDirFds) ::close(fd);
	};

	for (size_t i = 0; i + 1 < segs.size(); ++i) {
		int nextFd = ::openat(curDirFd, segs[i].c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
		if (nextFd < 0) {
			cleanupDirs();
			addDiag(outDiags, ot::data::Severity::Error, "E_OPEN_DIR", span,
				"ディレクトリを開けません（存在しないかリンクのため拒否）。", "選択フォルダ内の実体パスを確認してください。");
			return false;
		}
		struct stat st {};
		if (::fstat(nextFd, &st) != 0 || !S_ISDIR(st.st_mode) || static_cast<uint64_t>(st.st_dev) != rootDev_) {
			::close(nextFd);
			cleanupDirs();
			addDiag(outDiags, ot::data::Severity::Error, "E_VOLUME_MISMATCH", span,
				"別ボリュームまたは不正ディレクトリのため拒否しました。", "同一ボリューム内の実体フォルダを使用してください。");
			return false;
		}
		openedDirFds.push_back(nextFd);
		curDirFd = nextFd;
	}

	int fileFd = ::openat(curDirFd, segs.back().c_str(), O_RDONLY | O_NOFOLLOW);
	cleanupDirs();
	if (fileFd < 0) {
		addDiag(outDiags, ot::data::Severity::Error, "E_OPEN_FILE", span,
			"ファイルを開けません（存在しないかシンボリックリンクのため拒否）。", "通常ファイルが選択フォルダ内にあるか確認してください。");
		return false;
	}

	struct stat fst {};
	if (::fstat(fileFd, &fst) != 0 || !S_ISREG(fst.st_mode)) {
		::close(fileFd);
		addDiag(outDiags, ot::data::Severity::Error, "E_NOT_REGULAR", span,
			"通常ファイルではないため拒否しました。", "テキストファイルのみ指定してください。");
		return false;
	}
	if (static_cast<uint64_t>(fst.st_dev) != rootDev_) {
		::close(fileFd);
		addDiag(outDiags, ot::data::Severity::Error, "E_VOLUME_MISMATCH", span,
			"別ボリュームのファイルのため拒否しました。", "選択フォルダ内のファイルを使用してください。");
		return false;
	}
	if (fst.st_nlink > 1) {
		::close(fileFd);
		addDiag(outDiags, ot::data::Severity::Error, "E_HARDLINK", span,
			"複数ハードリンクを持つファイルは拒否しました。", "独立した通常ファイルにコピーしてください。");
		return false;
	}

	const uint64_t fsize = static_cast<uint64_t>(fst.st_size);
	if (fsize > limits_.maxSingleFileBytes) {
		::close(fileFd);
		addDiag(outDiags, ot::data::Severity::Error, "E_LIMIT_FILE_SIZE", span,
			"ファイルサイズが上限(8 MiB)を超えています。", "ファイルを縮小してください。");
		return false;
	}
	if (totalBytesRead_ + fsize > limits_.maxTotalBytes) {
		::close(fileFd);
		addDiag(outDiags, ot::data::Severity::Error, "E_LIMIT_TOTAL_SIZE", span,
			"合計読み込みサイズが上限(64 MiB)を超えました。", "データ量を削減してください。");
		return false;
	}

	outRawBytes.clear();
	outRawBytes.reserve(static_cast<size_t>(fsize));
	char buf[16384];
	while (true) {
		ssize_t n = ::read(fileFd, buf, sizeof(buf));
		if (n < 0) {
			::close(fileFd);
			addDiag(outDiags, ot::data::Severity::Error, "E_READ_IO", span, "ファイル読取に失敗しました。", "ファイル権限を確認してください。");
			return false;
		}
		if (n == 0) break;
		if (outRawBytes.size() + static_cast<size_t>(n) > limits_.maxSingleFileBytes ||
		    totalBytesRead_ + outRawBytes.size() + static_cast<size_t>(n) > limits_.maxTotalBytes) {
			::close(fileFd);
			addDiag(outDiags, ot::data::Severity::Error, "E_LIMIT_FILE_SIZE", span,
				"読取中にサイズ上限を超過しました。", "ファイルサイズを確認してください。");
			return false;
		}
		outRawBytes.append(buf, static_cast<size_t>(n));
	}
	::close(fileFd);

	++filesRead_;
	totalBytesRead_ += outRawBytes.size();
	return true;
}

bool decodeTextToUtf8(
	std::string_view rawBytes,
	std::string_view encodingName,
	std::string& outUtf8,
	const SourceSpan& span,
	std::vector<BveDiagnostic>& outDiags) {

	// Strip UTF-8 BOM if present
	if (rawBytes.size() >= 3 &&
	    static_cast<unsigned char>(rawBytes[0]) == 0xEF &&
	    static_cast<unsigned char>(rawBytes[1]) == 0xBB &&
	    static_cast<unsigned char>(rawBytes[2]) == 0xBF) {
		rawBytes.remove_prefix(3);
	}

	std::string enc = toLowerAscii(encodingName);
	if (enc.empty() || enc == "utf-8" || enc == "utf8") {
		if (!validateUtf8(rawBytes)) {
			addDiag(outDiags, ot::data::Severity::Error, "E_ENCODING_UTF8", span,
				"UTF-8として不正なバイト列が含まれています。", "ファイルの文字コード指定またはUTF-8保存を確認してください。");
			return false;
		}
		outUtf8.assign(rawBytes.data(), rawBytes.size());
		return true;
	}

	if (enc == "shift_jis" || enc == "shift-jis" || enc == "sjis" || enc == "cp932") {
		iconv_t cd = ::iconv_open("UTF-8", "CP932");
		if (cd == reinterpret_cast<iconv_t>(-1)) {
			cd = ::iconv_open("UTF-8", "SHIFT_JIS");
		}
		if (cd == reinterpret_cast<iconv_t>(-1)) {
			addDiag(outDiags, ot::data::Severity::Error, "E_ENCODING_UNAVAILABLE", span,
				"Shift_JIS変換器を初期化できません。", "UTF-8へ変換して再取込してください。");
			return false;
		}
		std::string inBuf(rawBytes);
		char* inPtr = inBuf.data();
		size_t inLeft = inBuf.size();
		outUtf8.clear();
		outUtf8.reserve(inLeft * 2 + 16);
		char tmp[4096];
		while (inLeft > 0) {
			char* outPtr = tmp;
			size_t outLeft = sizeof(tmp);
			size_t r = ::iconv(cd, &inPtr, &inLeft, &outPtr, &outLeft);
			outUtf8.append(tmp, sizeof(tmp) - outLeft);
			if (r == static_cast<size_t>(-1)) {
				if (errno == E2BIG) continue;
				::iconv_close(cd);
				addDiag(outDiags, ot::data::Severity::Error, "E_ENCODING_SJIS", span,
					"Shift_JISとして不正なバイト列が含まれています。", "文字コード指定とファイル内容を確認してください。");
				return false;
			}
		}
		::iconv_close(cd);
		return true;
	}

	addDiag(outDiags, ot::data::Severity::Error, "E_ENCODING_UNSUPPORTED", span,
		"未対応の文字コード指定です: " + std::string(encodingName), "UTF-8またはshift_jisを指定してください。");
	return false;
}

std::string sha256Hex(std::string_view data) {
	static constexpr uint32_t k[64] = {
		0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
		0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
		0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
		0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
		0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
		0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
		0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
		0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
	};
	auto rotr = [](uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); };

	uint32_t h[8] = {
		0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
		0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
	};

	std::vector<uint8_t> msg(data.begin(), data.end());
	uint64_t bitLen = static_cast<uint64_t>(msg.size()) * 8;
	msg.push_back(0x80);
	while ((msg.size() % 64) != 56) msg.push_back(0x00);
	for (int i = 7; i >= 0; --i) msg.push_back(static_cast<uint8_t>((bitLen >> (i * 8)) & 0xFF));

	for (size_t offset = 0; offset < msg.size(); offset += 64) {
		uint32_t w[64];
		for (int i = 0; i < 16; ++i) {
			w[i] = (static_cast<uint32_t>(msg[offset + i * 4]) << 24) |
			       (static_cast<uint32_t>(msg[offset + i * 4 + 1]) << 16) |
			       (static_cast<uint32_t>(msg[offset + i * 4 + 2]) << 8) |
			       (static_cast<uint32_t>(msg[offset + i * 4 + 3]));
		}
		for (int i = 16; i < 64; ++i) {
			uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
			uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
			w[i] = w[i - 16] + s0 + w[i - 7] + s1;
		}
		uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
		for (int i = 0; i < 64; ++i) {
			uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
			uint32_t ch = (e & f) ^ ((~e) & g);
			uint32_t temp1 = hh + S1 + ch + k[i] + w[i];
			uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
			uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
			uint32_t temp2 = S0 + maj;
			hh = g; g = f; f = e; e = d + temp1;
			d = c; c = b; b = a; a = temp1 + temp2;
		}
		h[0] += a; h[1] += b; h[2] += c; h[3] += d;
		h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
	}

	static constexpr char hex[] = "0123456789abcdef";
	std::string out;
	out.reserve(64);
	for (int i = 0; i < 8; ++i) {
		for (int shift = 28; shift >= 0; shift -= 4) {
			out.push_back(hex[(h[i] >> shift) & 0xF]);
		}
	}
	return out;
}

} // namespace ot::bve
