#include "Data/OTJson.h"

#include <cmath>
#include <cstdlib>

namespace ot::data {

namespace {

class Parser {
public:
	explicit Parser(std::string_view s) : src_(s) {}

	JsonParseResult run() {
		skipWs();
		JsonValue root;
		if (!parseValue(root, 0)) {
			return {false, {}, err_, line_, col_};
		}
		skipWs();
		if (pos_ != src_.size()) {
			setErr("unexpected trailing characters");
			return {false, {}, err_, line_, col_};
		}
		return {true, std::move(root), {}, line_, col_};
	}

private:
	static constexpr int kMaxDepth = 64;
	std::string_view src_;
	size_t pos_ = 0;
	size_t line_ = 1;
	size_t col_ = 1;
	std::string err_;

	void setErr(const std::string& msg) {
		if (err_.empty()) {
			err_ = msg;
		}
	}

	char peek() const {
		return pos_ < src_.size() ? src_[pos_] : '\0';
	}

	char get() {
		if (pos_ >= src_.size()) return '\0';
		char c = src_[pos_++];
		if (c == '\n') {
			++line_;
			col_ = 1;
		} else {
			++col_;
		}
		return c;
	}

	void skipWs() {
		while (pos_ < src_.size()) {
			char c = src_[pos_];
			if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
				get();
			} else {
				break;
			}
		}
	}

	bool consumeLiteral(std::string_view lit) {
		if (src_.substr(pos_, lit.size()) != lit) return false;
		for (size_t i = 0; i < lit.size(); ++i) get();
		return true;
	}

	bool parseValue(JsonValue& out, int depth) {
		if (depth > kMaxDepth) {
			setErr("json nesting depth exceeded");
			return false;
		}
		skipWs();
		char c = peek();
		if (c == '\0') {
			setErr("unexpected end of input");
			return false;
		}
		if (c == '{') return parseObject(out, depth + 1);
		if (c == '[') return parseArray(out, depth + 1);
		if (c == '"') {
			out.type = JsonType::String;
			return parseString(out.stringVal);
		}
		if (c == 't') {
			if (!consumeLiteral("true")) {
				setErr("invalid literal");
				return false;
			}
			out.type = JsonType::Bool;
			out.boolVal = true;
			return true;
		}
		if (c == 'f') {
			if (!consumeLiteral("false")) {
				setErr("invalid literal");
				return false;
			}
			out.type = JsonType::Bool;
			out.boolVal = false;
			return true;
		}
		if (c == 'n') {
			if (!consumeLiteral("null")) {
				setErr("invalid literal");
				return false;
			}
			out.type = JsonType::Null;
			return true;
		}
		if (c == '-' || (c >= '0' && c <= '9')) {
			return parseNumber(out);
		}
		setErr("unexpected token");
		return false;
	}

	bool parseString(std::string& out) {
		if (get() != '"') {
			setErr("expected '\"'");
			return false;
		}
		out.clear();
		while (pos_ < src_.size()) {
			char c = get();
			if (c == '"') return true;
			if (static_cast<unsigned char>(c) < 0x20) {
				setErr("unescaped control character in string");
				return false;
			}
			if (c == '\\') {
				if (pos_ >= src_.size()) {
					setErr("unterminated escape sequence");
					return false;
				}
				char e = get();
				switch (e) {
					case '"': out.push_back('"'); break;
					case '\\': out.push_back('\\'); break;
					case '/': out.push_back('/'); break;
					case 'b': out.push_back('\b'); break;
					case 'f': out.push_back('\f'); break;
					case 'n': out.push_back('\n'); break;
					case 'r': out.push_back('\r'); break;
					case 't': out.push_back('\t'); break;
					case 'u': {
						uint32_t cp = 0;
						if (!parseHex4(cp)) return false;
						if (cp >= 0xD800 && cp <= 0xDBFF) {
							if (pos_ + 2 <= src_.size() && src_[pos_] == '\\' && src_[pos_ + 1] == 'u') {
								get();
								get();
								uint32_t low = 0;
								if (!parseHex4(low)) return false;
								if (low >= 0xDC00 && low <= 0xDFFF) {
									cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
								} else {
									setErr("invalid unicode surrogate pair");
									return false;
								}
							} else {
								setErr("unpaired high surrogate");
								return false;
							}
						}
						appendUtf8(out, cp);
						break;
					}
					default:
						setErr("invalid escape sequence");
						return false;
				}
			} else {
				out.push_back(c);
			}
		}
		setErr("unterminated string");
		return false;
	}

	bool parseHex4(uint32_t& out) {
		out = 0;
		for (int i = 0; i < 4; ++i) {
			if (pos_ >= src_.size()) {
				setErr("incomplete unicode escape");
				return false;
			}
			char c = get();
			out <<= 4;
			if (c >= '0' && c <= '9') out |= static_cast<uint32_t>(c - '0');
			else if (c >= 'a' && c <= 'f') out |= static_cast<uint32_t>(c - 'a' + 10);
			else if (c >= 'A' && c <= 'F') out |= static_cast<uint32_t>(c - 'A' + 10);
			else {
				setErr("invalid hex digit in unicode escape");
				return false;
			}
		}
		return true;
	}

	static void appendUtf8(std::string& out, uint32_t cp) {
		if (cp <= 0x7F) {
			out.push_back(static_cast<char>(cp));
		} else if (cp <= 0x7FF) {
			out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
			out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
		} else if (cp <= 0xFFFF) {
			out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
			out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
		} else {
			out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
			out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
			out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
		}
	}

	bool parseNumber(JsonValue& out) {
		size_t start = pos_;
		if (peek() == '-') get();
		if (peek() == '0') {
			get();
		} else if (peek() >= '1' && peek() <= '9') {
			while (peek() >= '0' && peek() <= '9') get();
		} else {
			setErr("invalid number");
			return false;
		}
		if (peek() == '.') {
			get();
			if (!(peek() >= '0' && peek() <= '9')) {
				setErr("invalid fractional number");
				return false;
			}
			while (peek() >= '0' && peek() <= '9') get();
		}
		if (peek() == 'e' || peek() == 'E') {
			get();
			if (peek() == '+' || peek() == '-') get();
			if (!(peek() >= '0' && peek() <= '9')) {
				setErr("invalid exponent");
				return false;
			}
			while (peek() >= '0' && peek() <= '9') get();
		}
		std::string numStr(src_.substr(start, pos_ - start));
		char* endPtr = nullptr;
		double val = std::strtod(numStr.c_str(), &endPtr);
		if (endPtr != numStr.c_str() + numStr.size() || !std::isfinite(val)) {
			setErr("non-finite or malformed number");
			return false;
		}
		out.type = JsonType::Number;
		out.numberVal = val;
		return true;
	}

	bool parseArray(JsonValue& out, int depth) {
		get(); // '['
		out.type = JsonType::Array;
		skipWs();
		if (peek() == ']') {
			get();
			return true;
		}
		while (true) {
			JsonValue elem;
			if (!parseValue(elem, depth)) return false;
			out.arrayVal.push_back(std::move(elem));
			skipWs();
			char c = peek();
			if (c == ',') {
				get();
				continue;
			}
			if (c == ']') {
				get();
				return true;
			}
			setErr("expected ',' or ']' in array");
			return false;
		}
	}

	bool parseObject(JsonValue& out, int depth) {
		get(); // '{'
		out.type = JsonType::Object;
		skipWs();
		if (peek() == '}') {
			get();
			return true;
		}
		while (true) {
			skipWs();
			if (peek() != '"') {
				setErr("expected string key in object");
				return false;
			}
			std::string key;
			if (!parseString(key)) return false;
			skipWs();
			if (get() != ':') {
				setErr("expected ':' after key");
				return false;
			}
			JsonValue val;
			if (!parseValue(val, depth)) return false;
			out.objectVal[std::move(key)] = std::move(val);
			skipWs();
			char c = peek();
			if (c == ',') {
				get();
				continue;
			}
			if (c == '}') {
				get();
				return true;
			}
			setErr("expected ',' or '}' in object");
			return false;
		}
	}
};

} // namespace

JsonParseResult parseJson(std::string_view input) {
	Parser p(input);
	return p.run();
}

} // namespace ot::data
