#pragma once

#include "OTCoreExport.h"

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ot::data {

enum class JsonType : uint8_t {
	Null,
	Bool,
	Number,
	String,
	Array,
	Object
};

struct JsonValue {
	JsonType type = JsonType::Null;
	bool boolVal = false;
	double numberVal = 0.0;
	std::string stringVal;
	std::vector<JsonValue> arrayVal;
	std::map<std::string, JsonValue> objectVal;

	bool isNull() const { return type == JsonType::Null; }
	bool isBool() const { return type == JsonType::Bool; }
	bool isNumber() const { return type == JsonType::Number; }
	bool isString() const { return type == JsonType::String; }
	bool isArray() const { return type == JsonType::Array; }
	bool isObject() const { return type == JsonType::Object; }

	const JsonValue* find(const std::string& key) const {
		if (!isObject()) return nullptr;
		auto it = objectVal.find(key);
		return it != objectVal.end() ? &it->second : nullptr;
	}
};

struct JsonParseResult {
	bool ok = false;
	JsonValue root;
	std::string error;
	size_t line = 1;
	size_t column = 1;
};

OTCORE_API JsonParseResult parseJson(std::string_view input);

} // namespace ot::data
