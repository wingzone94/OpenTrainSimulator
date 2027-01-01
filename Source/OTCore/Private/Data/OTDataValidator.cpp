#include "Data/OTDataValidator.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace ot::data {

namespace {

void addError(std::vector<Diagnostic>& diags, const std::string& code, const std::string& path, const std::string& msg) {
	diags.push_back({Severity::Error, code, path, msg});
}

bool isHexSha256(std::string_view s) {
	if (s.size() != 64) return false;
	for (char c : s) {
		bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
		if (!ok) return false;
	}
	return true;
}

bool isFinitePositive(double v) {
	return std::isfinite(v) && v > 0.0;
}

bool isFiniteNonNegative(double v) {
	return std::isfinite(v) && v >= 0.0;
}

bool getStringField(const JsonValue& obj, const std::string& key, std::string& out, bool required, std::vector<Diagnostic>& diags, const std::string& path) {
	const JsonValue* v = obj.find(key);
	if (!v) {
		if (required) addError(diags, "missing_field", path + "." + key, "required string field missing");
		return !required;
	}
	if (!v->isString()) {
		addError(diags, "type_error", path + "." + key, "expected string");
		return false;
	}
	out = v->stringVal;
	return true;
}

bool getNumberField(const JsonValue& obj, const std::string& key, double& out, bool required, std::vector<Diagnostic>& diags, const std::string& path) {
	const JsonValue* v = obj.find(key);
	if (!v) {
		if (required) addError(diags, "missing_field", path + "." + key, "required number field missing");
		return !required;
	}
	if (!v->isNumber() || !std::isfinite(v->numberVal)) {
		addError(diags, "type_error", path + "." + key, "expected finite number");
		return false;
	}
	out = v->numberVal;
	return true;
}

bool getIntField(const JsonValue& obj, const std::string& key, int64_t& out, bool required, std::vector<Diagnostic>& diags, const std::string& path) {
	double num = 0.0;
	if (!getNumberField(obj, key, num, required, diags, path)) return false;
	if (!obj.find(key)) return true;
	double rounded = std::round(num);
	if (std::abs(num - rounded) > 1e-9) {
		addError(diags, "type_error", path + "." + key, "expected integer");
		return false;
	}
	out = static_cast<int64_t>(rounded);
	return true;
}

bool getBoolField(const JsonValue& obj, const std::string& key, bool& out, bool required, std::vector<Diagnostic>& diags, const std::string& path) {
	const JsonValue* v = obj.find(key);
	if (!v) {
		if (required) addError(diags, "missing_field", path + "." + key, "required bool field missing");
		return !required;
	}
	if (!v->isBool()) {
		addError(diags, "type_error", path + "." + key, "expected bool");
		return false;
	}
	out = v->boolVal;
	return true;
}

bool parseNodeKind(std::string_view s, NodeKind& out) {
	if (s == "station") { out = NodeKind::Station; return true; }
	if (s == "junction") { out = NodeKind::Junction; return true; }
	if (s == "portal") { out = NodeKind::Portal; return true; }
	return false;
}

bool parsePackKind(std::string_view s, PackKind& out) {
	if (s == "core") { out = PackKind::Core; return true; }
	if (s == "route") { out = PackKind::Route; return true; }
	if (s == "vehicle") { out = PackKind::Vehicle; return true; }
	if (s == "local") { out = PackKind::Local; return true; }
	return false;
}

bool parseUnitRole(std::string_view s, UnitRole& out) {
	if (s == "main") { out = UnitRole::Main; return true; }
	if (s == "addon") { out = UnitRole::Addon; return true; }
	return false;
}

bool parseTrigger(std::string_view s, EventTrigger& out) {
	if (s == "arrival") { out = EventTrigger::Arrival; return true; }
	if (s == "stopped") { out = EventTrigger::Stopped; return true; }
	if (s == "departure") { out = EventTrigger::Departure; return true; }
	return false;
}

bool parseEventKind(std::string_view s, EventKind& out) {
	if (s == "AutoCut") { out = EventKind::AutoCut; return true; }
	if (s == "Detach") { out = EventKind::Detach; return true; }
	if (s == "RhythmJoin") { out = EventKind::RhythmJoin; return true; }
	return false;
}

bool parseFormationObj(const JsonValue& fj, Formation& out, std::vector<Diagnostic>& diags, const std::string& path) {
	if (!fj.isObject()) {
		addError(diags, "type_error", path, "formation must be object");
		return false;
	}
	bool ok = getStringField(fj, "id", out.id, true, diags, path);
	const JsonValue* unitsArr = fj.find("units");
	if (!unitsArr || !unitsArr->isArray()) {
		addError(diags, "missing_field", path + ".units", "formation.units must be array");
		return false;
	}
	for (size_t i = 0; i < unitsArr->arrayVal.size(); ++i) {
		const JsonValue& u = unitsArr->arrayVal[i];
		FormationUnitRef ref;
		std::string up = path + ".units[" + std::to_string(i) + "]";
		ok &= getStringField(u, "unitId", ref.unitId, true, diags, up);
		ok &= getBoolField(u, "reverse", ref.reverse, false, diags, up);
		out.units.push_back(std::move(ref));
	}
	return ok;
}

bool parsePathObj(const JsonValue& pj, Path& out, std::vector<Diagnostic>& diags, const std::string& path) {
	if (!pj.isObject()) {
		addError(diags, "type_error", path, "path must be object");
		return false;
	}
	bool ok = getStringField(pj, "id", out.id, true, diags, path);
	const JsonValue* edgesArr = pj.find("edgeIds");
	if (!edgesArr || !edgesArr->isArray()) {
		addError(diags, "missing_field", path + ".edgeIds", "path.edgeIds must be array");
		return false;
	}
	for (size_t i = 0; i < edgesArr->arrayVal.size(); ++i) {
		if (!edgesArr->arrayVal[i].isString()) {
			addError(diags, "type_error", path + ".edgeIds[" + std::to_string(i) + "]", "expected string");
			ok = false;
		} else {
			out.edgeIds.push_back(edgesArr->arrayVal[i].stringVal);
		}
	}
	return ok;
}

bool parseServiceObj(const JsonValue& sj, Service& out, std::vector<Diagnostic>& diags, const std::string& path) {
	if (!sj.isObject()) {
		addError(diags, "type_error", path, "service must be object");
		return false;
	}
	bool ok = true;
	ok &= getStringField(sj, "id", out.id, true, diags, path);
	ok &= getStringField(sj, "pathId", out.pathId, true, diags, path);
	ok &= getStringField(sj, "formationId", out.formationId, true, diags, path);
	int64_t seedSigned = 0;
	ok &= getIntField(sj, "seed", seedSigned, false, diags, path);
	if (seedSigned < 0) {
		addError(diags, "range_error", path + ".seed", "seed must be non-negative");
		ok = false;
	} else {
		out.seed = static_cast<uint64_t>(seedSigned);
	}
	ok &= getStringField(sj, "era", out.era, false, diags, path);
	ok &= getStringField(sj, "serviceClass", out.serviceClass, false, diags, path);

	const JsonValue* callsArr = sj.find("calls");
	if (!callsArr || !callsArr->isArray()) {
		addError(diags, "missing_field", path + ".calls", "service.calls must be array");
		ok = false;
	} else {
		for (size_t i = 0; i < callsArr->arrayVal.size(); ++i) {
			const JsonValue& cj = callsArr->arrayVal[i];
			Call c;
			std::string cp = path + ".calls[" + std::to_string(i) + "]";
			ok &= getIntField(cj, "vertex", c.vertex, true, diags, cp);
			ok &= getStringField(cj, "nodeId", c.nodeId, true, diags, cp);
			ok &= getIntField(cj, "arrS", c.arrS, true, diags, cp);
			ok &= getIntField(cj, "depS", c.depS, true, diags, cp);
			out.calls.push_back(std::move(c));
		}
	}

	if (const JsonValue* eventsArr = sj.find("events")) {
		if (!eventsArr->isArray()) {
			addError(diags, "type_error", path + ".events", "service.events must be array");
			ok = false;
		} else {
			for (size_t i = 0; i < eventsArr->arrayVal.size(); ++i) {
				const JsonValue& ej = eventsArr->arrayVal[i];
				ServiceEvent ev;
				std::string ep = path + ".events[" + std::to_string(i) + "]";
				ok &= getStringField(ej, "id", ev.id, true, diags, ep);
				ok &= getIntField(ej, "callIndex", ev.callIndex, true, diags, ep);
				std::string trigStr, kindStr;
				ok &= getStringField(ej, "trigger", trigStr, true, diags, ep);
				ok &= getStringField(ej, "kind", kindStr, true, diags, ep);
				if (!parseTrigger(trigStr, ev.trigger)) {
					addError(diags, "invalid_enum", ep + ".trigger", "unknown trigger: " + trigStr);
					ok = false;
				}
				if (!parseEventKind(kindStr, ev.kind)) {
					addError(diags, "invalid_enum", ep + ".kind", "unknown event kind: " + kindStr);
					ok = false;
				}
				const JsonValue* payload = ej.find("payload");
				if (!payload || !payload->isObject()) {
					addError(diags, "missing_field", ep + ".payload", "event payload must be object");
					ok = false;
				} else if (ev.kind == EventKind::AutoCut) {
					ok &= getIntField(*payload, "carIndex", ev.autoCut.carIndex, true, diags, ep + ".payload");
					ok &= getStringField(*payload, "doorGroup", ev.autoCut.doorGroup, true, diags, ep + ".payload");
				} else if (ev.kind == EventKind::Detach) {
					ok &= getStringField(*payload, "unitId", ev.detachUnitId, true, diags, ep + ".payload");
				} else if (ev.kind == EventKind::RhythmJoin) {
					ok &= getStringField(*payload, "unitId", ev.rhythmJoin.unitId, true, diags, ep + ".payload");
					ok &= getIntField(*payload, "targetTick", ev.rhythmJoin.targetTick, true, diags, ep + ".payload");
					ok &= getIntField(*payload, "halfWindowTicks", ev.rhythmJoin.halfWindowTicks, true, diags, ep + ".payload");
					ok &= getBoolField(*payload, "atFront", ev.rhythmJoin.atFront, false, diags, ep + ".payload");
					ok &= getBoolField(*payload, "reverse", ev.rhythmJoin.reverse, false, diags, ep + ".payload");
				}
				if (payload && payload->isObject() && ev.kind!=EventKind::AutoCut)
					ok &= getIntField(*payload, "waitTicks", ev.waitTicks, false, diags, ep + ".payload");
				out.events.push_back(std::move(ev));
			}
		}
	}

	if (const JsonValue* bandsArr = sj.find("speedBands")) {
		if (!bandsArr->isArray()) {
			addError(diags, "type_error", path + ".speedBands", "speedBands must be array");
			ok = false;
		} else {
			for (size_t i = 0; i < bandsArr->arrayVal.size(); ++i) {
				const JsonValue& bj = bandsArr->arrayVal[i];
				SpeedBand b;
				std::string bp = path + ".speedBands[" + std::to_string(i) + "]";
				ok &= getNumberField(bj, "startM", b.startM, true, diags, bp);
				ok &= getNumberField(bj, "endM", b.endM, true, diags, bp);
				ok &= getNumberField(bj, "limitMps", b.limitMps, true, diags, bp);
				if (bj.find("noticeM") != nullptr) {
					double nm = 0.0;
					if (getNumberField(bj, "noticeM", nm, false, diags, bp)) {
						b.noticeM = nm;
					} else {
						ok = false;
					}
				}
				out.speedBands.push_back(b);
			}
		}
	}

	return ok;
}

} // namespace

bool isValidId(std::string_view id) {
	if (id.empty()) return false;
	for (char c : id) {
		bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
		if (!ok) return false;
	}
	return true;
}

bool parseAndCheckSchemaVersion(std::string_view version, int& outMajor, int& outMinor) {
	auto dot = version.find('.');
	if (dot == std::string_view::npos || dot == 0 || dot + 1 >= version.size()) return false;
	if (version.find('.', dot + 1) != std::string_view::npos) return false;
	auto parsePart = [](std::string_view part, int& out) -> bool {
		int val = 0;
		for (char c : part) {
			if (c < '0' || c > '9') return false;
			val = val * 10 + (c - '0');
			if (val > 100000) return false;
		}
		out = val;
		return true;
	};
	if (!parsePart(version.substr(0, dot), outMajor)) return false;
	if (!parsePart(version.substr(dot + 1), outMinor)) return false;
	if (outMajor != kSupportedSchemaMajor) return false;
	if (outMinor > kSupportedSchemaMinor) return false;
	return true;
}

static bool singleTen(TrainSeries s) {
    return s==TrainSeries::SeriesE233_7000 || s==TrainSeries::Sotetsu12000 || s==TrainSeries::Sotetsu20000 ||
        s==TrainSeries::Tokyu5050_4000;
}
static size_t fixedCars(TrainSeries s) {
    if (s==TrainSeries::Series313_3000)return 2;
    if (s==TrainSeries::Series211_5000)return 3;
    if (s==TrainSeries::Series315_3000)return 4;
    if (s==TrainSeries::SeriesE233_1000)return 10;
    if (s==TrainSeries::SeriesHK100)return 2;
    if (s==TrainSeries::Series681)return 9;
    if (s==TrainSeries::Series683_8000)return 9;
    if (s==TrainSeries::SeriesKiHa120)return 1;
    if (s==TrainSeries::SeriesKiHa52)return 1;
    if (s==TrainSeries::SeriesE127_100)return 2;
    if (s==TrainSeries::Series103_Keiyo)return 10;
    if (s==TrainSeries::Series201_Keiyo)return 10;
    if (s==TrainSeries::Series205_Keiyo)return 10;
    if (s==TrainSeries::Series209_Keiyo)return 10;
    if (s==TrainSeries::Series205_Musashino)return 8;
    if (s==TrainSeries::Series209_Musashino)return 8;
    if (s==TrainSeries::SeriesE231_Musashino)return 8;
    if (s==TrainSeries::SeriesKiHa75)return 2;
    if (s==TrainSeries::Series201_Yamatoji)return 6;
    if (s==TrainSeries::Series521_Hokuriku)return 2;
    if (s==TrainSeries::Series413)return 3;
    if (s==TrainSeries::Series475)return 3;
    if (s==TrainSeries::Series415_800)return 3;
    if (s==TrainSeries::Series485)return 6;
    if (s==TrainSeries::Series489)return 6;
    if (s==TrainSeries::SeriesEF81_24)return 10;
    if (s==TrainSeries::SeriesE233_5000)return 10;
    if (s==TrainSeries::SeriesE233_6000)return 8;
    if (s==TrainSeries::Series205_Yokohama)return 8;
    if (s==TrainSeries::Series113_Okayama)return 4;
    if (s==TrainSeries::Series223_5000)return 2;
    if (s==TrainSeries::Series227_500)return 2;
    if (s==TrainSeries::SeriesE131_0)return 2;
    if (s==TrainSeries::Series115_Okayama)return 3;
    if (s==TrainSeries::Series223_0)return 2;
    if (s==TrainSeries::Series227_500_L)return 3;
    if (s==TrainSeries::Series115_Shinano)return 3;
    if (s==TrainSeries::Series115_Nagano)return 3;
    if (s==TrainSeries::Series115_Shonan)return 6;
    if (s==TrainSeries::SeriesSR1)return 2;
    if (s==TrainSeries::SeriesET127)return 2;
    if (s==TrainSeries::Series189)return 9;
    if (s==TrainSeries::Series113_Shonan)return 11;
    if (s==TrainSeries::Series185)return 10;
    if (s==TrainSeries::SeriesE257_2000)return 9;
    if (s==TrainSeries::Series211_3000)return 10;
    if (s==TrainSeries::Series215)return 10;
    if (s==TrainSeries::Series311)return 4;
    if (s==TrainSeries::Series313_5000)return 6;
    if (s==TrainSeries::Series113_Kansai)return 8;
    if (s==TrainSeries::Series207)return 7;
    if (s==TrainSeries::Series221)return 8;
    if (s==TrainSeries::Series223_2000)return 8;
    if (s==TrainSeries::Series225_0)return 8;
    if (s==TrainSeries::Series321)return 7;
    if (s==TrainSeries::SeriesE231_1000)return 5;
    if (s==TrainSeries::SeriesE233_3000)return 5;
    if (s==TrainSeries::SeriesE131_500)return 4;
    if (s==TrainSeries::SeriesE131_1000)return 3;
    if (s==TrainSeries::Series373)return 3;
    if (s==TrainSeries::Series383)return 6;
    if (s==TrainSeries::SeriesHC85)return 4;
    if (s==TrainSeries::SeriesHOT7000)return 5;
    if (s==TrainSeries::Series285)return 7;
    if (s==TrainSeries::SeriesKiHa11_300)return 1;
    if (s==TrainSeries::SeriesE231_1000_Ten)return 10;
    if (s==TrainSeries::SeriesE233_3000_Ten)return 10;
    if (s==TrainSeries::Series209_Keihin)return 10;
    if (s==TrainSeries::Series209_500_Keihin)return 10;
    if (s==TrainSeries::Series209_500)return 10;
    if (s==TrainSeries::Series205_Yamanote)return 11;
    if (s==TrainSeries::SeriesE231_500)return 11;
    if (s==TrainSeries::SeriesE235_0)return 11;
    if (s==TrainSeries::Series201)return 10;
    if (s==TrainSeries::SeriesE233_0)return 10;
    if (s==TrainSeries::SeriesE233_0_Four)return 4;
    if (s==TrainSeries::SeriesE257_0)return 9;
    if (s==TrainSeries::SeriesE353)return 9;
    if (s==TrainSeries::SeriesE231_0)return 10;
    if (s==TrainSeries::SeriesE231_900)return 10;
    if (s==TrainSeries::SeriesE235_Sobu)return 10;
    if (s==TrainSeries::SeriesE231_800)return 10;
    if (s==TrainSeries::Metro05)return 10;
    if (s==TrainSeries::Metro07)return 10;
    if (s==TrainSeries::Metro15000)return 10;
    if (s==TrainSeries::Toyo2000)return 10;
    if (s==TrainSeries::Series103_Tsurumi)return 3;
    if (s==TrainSeries::Series205_1100)return 3;
    if (s==TrainSeries::Series101_Nambu)return 2;
    if (s==TrainSeries::Series205_1000)return 2;
    if (s==TrainSeries::SeriesE127_0)return 2;
    if (s==TrainSeries::SeriesE131_200)return 3;
    if (s==TrainSeries::Series211_Nagano)return 6;
    if (s==TrainSeries::Series183)return 10;
    if (s==TrainSeries::Series251)return 10;
    if (s==TrainSeries::SeriesE257_2500)return 5;
    if (s==TrainSeries::Odakyu4000)return 10;
    if (s==TrainSeries::Odakyu3000)return 6;
    if (s==TrainSeries::Metro16000)return 10;
    if (s==TrainSeries::SeriesE233_2000)return 10;
    if (s==TrainSeries::SeriesE231_Joban)return 10;
    if (s==TrainSeries::Odakyu60000)return 10;
    if (s==TrainSeries::Series521)return 2;
    if (singleTen(s))return 10;
    if (s==TrainSeries::Tokyu3020 || s==TrainSeries::Tokyu3000 ||
        s==TrainSeries::Tokyu3000Renewal || s==TrainSeries::Tokyu5080 || s==TrainSeries::Tokyu5050_Renewal ||
        s==TrainSeries::Tokyu5050 || s==TrainSeries::Metro17000_8)return 8;
    if (s==TrainSeries::Metro10000 || s==TrainSeries::Metro17000 || s==TrainSeries::Seibu6000 || s==TrainSeries::Seibu40000 || s==TrainSeries::Tobu9000 || s==TrainSeries::Tobu50070)return 10;
    return 0;
}
bool parseTrainSeries(std::string_view s, TrainSeries& out) {
    if (s=="313_3000") {out=TrainSeries::Series313_3000;return true;}
    if (s=="211_5000") {out=TrainSeries::Series211_5000;return true;}
    if (s=="315_3000") {out=TrainSeries::Series315_3000;return true;}
    if (s=="e233_1000") {out=TrainSeries::SeriesE233_1000;return true;}
    if (s=="hk100") {out=TrainSeries::SeriesHK100;return true;}
    if (s=="681") {out=TrainSeries::Series681;return true;}
    if (s=="683_8000") {out=TrainSeries::Series683_8000;return true;}
    if (s=="kiha120") {out=TrainSeries::SeriesKiHa120;return true;}
    if (s=="kiha52") {out=TrainSeries::SeriesKiHa52;return true;}
    if (s=="e127_100") {out=TrainSeries::SeriesE127_100;return true;}
    if (s=="103_keiyo") {out=TrainSeries::Series103_Keiyo;return true;}
    if (s=="201_keiyo") {out=TrainSeries::Series201_Keiyo;return true;}
    if (s=="205_keiyo") {out=TrainSeries::Series205_Keiyo;return true;}
    if (s=="209_keiyo") {out=TrainSeries::Series209_Keiyo;return true;}
    if (s=="205_musashino") {out=TrainSeries::Series205_Musashino;return true;}
    if (s=="209_musashino") {out=TrainSeries::Series209_Musashino;return true;}
    if (s=="e231_musashino") {out=TrainSeries::SeriesE231_Musashino;return true;}
    if (s=="kiha75") {out=TrainSeries::SeriesKiHa75;return true;}
    if (s=="201_yamatoji") {out=TrainSeries::Series201_Yamatoji;return true;}
    if (s=="521_hokuriku") {out=TrainSeries::Series521_Hokuriku;return true;}
    if (s=="413") {out=TrainSeries::Series413;return true;}
    if (s=="475") {out=TrainSeries::Series475;return true;}
    if (s=="415_800") {out=TrainSeries::Series415_800;return true;}
    if (s=="485") {out=TrainSeries::Series485;return true;}
    if (s=="489") {out=TrainSeries::Series489;return true;}
    if (s=="ef81_24") {out=TrainSeries::SeriesEF81_24;return true;}
    if (s=="e233_5000") {out=TrainSeries::SeriesE233_5000;return true;}
    if (s=="e233_6000") {out=TrainSeries::SeriesE233_6000;return true;}
    if (s=="205_yokohama") {out=TrainSeries::Series205_Yokohama;return true;}
    if (s=="113_okayama") {out=TrainSeries::Series113_Okayama;return true;}
    if (s=="223_5000") {out=TrainSeries::Series223_5000;return true;}
    if (s=="227_500") {out=TrainSeries::Series227_500;return true;}
    if (s=="e131_0") {out=TrainSeries::SeriesE131_0;return true;}
    if (s=="115_okayama") {out=TrainSeries::Series115_Okayama;return true;}
    if (s=="223_0") {out=TrainSeries::Series223_0;return true;}
    if (s=="227_500_l") {out=TrainSeries::Series227_500_L;return true;}
    if (s=="115_shinano") {out=TrainSeries::Series115_Shinano;return true;}
    if (s=="115_nagano") {out=TrainSeries::Series115_Nagano;return true;}
    if (s=="115_shonan") {out=TrainSeries::Series115_Shonan;return true;}
    if (s=="sr1") {out=TrainSeries::SeriesSR1;return true;}
    if (s=="et127") {out=TrainSeries::SeriesET127;return true;}
    if (s=="189") {out=TrainSeries::Series189;return true;}
    if (s=="113_shonan") {out=TrainSeries::Series113_Shonan;return true;}
    if (s=="185") {out=TrainSeries::Series185;return true;}
    if (s=="e257_2000") {out=TrainSeries::SeriesE257_2000;return true;}
    if (s=="211_3000") {out=TrainSeries::Series211_3000;return true;}
    if (s=="215") {out=TrainSeries::Series215;return true;}
    if (s=="311") {out=TrainSeries::Series311;return true;}
    if (s=="313_5000") {out=TrainSeries::Series313_5000;return true;}
    if (s=="113_kansai") {out=TrainSeries::Series113_Kansai;return true;}
    if (s=="207") {out=TrainSeries::Series207;return true;}
    if (s=="221") {out=TrainSeries::Series221;return true;}
    if (s=="223_2000") {out=TrainSeries::Series223_2000;return true;}
    if (s=="225_0") {out=TrainSeries::Series225_0;return true;}
    if (s=="321") {out=TrainSeries::Series321;return true;}
    if (s=="e231_1000") {out=TrainSeries::SeriesE231_1000;return true;}
    if (s=="e233_3000") {out=TrainSeries::SeriesE233_3000;return true;}
    if (s=="e131_500") {out=TrainSeries::SeriesE131_500;return true;}
    if (s=="e131_1000") {out=TrainSeries::SeriesE131_1000;return true;}
    if (s=="373") {out=TrainSeries::Series373;return true;}
    if (s=="383") {out=TrainSeries::Series383;return true;}
    if (s=="hc85") {out=TrainSeries::SeriesHC85;return true;}
    if (s=="hot7000") {out=TrainSeries::SeriesHOT7000;return true;}
    if (s=="285") {out=TrainSeries::Series285;return true;}
    if (s=="kiha11_300") {out=TrainSeries::SeriesKiHa11_300;return true;}
    if (s=="e231_1000_ten") {out=TrainSeries::SeriesE231_1000_Ten;return true;}
    if (s=="e233_3000_ten") {out=TrainSeries::SeriesE233_3000_Ten;return true;}
    if (s=="209_keihin") {out=TrainSeries::Series209_Keihin;return true;}
    if (s=="209_500_keihin") {out=TrainSeries::Series209_500_Keihin;return true;}
    if (s=="209_500") {out=TrainSeries::Series209_500;return true;}
    if (s=="205_yamanote") {out=TrainSeries::Series205_Yamanote;return true;}
    if (s=="e231_500") {out=TrainSeries::SeriesE231_500;return true;}
    if (s=="e235_0") {out=TrainSeries::SeriesE235_0;return true;}
    if (s=="201") {out=TrainSeries::Series201;return true;}
    if (s=="e233_0") {out=TrainSeries::SeriesE233_0;return true;}
    if (s=="e233_0_four") {out=TrainSeries::SeriesE233_0_Four;return true;}
    if (s=="e257_0") {out=TrainSeries::SeriesE257_0;return true;}
    if (s=="e353") {out=TrainSeries::SeriesE353;return true;}
    if (s=="e231_0") {out=TrainSeries::SeriesE231_0;return true;}
    if (s=="e231_900") {out=TrainSeries::SeriesE231_900;return true;}
    if (s=="e235_sobu") {out=TrainSeries::SeriesE235_Sobu;return true;}
    if (s=="e231_800") {out=TrainSeries::SeriesE231_800;return true;}
    if (s=="metro05") {out=TrainSeries::Metro05;return true;}
    if (s=="metro07") {out=TrainSeries::Metro07;return true;}
    if (s=="metro15000") {out=TrainSeries::Metro15000;return true;}
    if (s=="toyo2000") {out=TrainSeries::Toyo2000;return true;}
    if (s=="103_tsurumi") {out=TrainSeries::Series103_Tsurumi;return true;}
    if (s=="205_1100") {out=TrainSeries::Series205_1100;return true;}
    if (s=="101_nambu") {out=TrainSeries::Series101_Nambu;return true;}
    if (s=="205_1000") {out=TrainSeries::Series205_1000;return true;}
    if (s=="e127_0") {out=TrainSeries::SeriesE127_0;return true;}
    if (s=="e131_200") {out=TrainSeries::SeriesE131_200;return true;}
    if (s=="211_nagano") {out=TrainSeries::Series211_Nagano;return true;}
    if (s=="183") {out=TrainSeries::Series183;return true;}
    if (s=="251") {out=TrainSeries::Series251;return true;}
    if (s=="e257_2500") {out=TrainSeries::SeriesE257_2500;return true;}
    if (s=="odakyu4000") {out=TrainSeries::Odakyu4000;return true;}
    if (s=="odakyu3000") {out=TrainSeries::Odakyu3000;return true;}
    if (s=="metro16000") {out=TrainSeries::Metro16000;return true;}
    if (s=="e233_2000") {out=TrainSeries::SeriesE233_2000;return true;}
    if (s=="e231_joban") {out=TrainSeries::SeriesE231_Joban;return true;}
    if (s=="odakyu60000") {out=TrainSeries::Odakyu60000;return true;}
    if (s=="tokyu5050_renewal") {out=TrainSeries::Tokyu5050_Renewal;return true;}
    if (s=="tokyu5050") {out=TrainSeries::Tokyu5050;return true;}
    if (s=="metro10000") {out=TrainSeries::Metro10000;return true;}
    if (s=="metro17000") {out=TrainSeries::Metro17000;return true;}
    if (s=="metro17000_8") {out=TrainSeries::Metro17000_8;return true;}
    if (s=="seibu6000") {out=TrainSeries::Seibu6000;return true;}
    if (s=="seibu40000") {out=TrainSeries::Seibu40000;return true;}
    if (s=="tobu9000") {out=TrainSeries::Tobu9000;return true;}
    if (s=="tobu50070") {out=TrainSeries::Tobu50070;return true;}
	if (s=="e233_7000") {out=TrainSeries::SeriesE233_7000;return true;}
    if (s=="sotetsu12000") {out=TrainSeries::Sotetsu12000;return true;}
    if (s=="tokyu3020") {out=TrainSeries::Tokyu3020;return true;}
    if (s=="tokyu5050_4000") {out=TrainSeries::Tokyu5050_4000;return true;}
    if (s=="tokyu3000") {out=TrainSeries::Tokyu3000;return true;}
    if (s=="tokyu3000renewal") {out=TrainSeries::Tokyu3000Renewal;return true;}
    if (s=="tokyu5080") {out=TrainSeries::Tokyu5080;return true;}
    if (s=="hp521") {out=TrainSeries::Series521;return true;}
    if (s=="sotetsu20000") {out=TrainSeries::Sotetsu20000;return true;}
    if (s == "113") { out = TrainSeries::Series113; return true; }
	if (s == "e217") { out = TrainSeries::SeriesE217; return true; }
	if (s == "e235_1000") { out = TrainSeries::SeriesE235_1000; return true; }
	return false;
}

std::string_view trainSeriesToString(TrainSeries s) {
	switch (s) {
        case TrainSeries::Series313_3000:return "313_3000";
        case TrainSeries::Series211_5000:return "211_5000";
        case TrainSeries::Series315_3000:return "315_3000";
        case TrainSeries::SeriesE233_1000:return "e233_1000";
        case TrainSeries::SeriesHK100:return "hk100";
        case TrainSeries::Series681:return "681";
        case TrainSeries::Series683_8000:return "683_8000";
        case TrainSeries::SeriesKiHa120:return "kiha120";
        case TrainSeries::SeriesKiHa52:return "kiha52";
        case TrainSeries::SeriesE127_100:return "e127_100";
        case TrainSeries::Series103_Keiyo:return "103_keiyo";
        case TrainSeries::Series201_Keiyo:return "201_keiyo";
        case TrainSeries::Series205_Keiyo:return "205_keiyo";
        case TrainSeries::Series209_Keiyo:return "209_keiyo";
        case TrainSeries::Series205_Musashino:return "205_musashino";
        case TrainSeries::Series209_Musashino:return "209_musashino";
        case TrainSeries::SeriesE231_Musashino:return "e231_musashino";
        case TrainSeries::SeriesKiHa75:return "kiha75";
        case TrainSeries::Series201_Yamatoji:return "201_yamatoji";
        case TrainSeries::Series521_Hokuriku:return "521_hokuriku";
        case TrainSeries::Series413:return "413";
        case TrainSeries::Series475:return "475";
        case TrainSeries::Series415_800:return "415_800";
        case TrainSeries::Series485:return "485";
        case TrainSeries::Series489:return "489";
        case TrainSeries::SeriesEF81_24:return "ef81_24";
        case TrainSeries::SeriesE233_5000:return "e233_5000";
        case TrainSeries::SeriesE233_6000:return "e233_6000";
        case TrainSeries::Series205_Yokohama:return "205_yokohama";
        case TrainSeries::Series113_Okayama:return "113_okayama";
        case TrainSeries::Series223_5000:return "223_5000";
        case TrainSeries::Series227_500:return "227_500";
        case TrainSeries::SeriesE131_0:return "e131_0";
        case TrainSeries::Series115_Okayama:return "115_okayama";
        case TrainSeries::Series223_0:return "223_0";
        case TrainSeries::Series227_500_L:return "227_500_l";
        case TrainSeries::Series115_Shinano:return "115_shinano";
        case TrainSeries::Series115_Nagano:return "115_nagano";
        case TrainSeries::Series115_Shonan:return "115_shonan";
        case TrainSeries::SeriesSR1:return "sr1";
        case TrainSeries::SeriesET127:return "et127";
        case TrainSeries::Series189:return "189";
        case TrainSeries::Series113_Shonan:return "113_shonan";
        case TrainSeries::Series185:return "185";
        case TrainSeries::SeriesE257_2000:return "e257_2000";
        case TrainSeries::Series211_3000:return "211_3000";
        case TrainSeries::Series215:return "215";
        case TrainSeries::Series311:return "311";
        case TrainSeries::Series313_5000:return "313_5000";
        case TrainSeries::Series113_Kansai:return "113_kansai";
        case TrainSeries::Series207:return "207";
        case TrainSeries::Series221:return "221";
        case TrainSeries::Series223_2000:return "223_2000";
        case TrainSeries::Series225_0:return "225_0";
        case TrainSeries::Series321:return "321";
        case TrainSeries::SeriesE231_1000:return "e231_1000";
        case TrainSeries::SeriesE233_3000:return "e233_3000";
        case TrainSeries::SeriesE131_500:return "e131_500";
        case TrainSeries::SeriesE131_1000:return "e131_1000";
        case TrainSeries::Series373:return "373";
        case TrainSeries::Series383:return "383";
        case TrainSeries::SeriesHC85:return "hc85";
        case TrainSeries::SeriesHOT7000:return "hot7000";
        case TrainSeries::Series285:return "285";
        case TrainSeries::SeriesKiHa11_300:return "kiha11_300";
        case TrainSeries::SeriesE231_1000_Ten:return "e231_1000_ten";
        case TrainSeries::SeriesE233_3000_Ten:return "e233_3000_ten";
        case TrainSeries::Series209_Keihin:return "209_keihin";
        case TrainSeries::Series209_500_Keihin:return "209_500_keihin";
        case TrainSeries::Series209_500:return "209_500";
        case TrainSeries::Series205_Yamanote:return "205_yamanote";
        case TrainSeries::SeriesE231_500:return "e231_500";
        case TrainSeries::SeriesE235_0:return "e235_0";
        case TrainSeries::Series201:return "201";
        case TrainSeries::SeriesE233_0:return "e233_0";
        case TrainSeries::SeriesE233_0_Four:return "e233_0_four";
        case TrainSeries::SeriesE257_0:return "e257_0";
        case TrainSeries::SeriesE353:return "e353";
        case TrainSeries::SeriesE231_0:return "e231_0";
        case TrainSeries::SeriesE231_900:return "e231_900";
        case TrainSeries::SeriesE235_Sobu:return "e235_sobu";
        case TrainSeries::SeriesE231_800:return "e231_800";
        case TrainSeries::Metro05:return "metro05";
        case TrainSeries::Metro07:return "metro07";
        case TrainSeries::Metro15000:return "metro15000";
        case TrainSeries::Toyo2000:return "toyo2000";
        case TrainSeries::Series103_Tsurumi:return "103_tsurumi";
        case TrainSeries::Series205_1100:return "205_1100";
        case TrainSeries::Series101_Nambu:return "101_nambu";
        case TrainSeries::Series205_1000:return "205_1000";
        case TrainSeries::SeriesE127_0:return "e127_0";
        case TrainSeries::SeriesE131_200:return "e131_200";
        case TrainSeries::Series211_Nagano:return "211_nagano";
        case TrainSeries::Series183:return "183";
        case TrainSeries::Series251:return "251";
        case TrainSeries::SeriesE257_2500:return "e257_2500";
        case TrainSeries::Odakyu4000:return "odakyu4000";
        case TrainSeries::Odakyu3000:return "odakyu3000";
        case TrainSeries::Metro16000:return "metro16000";
        case TrainSeries::SeriesE233_2000:return "e233_2000";
        case TrainSeries::SeriesE231_Joban:return "e231_joban";
        case TrainSeries::Odakyu60000:return "odakyu60000";
        case TrainSeries::Tokyu5050_Renewal:return "tokyu5050_renewal";
        case TrainSeries::Tokyu5050:return "tokyu5050";
        case TrainSeries::Metro10000:return "metro10000";
        case TrainSeries::Metro17000:return "metro17000";
        case TrainSeries::Metro17000_8:return "metro17000_8";
        case TrainSeries::Seibu6000:return "seibu6000";
        case TrainSeries::Seibu40000:return "seibu40000";
        case TrainSeries::Tobu9000:return "tobu9000";
        case TrainSeries::Tobu50070:return "tobu50070";
        case TrainSeries::Count:break;
		case TrainSeries::SeriesE233_7000:return "e233_7000";
        case TrainSeries::Sotetsu12000:return "sotetsu12000";
        case TrainSeries::Tokyu3020:return "tokyu3020";
        case TrainSeries::Tokyu5050_4000:return "tokyu5050_4000";
        case TrainSeries::Tokyu3000:return "tokyu3000";
        case TrainSeries::Tokyu3000Renewal:return "tokyu3000renewal";
        case TrainSeries::Tokyu5080:return "tokyu5080";
        case TrainSeries::Series521:return "hp521";
        case TrainSeries::Sotetsu20000:return "sotetsu20000";
        case TrainSeries::Series113: return "113";
		case TrainSeries::SeriesE217: return "e217";
		case TrainSeries::SeriesE235_1000: return "e235_1000";
	}
	return "unknown";
}

// Keiyo E233-5000 has both fixed ten-car sets and six/four-car units.
// A fixed ten cannot acquire the four-car trailer.
static bool keiyoPart(const Unit& u) {
	return u.series == TrainSeries::SeriesE233_5000 &&
	       ((u.role == UnitRole::Main && u.carIds.size() == 6) ||
	        (u.role == UnitRole::Addon && u.carIds.size() == 4));
}

static bool validUnit(const Unit& u) {
	const size_t fixed = fixedCars(u.series);
	if (fixed) return keiyoPart(u) || (u.role == UnitRole::Main && u.carIds.size() == fixed);
	return u.role == UnitRole::Main ? u.carIds.size() == 11 : u.carIds.size() == 4;
}

bool isUnitMixAllowed(TrainSeries a, TrainSeries b, bool fictionalMix) {
	if (a == b) return true;
	if (!fictionalMix) return false;
	bool pair113AndE217 =
		(a == TrainSeries::Series113 && b == TrainSeries::SeriesE217) ||
		(a == TrainSeries::SeriesE217 && b == TrainSeries::Series113);
	return pair113AndE217;
}

bool composeFormation(
	const Formation& formation,
	const std::vector<Unit>& units,
	const std::vector<CarSpec>& carSpecs,
	bool fictionalMix,
	uint32_t generation,
	ResolvedFormation& outResolved,
	std::vector<Diagnostic>& outDiagnostics) {

	std::map<std::string, const Unit*> unitMap;
	for (const auto& u : units) unitMap[u.id] = &u;
	std::map<std::string, const CarSpec*> specMap;
	for (const auto& c : carSpecs) specMap[c.id] = &c;

	if (formation.units.empty() || formation.units.size() > 2) {
		addError(outDiagnostics, "formation_size", "formation." + formation.id, "formation must have one fixed formation or main and addon units");
		return false;
	}

	// Shonan of the evening and morning peaks: five cars coupled ahead of nine.
	const auto seriesAt=[&](size_t i){const auto it=unitMap.find(formation.units[i].unitId);return it==unitMap.end()?TrainSeries::Count:it->second->series;};
	const bool coupledShonan=formation.units.size()==2 && seriesAt(0)==TrainSeries::SeriesE257_2500 && seriesAt(1)==TrainSeries::SeriesE257_2000;
	std::vector<const Unit*> resolvedUnits;
	for (size_t ui = 0; ui < formation.units.size(); ++ui) {
		const auto& ref = formation.units[ui];
		auto it = unitMap.find(ref.unitId);
		if (it == unitMap.end()) {
			addError(outDiagnostics, "missing_unit", "formation." + formation.id, "missing unitId: " + ref.unitId);
			return false;
		}
		const Unit* u = it->second;
		if (!validUnit(*u) || (fixedCars(u->series) && formation.units.size()!=1 &&
		                     !coupledShonan && !keiyoPart(*u))) {
			addError(outDiagnostics, "unit_size", "unit." + u->id, "incorrect unit length or role for this stock");
			return false;
		}
		resolvedUnits.push_back(u);
	}

	if (resolvedUnits.size() == 2 && !coupledShonan) {
		bool validRoles =
			(resolvedUnits[0]->role == UnitRole::Main && resolvedUnits[1]->role == UnitRole::Addon) ||
			(resolvedUnits[0]->role == UnitRole::Addon && resolvedUnits[1]->role == UnitRole::Main);
		if (!validRoles) {
			addError(outDiagnostics, "formation_role", "formation." + formation.id, "2-unit formation requires one main and one addon");
			return false;
		}
		if (!isUnitMixAllowed(resolvedUnits[0]->series, resolvedUnits[1]->series, fictionalMix)) {
			addError(outDiagnostics, "incompatible_mix", "formation." + formation.id, "unit series mix is not permitted");
			return false;
		}
	}

	ResolvedFormation candidate;
	candidate.formationId = formation.id;
	candidate.generation = generation;
	candidate.totalLengthM = 0.0;
	candidate.totalMassKg = 0.0;

	for (size_t ui = 0; ui < formation.units.size(); ++ui) {
		const Unit* u = resolvedUnits[ui];
		bool rev = formation.units[ui].reverse;
		size_t n = u->carIds.size();
		for (size_t ci = 0; ci < n; ++ci) {
			size_t srcIdx = rev ? (n - 1 - ci) : ci;
			const std::string& carId = u->carIds[srcIdx];
			PhysicalCar pc;
			pc.physicalId = std::to_string(generation) + ":" + std::to_string(ui) + ":" + std::to_string(ci);
			pc.carSpecId = carId;
			pc.series = u->series;
			pc.reversed = rev;
			pc.unitRole = u->role;
			pc.unitCars = static_cast<int32_t>(n);
			pc.unitNumber = static_cast<int32_t>(n - srcIdx);
			if (!carSpecs.empty()) {
				auto sit = specMap.find(carId);
				if (sit == specMap.end()) {
					addError(outDiagnostics, "missing_car_spec", "unit." + u->id, "missing carSpec: " + carId);
					return false;
				}
				const CarSpec* cs = sit->second;
                if (fixedCars(u->series) && cs->series!=u->series) {
                    addError(outDiagnostics,"unit_series","unit."+u->id,"incorrect fixed formation stock");
                    return false;
                }
				if (!isFinitePositive(cs->lengthM) || !isFinitePositive(cs->massKg)) {
					addError(outDiagnostics, "invalid_car_spec", "carSpec." + cs->id, "car length and mass must be finite positive");
					return false;
				}
				pc.lengthM = cs->lengthM;
				pc.massKg = cs->massKg;
			} else {
				// Fixture-only fallback defaults when CarSpecs are omitted
				pc.lengthM = 20.0;
				pc.massKg = 35000.0;
			}
			candidate.totalLengthM += pc.lengthM;
			candidate.totalMassKg += pc.massKg;
			candidate.cars.push_back(std::move(pc));
		}
	}

	size_t totalCars = candidate.cars.size();
	const bool single = totalCars == 1 && fixedCars(candidate.cars.front().series) == 1;
	if ((totalCars < 2 && !single) || (totalCars > 11 && totalCars != 15 && !(coupledShonan && totalCars == 14))) {
		addError(outDiagnostics, "formation_size", "formation." + formation.id, "total cars must be 2 to 11, 14 or 15");
		return false;
	}

	outResolved = std::move(candidate);
	return true;
}

bool detachUnit(Formation& formation, const ServiceEvent& event) {
	if (formation.units.size()!=2 || event.kind!=EventKind::Detach) return false;
	const bool first=formation.units[0].unitId==event.detachUnitId;
	const bool last=formation.units[1].unitId==event.detachUnitId;
	if (first==last) return false;
	formation.units.erase(formation.units.begin()+(first ? 0 : 1));
	formation.id+="_detached_"+event.id;
	return true;
}

ValidationResult validateManifestGraph(const std::vector<Manifest>& manifests) {
	ValidationResult res;
	std::map<std::string, const Manifest*> byId;
	for (const auto& m : manifests) {
		if (!isValidId(m.packId)) {
			addError(res.diagnostics, "invalid_id", "manifest." + m.packId, "invalid packId");
			continue;
		}
		if (byId.count(m.packId)) {
			addError(res.diagnostics, "duplicate_pack", "manifest." + m.packId, "duplicate packId");
			continue;
		}
		int maj = 0, min = 0;
		if (!parseAndCheckSchemaVersion(m.schemaVersion, maj, min)) {
			addError(res.diagnostics, "unsupported_version", "manifest." + m.packId, "unsupported schemaVersion: " + m.schemaVersion);
		}
		if (m.kind == PackKind::Local && m.packId.rfind("local", 0) != 0) {
			addError(res.diagnostics, "local_namespace", "manifest." + m.packId, "local pack must use local namespace prefix");
		}
		if (m.kind != PackKind::Local && m.packId.rfind("local", 0) == 0) {
			addError(res.diagnostics, "reserved_namespace", "manifest." + m.packId, "standard pack cannot use local namespace");
		}
		for (const auto& f : m.files) {
			if (f.relativePath.empty() || !isHexSha256(f.sha256)) {
				addError(res.diagnostics, "invalid_file_hash", "manifest." + m.packId, "invalid file entry or sha256: " + f.relativePath);
			}
		}
		byId[m.packId] = &m;
	}

	// Check missing dependencies & cycles via DFS
	std::map<std::string, int> state; // 0=unvisited, 1=visiting, 2=visited
	auto dfs = [&](auto& self, const std::string& id) -> void {
		state[id] = 1;
		const Manifest* m = byId[id];
		for (const auto& dep : m->requiresPacks) {
			if (byId.find(dep.packId) == byId.end()) {
				addError(res.diagnostics, "missing_dependency", "manifest." + id, "missing required pack: " + dep.packId);
				continue;
			}
			int maj = 0, min = 0;
			if (!parseAndCheckSchemaVersion(dep.schemaVersion, maj, min)) {
				addError(res.diagnostics, "unsupported_dependency_version", "manifest." + id, "unsupported required version: " + dep.schemaVersion);
			}
			if (state[dep.packId] == 1) {
				addError(res.diagnostics, "dependency_cycle", "manifest." + id, "cyclic dependency involving: " + dep.packId);
			} else if (state[dep.packId] == 0) {
				self(self, dep.packId);
			}
		}
		state[id] = 2;
	};

	for (const auto& kv : byId) {
		if (state[kv.first] == 0) {
			dfs(dfs, kv.first);
		}
	}

	res.ok = res.diagnostics.empty();
	return res;
}

bool loadScenarioBundleFromJson(
	std::string_view jsonText,
	ScenarioBundle& outBundle,
	std::vector<Diagnostic>& outDiagnostics) {

	JsonParseResult parsed = parseJson(jsonText);
	if (!parsed.ok || !parsed.root.isObject()) {
		addError(outDiagnostics, "json_parse", "root", "JSON parse failed: " + parsed.error);
		return false;
	}
	const JsonValue& root = parsed.root;
	ScenarioBundle b;
	bool ok = true;

	ok &= getStringField(root, "schemaVersion", b.schemaVersion, true, outDiagnostics, "root");
	ok &= getBoolField(root, "fixtureOnly", b.fixtureOnly, false, outDiagnostics, "root");
	ok &= getBoolField(root, "fictionalMix", b.fictionalMix, false, outDiagnostics, "root");

	if (const JsonValue* mj = root.find("manifest")) {
		Manifest m;
		ok &= getStringField(*mj, "schemaVersion", m.schemaVersion, true, outDiagnostics, "manifest");
		ok &= getStringField(*mj, "packId", m.packId, true, outDiagnostics, "manifest");
		ok &= getIntField(*mj, "revision", m.revision, true, outDiagnostics, "manifest");
		std::string kindStr;
		ok &= getStringField(*mj, "kind", kindStr, true, outDiagnostics, "manifest");
		if (!parsePackKind(kindStr, m.kind)) {
			addError(outDiagnostics, "invalid_enum", "manifest.kind", "unknown pack kind: " + kindStr);
			ok = false;
		}
		if (const JsonValue* reqs = mj->find("requires")) {
			if (reqs->isArray()) {
				for (const auto& r : reqs->arrayVal) {
					PackDependency dep;
					ok &= getStringField(r, "packId", dep.packId, true, outDiagnostics, "manifest.requires");
					ok &= getStringField(r, "schemaVersion", dep.schemaVersion, true, outDiagnostics, "manifest.requires");
					m.requiresPacks.push_back(std::move(dep));
				}
			}
		}
		if (const JsonValue* files = mj->find("files")) {
			if (files->isArray()) {
				for (const auto& fe : files->arrayVal) {
					PackFileEntry pfe;
					ok &= getStringField(fe, "relativePath", pfe.relativePath, true, outDiagnostics, "manifest.files");
					ok &= getStringField(fe, "sha256", pfe.sha256, true, outDiagnostics, "manifest.files");
					m.files.push_back(std::move(pfe));
				}
			}
		}
		if (const JsonValue* rights = mj->find("rightsIds")) {
			if (rights->isArray()) {
				for (const auto& ri : rights->arrayVal) {
					if (ri.isString()) m.rightsIds.push_back(ri.stringVal);
				}
			}
		}
		b.manifest = std::move(m);
	}

	if (const JsonValue* nodesArr = root.find("nodes")) {
		if (!nodesArr->isArray()) {
			addError(outDiagnostics, "type_error", "nodes", "expected array");
			ok = false;
		} else {
			for (size_t i = 0; i < nodesArr->arrayVal.size(); ++i) {
				const JsonValue& nj = nodesArr->arrayVal[i];
				Node n;
				std::string np = "nodes[" + std::to_string(i) + "]";
				ok &= getStringField(nj, "id", n.id, true, outDiagnostics, np);
				ok &= getStringField(nj, "name", n.name, true, outDiagnostics, np);
				std::string kindStr = "station";
				ok &= getStringField(nj, "kind", kindStr, false, outDiagnostics, np);
				if (!parseNodeKind(kindStr, n.kind)) {
					addError(outDiagnostics, "invalid_enum", np + ".kind", "unknown node kind");
					ok = false;
				}
				b.nodes.push_back(std::move(n));
			}
		}
	}

	if (const JsonValue* edgesArr = root.find("edges")) {
		if (!edgesArr->isArray()) {
			addError(outDiagnostics, "type_error", "edges", "expected array");
			ok = false;
		} else {
			for (size_t i = 0; i < edgesArr->arrayVal.size(); ++i) {
				const JsonValue& ej = edgesArr->arrayVal[i];
				Edge e;
				std::string ep = "edges[" + std::to_string(i) + "]";
				ok &= getStringField(ej, "id", e.id, true, outDiagnostics, ep);
				ok &= getStringField(ej, "from", e.fromNodeId, true, outDiagnostics, ep);
				ok &= getStringField(ej, "to", e.toNodeId, true, outDiagnostics, ep);
				ok &= getNumberField(ej, "lengthM", e.lengthM, true, outDiagnostics, ep);
				ok &= getStringField(ej, "geometryId", e.geometryId, false, outDiagnostics, ep);
				if (const JsonValue* tids = ej.find("tileIds")) {
					if (tids->isArray()) {
						for (const auto& t : tids->arrayVal) if (t.isString()) e.tileIds.push_back(t.stringVal);
					}
				}
				if (const JsonValue* oids = ej.find("operatorIds")) {
					if (oids->isArray()) {
						for (const auto& o : oids->arrayVal) if (o.isString()) e.operatorIds.push_back(o.stringVal);
					}
				}
				b.edges.push_back(std::move(e));
			}
		}
	}

	if (const JsonValue* tilesArr = root.find("tiles")) {
		if (tilesArr->isArray()) {
			for (size_t i = 0; i < tilesArr->arrayVal.size(); ++i) {
				const JsonValue& tj = tilesArr->arrayVal[i];
				TileRange tr;
				std::string tp = "tiles[" + std::to_string(i) + "]";
				ok &= getStringField(tj, "id", tr.id, true, outDiagnostics, tp);
				ok &= getNumberField(tj, "startM", tr.startM, true, outDiagnostics, tp);
				ok &= getNumberField(tj, "endM", tr.endM, true, outDiagnostics, tp);
				ok &= getStringField(tj, "assetId", tr.assetId, false, outDiagnostics, tp);
				b.tiles.push_back(std::move(tr));
			}
		}
	}

	if (const JsonValue* pathObj = root.find("path")) {
		Path p;
		ok &= parsePathObj(*pathObj, p, outDiagnostics, "path");
		b.paths.push_back(std::move(p));
	}
	if (const JsonValue* pathsArr = root.find("paths")) {
		if (pathsArr->isArray()) {
			for (size_t i = 0; i < pathsArr->arrayVal.size(); ++i) {
				Path p;
				ok &= parsePathObj(pathsArr->arrayVal[i], p, outDiagnostics, "paths[" + std::to_string(i) + "]");
				b.paths.push_back(std::move(p));
			}
		}
	}

	if (const JsonValue* curvesArr = root.find("curves")) {
		if (curvesArr->isArray()) {
			for (size_t i = 0; i < curvesArr->arrayVal.size(); ++i) {
				const JsonValue& cj = curvesArr->arrayVal[i];
				ForceCurve fc;
				std::string cp = "curves[" + std::to_string(i) + "]";
				ok &= getStringField(cj, "id", fc.id, true, outDiagnostics, cp);
				if (const JsonValue* sarr = cj.find("samples")) {
					if (sarr->isArray()) {
						for (const auto& sj : sarr->arrayVal) {
							CurveSample cs;
							ok &= getNumberField(sj, "speedMps", cs.speedMps, true, outDiagnostics, cp);
							ok &= getNumberField(sj, "forceN", cs.forceN, true, outDiagnostics, cp);
							fc.samples.push_back(cs);
						}
					}
				}
				b.curves.push_back(std::move(fc));
			}
		}
	}

	if (const JsonValue* carsArr = root.find("carSpecs")) {
		if (carsArr->isArray()) {
			for (size_t i = 0; i < carsArr->arrayVal.size(); ++i) {
				const JsonValue& cj = carsArr->arrayVal[i];
				CarSpec cs;
				std::string cp = "carSpecs[" + std::to_string(i) + "]";
				ok &= getStringField(cj, "id", cs.id, true, outDiagnostics, cp);
				std::string seriesStr;
				ok &= getStringField(cj, "series", seriesStr, true, outDiagnostics, cp);
				if (!parseTrainSeries(seriesStr, cs.series)) {
					addError(outDiagnostics, "invalid_enum", cp + ".series", "unknown series: " + seriesStr);
					ok = false;
				}
				ok &= getNumberField(cj, "lengthM", cs.lengthM, true, outDiagnostics, cp);
				ok &= getNumberField(cj, "massKg", cs.massKg, true, outDiagnostics, cp);
				ok &= getStringField(cj, "driveCurveId", cs.driveCurveId, false, outDiagnostics, cp);
				ok &= getStringField(cj, "brakeCurveId", cs.brakeCurveId, false, outDiagnostics, cp);
				ok &= getStringField(cj, "dragCurveId", cs.dragCurveId, false, outDiagnostics, cp);
				ok &= getStringField(cj, "modelId", cs.modelId, false, outDiagnostics, cp);
				if (const JsonValue* dgs = cj.find("doorGroups")) {
					if (dgs->isArray()) {
						for (const auto& d : dgs->arrayVal) if (d.isString()) cs.doorGroups.push_back(d.stringVal);
					}
				}
				b.carSpecs.push_back(std::move(cs));
			}
		}
	}

	if (const JsonValue* unitsArr = root.find("units")) {
		if (unitsArr->isArray()) {
			for (size_t i = 0; i < unitsArr->arrayVal.size(); ++i) {
				const JsonValue& uj = unitsArr->arrayVal[i];
				Unit u;
				std::string up = "units[" + std::to_string(i) + "]";
				ok &= getStringField(uj, "id", u.id, true, outDiagnostics, up);
				std::string seriesStr, roleStr;
				ok &= getStringField(uj, "series", seriesStr, true, outDiagnostics, up);
				ok &= getStringField(uj, "role", roleStr, true, outDiagnostics, up);
				if (!parseTrainSeries(seriesStr, u.series)) {
					addError(outDiagnostics, "invalid_enum", up + ".series", "unknown series: " + seriesStr);
					ok = false;
				}
				if (!parseUnitRole(roleStr, u.role)) {
					addError(outDiagnostics, "invalid_enum", up + ".role", "unknown role: " + roleStr);
					ok = false;
				}
				if (const JsonValue* cids = uj.find("carIds")) {
					if (cids->isArray()) {
						for (const auto& c : cids->arrayVal) if (c.isString()) u.carIds.push_back(c.stringVal);
					}
				}
				b.units.push_back(std::move(u));
			}
		}
	}

	if (const JsonValue* formObj = root.find("formation")) {
		Formation f;
		ok &= parseFormationObj(*formObj, f, outDiagnostics, "formation");
		b.formations.push_back(std::move(f));
	}
	if (const JsonValue* formsArr = root.find("formations")) {
		if (formsArr->isArray()) {
			for (size_t i = 0; i < formsArr->arrayVal.size(); ++i) {
				Formation f;
				ok &= parseFormationObj(formsArr->arrayVal[i], f, outDiagnostics, "formations[" + std::to_string(i) + "]");
				b.formations.push_back(std::move(f));
			}
		}
	}

	if (const JsonValue* svcObj = root.find("service")) {
		Service s;
		ok &= parseServiceObj(*svcObj, s, outDiagnostics, "service");
		b.services.push_back(std::move(s));
	}
	if (const JsonValue* svcsArr = root.find("services")) {
		if (svcsArr->isArray()) {
			for (size_t i = 0; i < svcsArr->arrayVal.size(); ++i) {
				Service s;
				ok &= parseServiceObj(svcsArr->arrayVal[i], s, outDiagnostics, "services[" + std::to_string(i) + "]");
				b.services.push_back(std::move(s));
			}
		}
	}

	if (const JsonValue* hudArr = root.find("hudCases")) {
		if (hudArr->isArray()) {
			for (size_t i = 0; i < hudArr->arrayVal.size(); ++i) {
				const JsonValue& hj = hudArr->arrayVal[i];
				HudCase hc;
				std::string hp = "hudCases[" + std::to_string(i) + "]";
				ok &= getNumberField(hj, "pathM", hc.pathM, true, outDiagnostics, hp);
				ok &= getIntField(hj, "callIndex", hc.callIndex, true, outDiagnostics, hp);
				if (const JsonValue* nxt = hj.find("next")) {
					if (nxt->isString()) hc.nextName = nxt->stringVal;
					else if (!nxt->isNull()) {
						addError(outDiagnostics, "type_error", hp + ".next", "expected string or null");
						ok = false;
					}
				}
				ok &= getNumberField(hj, "legRatio", hc.legRatio, true, outDiagnostics, hp);
				ok &= getNumberField(hj, "routeRatio", hc.routeRatio, true, outDiagnostics, hp);
				ok &= getBoolField(hj, "preview", hc.preview, true, outDiagnostics, hp);
				b.hudCases.push_back(std::move(hc));
			}
		}
	}

	outBundle = std::move(b);
	return ok;
}

ValidationResult validateScenarioBundle(const ScenarioBundle& bundle) {
	ValidationResult res;

	// 1. Schema version
	int maj = 0, min = 0;
	if (!parseAndCheckSchemaVersion(bundle.schemaVersion, maj, min)) {
		addError(res.diagnostics, "version", "schemaVersion", "unsupported schemaVersion: " + bundle.schemaVersion);
	}

	// 2. Optional Manifest
	if (bundle.manifest.has_value()) {
		auto mres = validateManifestGraph({*bundle.manifest});
		for (auto& d : mres.diagnostics) res.diagnostics.push_back(std::move(d));
	}

	// 3. Nodes
	std::map<std::string, const Node*> nodeMap;
	for (const auto& n : bundle.nodes) {
		if (!isValidId(n.id)) {
			addError(res.diagnostics, "invalid_id", "nodes." + n.id, "invalid node id");
		}
		if (nodeMap.count(n.id)) {
			addError(res.diagnostics, "duplicate", "nodes." + n.id, "duplicate node id: " + n.id);
		} else {
			nodeMap[n.id] = &n;
		}
	}

	// 4. Tiles
	std::map<std::string, const TileRange*> tileMap;
	for (const auto& t : bundle.tiles) {
		if (!isValidId(t.id)) {
			addError(res.diagnostics, "invalid_id", "tiles." + t.id, "invalid tile id");
		}
		if (tileMap.count(t.id)) {
			addError(res.diagnostics, "duplicate", "tiles." + t.id, "duplicate tile id: " + t.id);
		} else {
			tileMap[t.id] = &t;
		}
		if (!isFiniteNonNegative(t.startM) || !isFinitePositive(t.endM) || t.endM <= t.startM) {
			addError(res.diagnostics, "tile_range", "tiles." + t.id, "tile range must satisfy 0 <= startM < endM");
		}
	}

	// 5. Edges
	std::map<std::string, const Edge*> edgeMap;
	for (const auto& e : bundle.edges) {
		if (!isValidId(e.id)) {
			addError(res.diagnostics, "invalid_id", "edges." + e.id, "invalid edge id");
		}
		if (edgeMap.count(e.id)) {
			addError(res.diagnostics, "duplicate", "edges." + e.id, "duplicate edge id: " + e.id);
		} else {
			edgeMap[e.id] = &e;
		}
		if (!isFinitePositive(e.lengthM)) {
			addError(res.diagnostics, "length", "edges." + e.id, "edge lengthM must be finite positive");
		}
		if (nodeMap.find(e.fromNodeId) == nodeMap.end()) {
			addError(res.diagnostics, "missing", "edges." + e.id, "unknown from node: " + e.fromNodeId);
		}
		if (nodeMap.find(e.toNodeId) == nodeMap.end()) {
			addError(res.diagnostics, "missing", "edges." + e.id, "unknown to node: " + e.toNodeId);
		}
		// If tileIds are specified, verify contiguous non-overlapping coverage [0, lengthM]
		if (!e.tileIds.empty()) {
			double cursor = 0.0;
			for (const auto& tid : e.tileIds) {
				auto tit = tileMap.find(tid);
				if (tit == tileMap.end()) {
					addError(res.diagnostics, "missing_tile", "edges." + e.id, "unknown tileId: " + tid);
					break;
				}
				const TileRange* tr = tit->second;
				if (std::abs(tr->startM - cursor) > 1e-6) {
					addError(res.diagnostics, "tile_gap_or_overlap", "edges." + e.id, "tile " + tid + " does not align with cursor");
				}
				cursor = tr->endM;
			}
			if (std::abs(cursor - e.lengthM) > 1e-6) {
				addError(res.diagnostics, "tile_coverage", "edges." + e.id, "tiles do not cover edge lengthM");
			}
		}
	}

	// 6. Paths & cumulative distance table
	std::map<std::string, ResolvedPath> pathMap;
	for (const auto& p : bundle.paths) {
		if (!isValidId(p.id)) {
			addError(res.diagnostics, "invalid_id", "paths." + p.id, "invalid path id");
		}
		if (pathMap.count(p.id)) {
			addError(res.diagnostics, "duplicate", "paths." + p.id, "duplicate path id: " + p.id);
			continue;
		}
		if (p.edgeIds.empty()) {
			addError(res.diagnostics, "empty_path", "paths." + p.id, "path must contain at least one edge");
			continue;
		}
		ResolvedPath rp;
		rp.id = p.id;
		rp.edgeIds = p.edgeIds;
		rp.cumulativeM.push_back(0.0);
		bool pathOk = true;
		for (size_t i = 0; i < p.edgeIds.size(); ++i) {
			auto eit = edgeMap.find(p.edgeIds[i]);
			if (eit == edgeMap.end()) {
				addError(res.diagnostics, "missing", "paths." + p.id, "missing edgeId: " + p.edgeIds[i]);
				pathOk = false;
				break;
			}
			const Edge* e = eit->second;
			if (i == 0) {
				rp.vertexNodeIds.push_back(e->fromNodeId);
			} else if (rp.vertexNodeIds.back() != e->fromNodeId) {
				addError(res.diagnostics, "gap", "paths." + p.id, "disconnected edge " + e->id);
				pathOk = false;
				break;
			}
			rp.vertexNodeIds.push_back(e->toNodeId);
			rp.cumulativeM.push_back(rp.cumulativeM.back() + e->lengthM);
		}
		if (pathOk) {
			rp.totalLengthM = rp.cumulativeM.back();
			res.resolvedPaths.push_back(rp);
			pathMap[p.id] = std::move(rp);
		}
	}

	// 7. Curves, CarSpecs, Units, Formations
	std::map<std::string, const ForceCurve*> curveMap;
	for (const auto& fc : bundle.curves) {
		if (!isValidId(fc.id)) addError(res.diagnostics, "invalid_id", "curves." + fc.id, "invalid curve id");
		if (curveMap.count(fc.id)) addError(res.diagnostics, "duplicate", "curves." + fc.id, "duplicate curve id");
		else curveMap[fc.id] = &fc;
		if (fc.samples.empty()) {
			addError(res.diagnostics, "empty_curve", "curves." + fc.id, "curve must have samples");
		}
		for (size_t i = 0; i < fc.samples.size(); ++i) {
			if (!isFiniteNonNegative(fc.samples[i].speedMps) || !std::isfinite(fc.samples[i].forceN)) {
				addError(res.diagnostics, "invalid_curve", "curves." + fc.id, "non-finite curve sample");
			}
			if (i > 0 && fc.samples[i].speedMps <= fc.samples[i - 1].speedMps) {
				addError(res.diagnostics, "curve_order", "curves." + fc.id, "curve samples must be strictly ascending in speedMps");
			}
		}
	}

	std::map<std::string, const CarSpec*> carSpecMap;
	for (const auto& cs : bundle.carSpecs) {
		if (!isValidId(cs.id)) addError(res.diagnostics, "invalid_id", "carSpecs." + cs.id, "invalid carSpec id");
		if (carSpecMap.count(cs.id)) addError(res.diagnostics, "duplicate", "carSpecs." + cs.id, "duplicate carSpec id");
		else carSpecMap[cs.id] = &cs;
		if (!isFinitePositive(cs.lengthM) || !isFinitePositive(cs.massKg)) {
			addError(res.diagnostics, "invalid_car_spec", "carSpecs." + cs.id, "lengthM and massKg must be finite positive");
		}
		if (!cs.driveCurveId.empty() && !curveMap.count(cs.driveCurveId)) {
			addError(res.diagnostics, "missing", "carSpecs." + cs.id, "missing driveCurveId: " + cs.driveCurveId);
		}
		if (!cs.brakeCurveId.empty() && !curveMap.count(cs.brakeCurveId)) {
			addError(res.diagnostics, "missing", "carSpecs." + cs.id, "missing brakeCurveId: " + cs.brakeCurveId);
		}
		if (!cs.dragCurveId.empty() && !curveMap.count(cs.dragCurveId)) {
			addError(res.diagnostics, "missing", "carSpecs." + cs.id, "missing dragCurveId: " + cs.dragCurveId);
		}
	}

	std::map<std::string, const Unit*> unitMap;
	for (const auto& u : bundle.units) {
		if (!isValidId(u.id)) addError(res.diagnostics, "invalid_id", "units." + u.id, "invalid unit id");
		if (unitMap.count(u.id)) addError(res.diagnostics, "duplicate", "units." + u.id, "duplicate unit id");
		else unitMap[u.id] = &u;
		if (!validUnit(u)) {
			addError(res.diagnostics, "size", "units." + u.id, "incorrect unit length or role for this stock");
		}
	}

	std::map<std::string, const Formation*> formationMap;
	std::map<std::string, ResolvedFormation> resolvedFormations;
	for (const auto& f : bundle.formations) {
		if (!isValidId(f.id)) addError(res.diagnostics, "invalid_id", "formations." + f.id, "invalid formation id");
		if (formationMap.count(f.id)) {
			addError(res.diagnostics, "duplicate", "formations." + f.id, "duplicate formation id");
			continue;
		}
		formationMap[f.id] = &f;
		ResolvedFormation rf;
		if (composeFormation(f, bundle.units, bundle.carSpecs, bundle.fictionalMix, 0, rf, res.diagnostics)) {
			resolvedFormations[f.id] = std::move(rf);
		}
	}

	// 8. Services
	std::set<std::string> serviceIds;
	for (const auto& s : bundle.services) {
		if (!isValidId(s.id)) addError(res.diagnostics, "invalid_id", "services." + s.id, "invalid service id");
		if (!serviceIds.insert(s.id).second) addError(res.diagnostics, "duplicate", "services." + s.id, "duplicate service id");

		auto pit = pathMap.find(s.pathId);
		if (pit == pathMap.end()) {
			addError(res.diagnostics, "missing", "services." + s.id, "unknown pathId: " + s.pathId);
			continue;
		}
		const ResolvedPath& rp = pit->second;

		auto fit = formationMap.find(s.formationId);
		if (fit == formationMap.end()) {
			addError(res.diagnostics, "missing", "services." + s.id, "unknown formationId: " + s.formationId);
			continue;
		}
		const Formation* baseForm = fit->second;

		// Calls validation: strictly ascending vertex, includes endpoints (0 and n), matches nodeId, monotonic clock
		int64_t maxVertex = static_cast<int64_t>(rp.vertexNodeIds.size()) - 1;
		if (s.calls.size() < 2) {
			addError(res.diagnostics, "stops", "services." + s.id, "service must have at least origin and destination calls");
		} else {
			// An express of the long lines may be taken over at a later station.
			const bool partway = s.serviceClass.rfind("mixed_trial_t", 0) == 0;
			if ((s.calls.front().vertex != 0 && !partway) || s.calls.back().vertex != maxVertex) {
				addError(res.diagnostics, "stops", "services." + s.id, "calls must include origin (vertex 0) and terminus (vertex n)");
			}
			int64_t prevVertex = -1;
			int64_t prevDepS = 0;
			for (size_t ci = 0; ci < s.calls.size(); ++ci) {
				const Call& c = s.calls[ci];
				if (c.vertex <= prevVertex || c.vertex > maxVertex) {
					addError(res.diagnostics, "stops", "services." + s.id, "call vertex must be strictly ascending within [0, n]");
				} else if (rp.vertexNodeIds[static_cast<size_t>(c.vertex)] != c.nodeId) {
					addError(res.diagnostics, "station", "services." + s.id, "call nodeId does not match path vertex");
				}
				if (c.arrS < 0 || c.depS < 0 || c.arrS > c.depS || (ci > 0 && c.arrS < prevDepS)) {
					addError(res.diagnostics, "clock", "services." + s.id, "call timestamps must be non-negative and monotonic");
				}
				prevVertex = c.vertex;
				prevDepS = c.depS;
			}
		}

		// SpeedBands: positive length, non-overlapping, valid noticeM
		std::vector<SpeedBand> sortedBands = s.speedBands;
		std::sort(sortedBands.begin(), sortedBands.end(), [](const SpeedBand& a, const SpeedBand& b) {
			return a.startM < b.startM;
		});
		for (size_t bi = 0; bi < sortedBands.size(); ++bi) {
			const auto& sb = sortedBands[bi];
			if (!isFiniteNonNegative(sb.startM) || !isFinitePositive(sb.endM) || sb.endM <= sb.startM || !isFiniteNonNegative(sb.limitMps)) {
				addError(res.diagnostics, "speed_band", "services." + s.id, "invalid speedBand range or limitMps");
			}
			if (bi > 0 && sb.startM < sortedBands[bi - 1].endM - 1e-9) {
				addError(res.diagnostics, "speed_band_overlap", "services." + s.id, "overlapping speedBands");
			}
			if (sb.noticeM.has_value()) {
				if (!isFiniteNonNegative(*sb.noticeM) || *sb.noticeM >= sb.startM) {
					addError(res.diagnostics, "speed_band_notice", "services." + s.id, "noticeM must satisfy 0 <= noticeM < startM");
				}
			}
		}

		// Events
		std::set<std::string> eventIds;
		std::set<int64_t> formationCalls;
		Formation working = *baseForm;
		auto timeline = s.events;
		std::stable_sort(timeline.begin(), timeline.end(), [](const ServiceEvent& a, const ServiceEvent& b) {
			return a.callIndex == b.callIndex ? a.trigger < b.trigger : a.callIndex < b.callIndex;
		});
		ResolvedFormation active = resolvedFormations[s.formationId];
		for (const auto& ev : timeline) {
			if (!isValidId(ev.id)) addError(res.diagnostics, "invalid_id", "services." + s.id + ".events." + ev.id, "invalid event id");
			if (!eventIds.insert(ev.id).second) addError(res.diagnostics, "duplicate", "services." + s.id + ".events." + ev.id, "duplicate event id");
			if (ev.callIndex < 0 || static_cast<size_t>(ev.callIndex) >= s.calls.size()) {
				addError(res.diagnostics, "event_call", "services." + s.id + ".events." + ev.id, "event callIndex out of range");
				continue;
			}
			if (ev.waitTicks<0 || (ev.waitTicks && (ev.kind==EventKind::AutoCut ||
			    ev.callIndex==0 || size_t(ev.callIndex)+1>=s.calls.size()))) {
				addError(res.diagnostics,"invalid_wait","services."+s.id,"formation wait requires an intermediate stop");
				continue;
			}
			if (ev.kind!=EventKind::AutoCut && !formationCalls.insert(ev.callIndex).second) {
				addError(res.diagnostics,"formation_conflict","services."+s.id,"only one formation change per stop");
				continue;
			}
			if (ev.kind == EventKind::Detach) {
				Formation candidate = working;
				if (ev.trigger!=EventTrigger::Stopped || ev.callIndex==0 ||
				    static_cast<size_t>(ev.callIndex)+1>=s.calls.size() || !detachUnit(candidate,ev)) {
					addError(res.diagnostics,"detach_invalid","services."+s.id,"invalid detachment at intermediate stop");
					continue;
				}
				if (composeFormation(candidate,bundle.units,bundle.carSpecs,bundle.fictionalMix,
					active.generation+1,active,res.diagnostics)) working=std::move(candidate);
			} else if (ev.kind == EventKind::AutoCut) {
				if (!active.cars.empty()) {
					if (ev.autoCut.carIndex < 0 || static_cast<size_t>(ev.autoCut.carIndex) >= active.cars.size()) {
						addError(res.diagnostics, "autocut_car", "services." + s.id + ".events." + ev.id, "AutoCut carIndex out of range");
					} else if (!bundle.carSpecs.empty()) {
						const auto& carSpecId = active.cars[static_cast<size_t>(ev.autoCut.carIndex)].carSpecId;
						auto csit = carSpecMap.find(carSpecId);
						if (csit != carSpecMap.end()) {
							const auto& dgs = csit->second->doorGroups;
							if (std::find(dgs.begin(), dgs.end(), ev.autoCut.doorGroup) == dgs.end()) {
								addError(res.diagnostics, "autocut_door", "services." + s.id + ".events." + ev.id, "AutoCut doorGroup not found on car");
							}
						}
					}
				}
			} else if (ev.kind == EventKind::RhythmJoin) {
				if (ev.trigger != EventTrigger::Stopped) {
					addError(res.diagnostics, "join_trigger", "services." + s.id + ".events." + ev.id, "RhythmJoin must trigger on stopped");
				}
				if (ev.rhythmJoin.targetTick < 0 || ev.rhythmJoin.halfWindowTicks < 0) {
					addError(res.diagnostics, "join_window", "services." + s.id + ".events." + ev.id, "RhythmJoin tick window must be non-negative");
				}
				// Pre-validate candidate joined formation
				Formation candidateForm = ev.joined(working);
				if (composeFormation(candidateForm, bundle.units, bundle.carSpecs, bundle.fictionalMix,
					active.generation + 1, active, res.diagnostics)) working = std::move(candidateForm);
			}
		}
	}

	res.ok = res.diagnostics.empty();
	return res;
}

} // namespace ot::data
