#include "gdextension_interface.h"

#include "Data/OTDataValidator.h"
#include "Sim/OTHudModel.h"
#include "Sim/OTSimulation.h"
#include "OTBveImporter.h"

#include <cmath>
#include <cstring>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Godot 4.8 GDExtension function pointers
struct GodotApi {
	GDExtensionInterfaceGetProcAddress get_proc = nullptr;
	GDExtensionClassLibraryPtr library = nullptr;

	GDExtensionInterfaceClassdbRegisterExtensionClass6 classdb_register_extension_class6 = nullptr;
	GDExtensionInterfaceClassdbRegisterExtensionClassMethod classdb_register_extension_class_method = nullptr;
	GDExtensionInterfaceClassdbUnregisterExtensionClass classdb_unregister_extension_class = nullptr;
	GDExtensionInterfaceClassdbConstructObject2 classdb_construct_object2 = nullptr;
	GDExtensionInterfaceObjectSetInstance object_set_instance = nullptr;
	GDExtensionInterfaceObjectDestroy object_destroy = nullptr;

	GDExtensionInterfaceStringNameNewWithUtf8Chars string_name_new_with_utf8_chars = nullptr;
	GDExtensionInterfaceStringNewWithUtf8CharsAndLen2 string_new_with_utf8_chars_and_len2 = nullptr;
	GDExtensionInterfaceStringToUtf8Chars string_to_utf8_chars = nullptr;

	GDExtensionInterfaceGetVariantFromTypeConstructor get_variant_from_type = nullptr;
	GDExtensionInterfaceGetVariantToTypeConstructor get_variant_to_type = nullptr;
	GDExtensionInterfaceVariantGetPtrDestructor variant_get_ptr_destructor = nullptr;

	GDExtensionVariantFromTypeConstructorFunc from_bool = nullptr;
	GDExtensionVariantFromTypeConstructorFunc from_int = nullptr;
	GDExtensionVariantFromTypeConstructorFunc from_float = nullptr;
	GDExtensionVariantFromTypeConstructorFunc from_string = nullptr;

	GDExtensionTypeFromVariantConstructorFunc to_bool = nullptr;
	GDExtensionTypeFromVariantConstructorFunc to_int = nullptr;
	GDExtensionTypeFromVariantConstructorFunc to_float = nullptr;
	GDExtensionTypeFromVariantConstructorFunc to_string = nullptr;

	GDExtensionPtrDestructor destroy_string = nullptr;
	GDExtensionPtrDestructor destroy_string_name = nullptr;
};

GodotApi g_api;

// Opaque fixed-size buffers large enough for Godot String / StringName on 64-bit
struct GdStringName {
	alignas(8) uint8_t data[16] = {};
	explicit GdStringName(const char* s) {
		g_api.string_name_new_with_utf8_chars(data, s);
	}
	~GdStringName() {
		if (g_api.destroy_string_name) g_api.destroy_string_name(data);
	}
	GdStringName(const GdStringName&) = delete;
	GdStringName& operator=(const GdStringName&) = delete;
};

struct GdString {
	alignas(8) uint8_t data[16] = {};
	GdString() = default;
	explicit GdString(const std::string& s) {
		g_api.string_new_with_utf8_chars_and_len2(data, s.c_str(), static_cast<GDExtensionInt>(s.size()));
	}
	~GdString() {
		if (g_api.destroy_string) g_api.destroy_string(data);
	}
	GdString(const GdString&) = delete;
	GdString& operator=(const GdString&) = delete;
};

std::string variantToStdString(GDExtensionConstVariantPtr v) {
	GdString gs;
	g_api.to_string(gs.data, const_cast<GDExtensionVariantPtr>(v));
	GDExtensionInt len = g_api.string_to_utf8_chars(gs.data, nullptr, 0);
	if (len <= 0) return {};
	std::string out(static_cast<size_t>(len), '\0');
	g_api.string_to_utf8_chars(gs.data, out.data(), len);
	return out;
}

bool variantToBool(GDExtensionConstVariantPtr v) {
	GDExtensionBool b = 0;
	g_api.to_bool(&b, const_cast<GDExtensionVariantPtr>(v));
	return b != 0;
}

double variantToDouble(GDExtensionConstVariantPtr v) {
	double d = 0.0;
	g_api.to_float(&d, const_cast<GDExtensionVariantPtr>(v));
	return d;
}

void returnBool(GDExtensionVariantPtr r_return, bool val) {
	GDExtensionBool b = val ? 1 : 0;
	g_api.from_bool(r_return, &b);
}

void returnInt(GDExtensionVariantPtr r_return, int64_t val) {
	GDExtensionInt i = static_cast<GDExtensionInt>(val);
	g_api.from_int(r_return, &i);
}

void returnString(GDExtensionVariantPtr r_return, const std::string& s) {
	GdString gs(s);
	g_api.from_string(r_return, gs.data);
}

std::string jsonEscape(const std::string& s) {
	std::string out;
	out.reserve(s.size() + 8);
	for (char c : s) {
		switch (c) {
			case '"': out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n"; break;
			case '\r': out += "\\r"; break;
			case '\t': out += "\\t"; break;
			default: out.push_back(c); break;
		}
	}
	return out;
}

const char* phaseToStr(ot::sim::RunPhase p) {
	switch (p) {
		case ot::sim::RunPhase::Ready: return "Ready";
		case ot::sim::RunPhase::Running: return "Running";
		case ot::sim::RunPhase::Stopped: return "Stopped";
		case ot::sim::RunPhase::Joining: return "Joining";
		case ot::sim::RunPhase::Completed: return "Completed";
		case ot::sim::RunPhase::Failed: return "Failed";
		case ot::sim::RunPhase::Paused: return "Paused";
	}
	return "Unknown";
}

// ============================================================================
// OTSimBridge instance backed by OTCore & OTBve
// ============================================================================
struct OTSimBridgeInstance {
	ot::data::ScenarioBundle bundle;
	ot::sim::Simulation sim;
	bool initialized = false;
	std::string lastError;
};

GDExtensionObjectPtr ot_create_instance(void* /*p_class_userdata*/, GDExtensionBool /*p_notify_postinitialize*/) {
	GdStringName parentName("RefCounted");
	GDExtensionObjectPtr obj = g_api.classdb_construct_object2(parentName.data);
	auto* inst = new OTSimBridgeInstance();
	GdStringName className("OTSimBridge");
	g_api.object_set_instance(obj, className.data, inst);
	return obj;
}

void ot_free_instance(void* /*p_class_userdata*/, GDExtensionClassInstancePtr p_instance) {
	delete static_cast<OTSimBridgeInstance*>(p_instance);
}

// Method 1: load_slice_json(json_text: String, service_id: String, run_id: String) -> bool
void bind_load_slice_json(void*, GDExtensionClassInstancePtr p_instance, const GDExtensionConstVariantPtr* p_args, GDExtensionInt p_arg_count, GDExtensionVariantPtr r_return, GDExtensionCallError* r_error) {
	if (p_arg_count != 3) { r_error->error = GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS; return; }
	auto* inst = static_cast<OTSimBridgeInstance*>(p_instance);
	std::string jsonText = variantToStdString(p_args[0]);
	std::string serviceId = variantToStdString(p_args[1]);
	std::string runId = variantToStdString(p_args[2]);

	std::vector<ot::data::Diagnostic> diags;
	ot::data::ScenarioBundle b;
	if (!ot::data::loadScenarioBundleFromJson(jsonText, b, diags)) {
		inst->lastError = diags.empty() ? "parse failed" : diags.front().message;
		inst->initialized = false;
		returnBool(r_return, false);
		return;
	}
	inst->bundle = std::move(b);
	if (!inst->sim.initialize(inst->bundle, serviceId, runId, diags)) {
		inst->lastError = diags.empty() ? "init failed" : diags.front().message;
		inst->initialized = false;
		returnBool(r_return, false);
		return;
	}
	inst->initialized = true;
	inst->lastError.clear();
	returnBool(r_return, true);
}

// Method 2: step_frame(dt: float, throttle: float, brake: float, join_input: bool, pause_toggle: bool) -> int
void bind_step_frame(void*, GDExtensionClassInstancePtr p_instance, const GDExtensionConstVariantPtr* p_args, GDExtensionInt p_arg_count, GDExtensionVariantPtr r_return, GDExtensionCallError* r_error) {
	if (p_arg_count != 5) { r_error->error = GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS; return; }
	auto* inst = static_cast<OTSimBridgeInstance*>(p_instance);
	if (!inst->initialized) { returnInt(r_return, 0); return; }

	double dt = variantToDouble(p_args[0]);
	ot::sim::Command cmd;
	cmd.throttle = variantToDouble(p_args[1]);
	cmd.brake = variantToDouble(p_args[2]);
	cmd.joinInput = variantToBool(p_args[3]);
	cmd.pauseToggle = variantToBool(p_args[4]);
	int steps = inst->sim.advanceFrame(dt, cmd);
	returnInt(r_return, steps);
}

// Method 3: set_signal_mode(is_atc: bool, has_command: bool, command_mps: float)
void bind_set_signal_mode(void*, GDExtensionClassInstancePtr p_instance, const GDExtensionConstVariantPtr* p_args, GDExtensionInt p_arg_count, GDExtensionVariantPtr /*r_return*/, GDExtensionCallError* r_error) {
	if (p_arg_count != 3) { r_error->error = GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS; return; }
	auto* inst = static_cast<OTSimBridgeInstance*>(p_instance);
	if (!inst->initialized) return;
	bool isAtc = variantToBool(p_args[0]);
	bool hasCmd = variantToBool(p_args[1]);
	double cmdMps = variantToDouble(p_args[2]);
	inst->sim.setSignalMode(
		isAtc ? ot::sim::SignalMode::Atc : ot::sim::SignalMode::Normal,
		hasCmd ? std::optional<double>(cmdMps) : std::nullopt);
}

// Method 4: retry_from_last_stop()
void bind_retry_from_last_stop(void*, GDExtensionClassInstancePtr p_instance, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr, GDExtensionCallError*) {
	auto* inst = static_cast<OTSimBridgeInstance*>(p_instance);
	if (inst->initialized) inst->sim.retryFromLastStop();
}

// Method 5: get_state_json() -> String
void bind_get_state_json(void*, GDExtensionClassInstancePtr p_instance, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r_return, GDExtensionCallError*) {
	auto* inst = static_cast<OTSimBridgeInstance*>(p_instance);
	if (!inst->initialized) {
		returnString(r_return, "{\"initialized\":false,\"error\":\"" + jsonEscape(inst->lastError) + "\"}");
		return;
	}
	const auto& snap = inst->sim.currentSnapshot();
	const auto hud = ot::sim::buildHudDisplay(snap, inst->sim.service(), inst->sim.resolvedPath(), inst->sim.nodeNames());

	std::ostringstream oss;
	oss << std::fixed << std::setprecision(6);
	oss << "{";
	oss << "\"initialized\":true";
	oss << ",\"tick\":" << snap.tick;
	oss << ",\"phase\":\"" << phaseToStr(snap.phase) << "\"";
	oss << ",\"pathM\":" << snap.pathM;
	oss << ",\"displayPathM\":" << snap.displayPathM;
	oss << ",\"totalLengthM\":" << inst->sim.resolvedPath().totalLengthM;
	oss << ",\"speedMps\":" << snap.speedMps;
	oss << ",\"carCount\":" << snap.carCount;
	oss << ",\"formationId\":\"" << jsonEscape(snap.formationId) << "\"";
	oss << ",\"generation\":" << snap.generation;
	oss << ",\"callIndex\":" << snap.callIndex;
	oss << ",\"failReason\":\"" << jsonEscape(snap.failReason) << "\"";

	// Active DoorCut (Taura)
	if (snap.activeDoorCut.has_value()) {
		oss << ",\"doorCut\":{\"active\":true,\"carIndex\":" << snap.activeDoorCut->carIndex
		    << ",\"doorGroup\":\"" << jsonEscape(snap.activeDoorCut->doorGroup) << "\"}";
	} else {
		oss << ",\"doorCut\":{\"active\":false}";
	}

	// Active RhythmJoin (Zushi / Sakura)
	if (snap.joinPrompt.has_value()) {
		int64_t elapsed = static_cast<int64_t>(snap.tick - snap.joinPrompt->startTick);
		oss << ",\"joinPrompt\":{\"active\":true,\"eventId\":\"" << jsonEscape(snap.joinPrompt->eventId)
		    << "\",\"elapsedTicks\":" << elapsed
		    << ",\"targetTick\":" << snap.joinPrompt->targetTick
		    << ",\"halfWindowTicks\":" << snap.joinPrompt->halfWindowTicks
		    << ",\"attempts\":" << snap.joinPrompt->attempts
		    << ",\"lastFailed\":" << (snap.joinPrompt->lastAttemptFailed ? "true" : "false") << "}";
	} else {
		oss << ",\"joinPrompt\":{\"active\":false}";
	}

	// HUD ViewModel (read-only)
	oss << ",\"hud\":{";
	oss << "\"speedKmh\":" << hud.speedKmh;
	if (hud.nextStationName.has_value()) oss << ",\"nextStation\":\"" << jsonEscape(*hud.nextStationName) << "\"";
	else oss << ",\"nextStation\":null";
	if (hud.remainingM.has_value()) oss << ",\"remainingM\":" << *hud.remainingM;
	else oss << ",\"remainingM\":null";
	oss << ",\"legRatio\":" << hud.legRatio;
	oss << ",\"routeRatio\":" << hud.routeRatio;
	oss << ",\"limitLabel\":\"" << jsonEscape(hud.limitLabel) << "\"";
	if (hud.limitKmh.has_value()) oss << ",\"limitKmh\":" << *hud.limitKmh;
	else oss << ",\"limitKmh\":null";
	oss << ",\"showAtc\":" << (hud.showAtcBadge ? "true" : "false");
	oss << ",\"commandLabel\":\"" << jsonEscape(hud.commandLabel) << "\"";
	if (hud.commandKmh.has_value()) oss << ",\"commandKmh\":" << *hud.commandKmh;
	else oss << ",\"commandKmh\":null";
	oss << ",\"showPreview\":" << (hud.showPreview ? "true" : "false");
	if (hud.previewRemainingM.has_value()) oss << ",\"previewRemainingM\":" << *hud.previewRemainingM;
	else oss << ",\"previewRemainingM\":null";
	if (hud.previewLimitKmh.has_value()) oss << ",\"previewLimitKmh\":" << *hud.previewLimitKmh;
	else oss << ",\"previewLimitKmh\":null";
	oss << ",\"seekInteractive\":false";
	oss << "}";

	// Station distances for 3D world placement
	oss << ",\"stations\":[";
	const auto& calls = inst->sim.service().calls;
	const auto& cumM = inst->sim.resolvedPath().cumulativeM;
	const auto& names = inst->sim.nodeNames();
	for (size_t i = 0; i < calls.size(); ++i) {
		if (i > 0) oss << ",";
		auto nit = names.find(calls[i].nodeId);
		std::string nm = (nit != names.end()) ? nit->second : calls[i].nodeId;
		oss << "{\"id\":\"" << jsonEscape(calls[i].nodeId)
		    << "\",\"name\":\"" << jsonEscape(nm)
		    << "\",\"distanceM\":" << cumM[static_cast<size_t>(calls[i].vertex)] << "}";
	}
	oss << "]";

	// Stop records
	oss << ",\"stopCount\":" << inst->sim.stopRecords().size();
	oss << ",\"autoCutCount\":" << inst->sim.autoCutTriggerCount();
	oss << ",\"joinSuccessCount\":" << inst->sim.rhythmJoinSuccessCount();
	oss << "}";

	returnString(r_return, oss.str());
}

// Method 6: import_bve_scenario(root_dir: String, scenario_rel: String) -> String
void bind_import_bve(void*, GDExtensionClassInstancePtr, const GDExtensionConstVariantPtr* p_args, GDExtensionInt p_arg_count, GDExtensionVariantPtr r_return, GDExtensionCallError* r_error) {
	if (p_arg_count != 2) { r_error->error = GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS; return; }
	ot::bve::ImportRequest req;
	req.rootDirectoryPath = variantToStdString(p_args[0]);
	req.scenarioRelativePath = variantToStdString(p_args[1]);
	auto res = ot::bve::importBveScenario(req);

	const char* st = (res.status == ot::bve::ImportStatus::Ready) ? "ready"
		: (res.status == ot::bve::ImportStatus::PreviewOnly) ? "previewOnly" : "rejected";
	std::ostringstream oss;
	oss << "{\"status\":\"" << st << "\",\"title\":\"" << jsonEscape(res.meta.title)
	    << "\",\"diagnosticCount\":" << res.diagnostics.size() << "}";
	returnString(r_return, oss.str());
}

void registerMethod(
	const GdStringName& className,
	const char* methodName,
	GDExtensionClassMethodCall callFunc,
	bool hasReturn,
	GDExtensionVariantType retType,
	const std::vector<GDExtensionVariantType>& argTypes) {

	GdStringName mName(methodName);
	GdStringName emptyName("");
	GdString emptyStr("");

	GDExtensionPropertyInfo retInfo{};
	retInfo.type = retType;
	retInfo.name = emptyName.data;
	retInfo.class_name = emptyName.data;
	retInfo.hint = 0;
	retInfo.hint_string = emptyStr.data;
	retInfo.usage = 0;

	std::vector<GDExtensionPropertyInfo> argsInfo(argTypes.size());
	std::vector<GDExtensionClassMethodArgumentMetadata> argsMeta(argTypes.size(), GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE);
	for (size_t i = 0; i < argTypes.size(); ++i) {
		argsInfo[i].type = argTypes[i];
		argsInfo[i].name = emptyName.data;
		argsInfo[i].class_name = emptyName.data;
		argsInfo[i].hint = 0;
		argsInfo[i].hint_string = emptyStr.data;
		argsInfo[i].usage = 0;
	}

	GDExtensionClassMethodInfo mi{};
	mi.name = mName.data;
	mi.method_userdata = nullptr;
	mi.call_func = callFunc;
	mi.ptrcall_func = nullptr;
	mi.method_flags = GDEXTENSION_METHOD_FLAGS_DEFAULT;
	mi.has_return_value = hasReturn ? 1 : 0;
	mi.return_value_info = hasReturn ? &retInfo : nullptr;
	mi.return_value_metadata = GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE;
	mi.argument_count = static_cast<uint32_t>(argTypes.size());
	mi.arguments_info = argTypes.empty() ? nullptr : argsInfo.data();
	mi.arguments_metadata = argTypes.empty() ? nullptr : argsMeta.data();
	mi.default_argument_count = 0;
	mi.default_arguments = nullptr;

	g_api.classdb_register_extension_class_method(g_api.library, className.data, &mi);
}

void initialize_level(void* /*userdata*/, GDExtensionInitializationLevel p_level) {
	if (p_level != GDEXTENSION_INITIALIZATION_SCENE) return;

	GdStringName className("OTSimBridge");
	GdStringName parentName("RefCounted");

	GDExtensionClassCreationInfo6 info{};
	info.is_virtual = 0;
	info.is_abstract = 0;
	info.is_exposed = 1;
	info.is_runtime = 0;
	info.create_instance_func = ot_create_instance;
	info.free_instance_func = ot_free_instance;

	g_api.classdb_register_extension_class6(g_api.library, className.data, parentName.data, &info);

	registerMethod(className, "load_slice_json", bind_load_slice_json, true, GDEXTENSION_VARIANT_TYPE_BOOL,
		{GDEXTENSION_VARIANT_TYPE_STRING, GDEXTENSION_VARIANT_TYPE_STRING, GDEXTENSION_VARIANT_TYPE_STRING});
	registerMethod(className, "step_frame", bind_step_frame, true, GDEXTENSION_VARIANT_TYPE_INT,
		{GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_FLOAT, GDEXTENSION_VARIANT_TYPE_BOOL, GDEXTENSION_VARIANT_TYPE_BOOL});
	registerMethod(className, "set_signal_mode", bind_set_signal_mode, false, GDEXTENSION_VARIANT_TYPE_NIL,
		{GDEXTENSION_VARIANT_TYPE_BOOL, GDEXTENSION_VARIANT_TYPE_BOOL, GDEXTENSION_VARIANT_TYPE_FLOAT});
	registerMethod(className, "retry_from_last_stop", bind_retry_from_last_stop, false, GDEXTENSION_VARIANT_TYPE_NIL, {});
	registerMethod(className, "get_state_json", bind_get_state_json, true, GDEXTENSION_VARIANT_TYPE_STRING, {});
	registerMethod(className, "import_bve_scenario", bind_import_bve, true, GDEXTENSION_VARIANT_TYPE_STRING,
		{GDEXTENSION_VARIANT_TYPE_STRING, GDEXTENSION_VARIANT_TYPE_STRING});
}

void deinitialize_level(void* /*userdata*/, GDExtensionInitializationLevel p_level) {
	if (p_level != GDEXTENSION_INITIALIZATION_SCENE) return;
	GdStringName className("OTSimBridge");
	g_api.classdb_unregister_extension_class(g_api.library, className.data);
}

} // namespace

extern "C" {

GDExtensionBool ot_godot_ext_init(
	GDExtensionInterfaceGetProcAddress p_get_proc_address,
	GDExtensionClassLibraryPtr p_library,
	GDExtensionInitialization* r_initialization) {

	g_api.get_proc = p_get_proc_address;
	g_api.library = p_library;

	auto load = [&](const char* name) { return p_get_proc_address(name); };

	g_api.classdb_register_extension_class6 = reinterpret_cast<GDExtensionInterfaceClassdbRegisterExtensionClass6>(load("classdb_register_extension_class6"));
	g_api.classdb_register_extension_class_method = reinterpret_cast<GDExtensionInterfaceClassdbRegisterExtensionClassMethod>(load("classdb_register_extension_class_method"));
	g_api.classdb_unregister_extension_class = reinterpret_cast<GDExtensionInterfaceClassdbUnregisterExtensionClass>(load("classdb_unregister_extension_class"));
	g_api.classdb_construct_object2 = reinterpret_cast<GDExtensionInterfaceClassdbConstructObject2>(load("classdb_construct_object2"));
	g_api.object_set_instance = reinterpret_cast<GDExtensionInterfaceObjectSetInstance>(load("object_set_instance"));
	g_api.object_destroy = reinterpret_cast<GDExtensionInterfaceObjectDestroy>(load("object_destroy"));

	g_api.string_name_new_with_utf8_chars = reinterpret_cast<GDExtensionInterfaceStringNameNewWithUtf8Chars>(load("string_name_new_with_utf8_chars"));
	g_api.string_new_with_utf8_chars_and_len2 = reinterpret_cast<GDExtensionInterfaceStringNewWithUtf8CharsAndLen2>(load("string_new_with_utf8_chars_and_len2"));
	g_api.string_to_utf8_chars = reinterpret_cast<GDExtensionInterfaceStringToUtf8Chars>(load("string_to_utf8_chars"));

	g_api.get_variant_from_type = reinterpret_cast<GDExtensionInterfaceGetVariantFromTypeConstructor>(load("get_variant_from_type_constructor"));
	g_api.get_variant_to_type = reinterpret_cast<GDExtensionInterfaceGetVariantToTypeConstructor>(load("get_variant_to_type_constructor"));
	g_api.variant_get_ptr_destructor = reinterpret_cast<GDExtensionInterfaceVariantGetPtrDestructor>(load("variant_get_ptr_destructor"));

	g_api.from_bool = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_BOOL);
	g_api.from_int = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_INT);
	g_api.from_float = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_FLOAT);
	g_api.from_string = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_STRING);

	g_api.to_bool = g_api.get_variant_to_type(GDEXTENSION_VARIANT_TYPE_BOOL);
	g_api.to_int = g_api.get_variant_to_type(GDEXTENSION_VARIANT_TYPE_INT);
	g_api.to_float = g_api.get_variant_to_type(GDEXTENSION_VARIANT_TYPE_FLOAT);
	g_api.to_string = g_api.get_variant_to_type(GDEXTENSION_VARIANT_TYPE_STRING);

	g_api.destroy_string = g_api.variant_get_ptr_destructor(GDEXTENSION_VARIANT_TYPE_STRING);
	g_api.destroy_string_name = g_api.variant_get_ptr_destructor(GDEXTENSION_VARIANT_TYPE_STRING_NAME);

	r_initialization->userdata = nullptr;
	r_initialization->initialize = initialize_level;
	r_initialization->deinitialize = deinitialize_level;
	r_initialization->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
	return 1;
}

} // extern "C"
