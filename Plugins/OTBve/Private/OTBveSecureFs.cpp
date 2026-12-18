#include "OTBveSecureFs.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winternl.h>
#else
#include <fcntl.h>
#include <iconv.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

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

#ifdef _WIN32
#include "OTBveWindows.inl"
#endif

SecureRootReader::~SecureRootReader() {
	close();
}

void SecureRootReader::close() {
#ifdef _WIN32
	if (rootHandle_) CloseHandle(rootHandle_);
	rootHandle_ = nullptr;
#else
	if (rootFd_ >= 0) {
		::close(rootFd_);
		rootFd_ = -1;
	}
#endif
	rootDev_ = 0;
	filesRead_ = 0;
	totalBytesRead_ = 0;
}

bool SecureRootReader::openRoot(const std::string& rootPath, const ImportLimits& limits, std::vector<BveDiagnostic>& outDiags) {
	close();
	limits_ = limits;
	if (rootPath.empty() || rootPath.find('\0') != std::string::npos) {
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_EMPTY", {"", 0, 0},
			"選択フォルダが空です。", "存在するローカルフォルダを選択してください。");
		return false;
	}
#ifdef _WIN32
	rootHandle_ = openLocalRoot(rootPath, rootDev_);
	if (rootHandle_ == INVALID_HANDLE_VALUE) {
		rootHandle_ = nullptr;
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_OPEN", {"",0,0},
			"ローカルフォルダを開けません。","再解析ポイントを含まない場所を選択してください。");
		return false;
	}
#else
	int fd = ::open(rootPath.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	if (fd < 0) {
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_OPEN", {"", 0, 0},
			"選択フォルダを開けません（シンボリックリンクまたはアクセス不可）。", "実体のある通常フォルダを選択してください。");
		return false;
	}
	struct stat st {};
	if (::fstat(fd, &st) != 0 || !S_ISDIR(st.st_mode)) {
		::close(fd);
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_NOT_DIR", {"", 0, 0},
			"選択対象がディレクトリではありません。", "フォルダを選択してください。");
		return false;
	}
	rootFd_ = fd;
	rootDev_ = static_cast<uint64_t>(st.st_dev);
#endif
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

#ifdef _WIN32
	if (!rootHandle_) {
#else
	if (rootFd_ < 0) {
#endif
		addDiag(outDiags, ot::data::Severity::Error, "E_ROOT_CLOSED", span, "ルートハンドルが開かれていません。", "取込を再実行してください。");
		return false;
	}
	std::string checked;
	if (!resolveRelative("", normalizedRelPath, checked, span, outDiags) || checked != normalizedRelPath)
		return false;
	const auto dot = checked.rfind('.');
	const auto ext = dot == std::string::npos ? std::string() : toLowerAscii(checked.substr(dot));
	if (ext != ".txt" && ext != ".csv") {
		addDiag(outDiags, ot::data::Severity::Error, "E_TEXT_ONLY", span,
			"未対応の拡張子です。", "txt または csv を選択してください。");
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

#ifdef _WIN32
	FileGuard current;
	BY_HANDLE_FILE_INFORMATION info{};
	auto fail = [&](const char* code) {
		outRawBytes.clear();
		addDiag(outDiags, ot::data::Severity::Error, code, span, "読込不可。", "通常ファイルと上限を確認してください。");
		return false;
	};
	for (size_t i=0; i<segs.size(); ++i) {
		FileGuard next;
		if (!checkedOpen(i ? current.h : rootHandle_,segs[i],i+1<segs.size(),rootDev_,next,info))
			return fail(i+1<segs.size() ? "E_OPEN_DIR" : "E_OPEN_FILE");
		if (i) CloseHandle(current.h);
		current.h=next.release();
	}
	if (info.nNumberOfLinks!=1) return fail("E_HARDLINK");
	uint64_t size=(uint64_t(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
	if (size>limits_.maxSingleFileBytes) return fail("E_LIMIT_FILE_SIZE");
	if (size>limits_.maxTotalBytes-totalBytesRead_) return fail("E_LIMIT_TOTAL_SIZE");
	outRawBytes.resize(size_t(size));
	size_t cursor=0;
	while (cursor<size) {
		DWORD n=0;
		if (!ReadFile(current.h,outRawBytes.data()+cursor,DWORD(std::min<size_t>(size-cursor,16384)),&n,nullptr) || !n)
			return fail("E_READ_IO");
		cursor+=n;
	}
	BY_HANDLE_FILE_INFORMATION after{};
	if (!GetFileInformationByHandle(current.h,&after) || after.nNumberOfLinks!=1 ||
	    info.nFileSizeHigh!=after.nFileSizeHigh || info.nFileSizeLow!=after.nFileSizeLow ||
	    CompareFileTime(&info.ftLastWriteTime,&after.ftLastWriteTime)) return fail("E_CHANGED");
#else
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

	int fileFd = ::openat(curDirFd, segs.back().c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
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
	if (fst.st_nlink != 1) {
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
	struct stat after {};
	if (::fstat(fileFd, &after) || after.st_nlink != 1 || fst.st_size != after.st_size ||
	    outRawBytes.size() != fsize || fst.st_mtime != after.st_mtime || fst.st_ctime != after.st_ctime) {
		::close(fileFd);
		outRawBytes.clear();
		addDiag(outDiags, ot::data::Severity::Error, "E_CHANGED", span,
			"読込中に変更されました。", "編集を終了してください。");
		return false;
	}
	::close(fileFd);

#endif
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
#ifdef _WIN32
		if (winDecode(rawBytes,outUtf8)) return true;
		addDiag(outDiags, ot::data::Severity::Error, "E_ENCODING_SJIS", span, "CP932 変換失敗。", "文字コードを確認してください。");
		return false;
#else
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
#endif
	}

	addDiag(outDiags, ot::data::Severity::Error, "E_ENCODING_UNSUPPORTED", span,
		"未対応の文字コード指定です: " + std::string(encodingName), "UTF-8またはshift_jisを指定してください。");
	return false;
}

} // namespace ot::bve
