extends Node3D

const TILE_LEN_M: float = 500.0
const FORWARD_LOAD_M: float = 1500.0
const BACKWARD_KEEP_M: float = 800.0 # formation length (~300m) + 500m

var _sim: Object # OTSimBridge (C++20 GDExtension backed by OTCore)
var _hud: Node
var _camera: Camera3D
var _cab_root: Node3D
var _tiles_root: Node3D
var _active_tiles: Dictionary = {} # tile_idx -> Node3D
var _stations: Array = []

var _throttle: float = 0.0
var _brake: float = 0.0
var _atc_mode: bool = false
var _autotest: bool = false
var _out_dir: String = ""
var _shot_flags: Dictionary = {}
var _start_us: int = 0
var _last_us: int = 0
var _intervals_ms: Array[float] = []
var _frames: int = 0
var _autotest_done: bool = false
var _max_active_tiles: int = 0

func _ready() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg == "--autotest":
			_autotest = true
		elif arg.begins_with("--out="):
			_out_dir = arg.substr(6)

	if not _out_dir.is_empty():
		DirAccess.make_dir_recursive_absolute(_out_dir)

	_hud = get_node("HUD")
	_tiles_root = Node3D.new()
	_tiles_root.name = "StreamedTiles"
	add_child(_tiles_root)

	_setup_environment_and_cab()

	# Instantiate C++20 OTCore GDExtension bridge
	if not ClassDB.class_exists("OTSimBridge"):
		push_error("OTSimBridge GDExtension class not loaded!")
		if _autotest:
			get_tree().quit(10)
		return

	_sim = ClassDB.instantiate("OTSimBridge")
	var slice_path := ProjectSettings.globalize_path("res://../Data/Slice/kurihama_zushi_slice.json")
	var json_text := FileAccess.get_file_as_string(slice_path)
	var ok: bool = _sim.call("load_slice_json", json_text, "g1_local_113_mix", "g1_godot_run")
	if not ok:
		push_error("Failed to load kurihama_zushi_slice.json into OTCore")
		if _autotest:
			get_tree().quit(11)
		return

	var init_state: Dictionary = JSON.parse_string(_sim.call("get_state_json"))
	_stations = init_state.get("stations", [])
	_update_streamed_tiles(0.0)
	_update_camera_on_track(0.0)
	_hud.call("apply_state", init_state, _throttle, _brake)

	_start_us = Time.get_ticks_usec()
	_last_us = _start_us
	print("OTG1: Started Kurihama-Zushi slice. autotest=%s stations=%d gpu=%s" % [
		str(_autotest), _stations.size(), RenderingServer.get_video_adapter_name()
	])

func _setup_environment_and_cab() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(0.52, 0.72, 0.90) # Fixed daytime sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.55, 0.60, 0.65)
	env.ambient_light_energy = 1.0
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-45.0, -30.0, 0.0)
	sun.light_energy = 1.6
	sun.shadow_enabled = false
	add_child(sun)

	_cab_root = Node3D.new()
	_cab_root.name = "CabRoot"
	add_child(_cab_root)

	_camera = Camera3D.new()
	_camera.position = Vector3(0.0, 2.6, 0.0)
	_camera.fov = 62.0
	_camera.far = 1600.0
	_camera.current = true
	_cab_root.add_child(_camera)

	# Simple cab frame (windshield pillars + desk)
	var desk := MeshInstance3D.new()
	var desk_box := BoxMesh.new()
	desk_box.size = Vector3(2.8, 0.45, 0.9)
	var desk_mat := StandardMaterial3D.new()
	desk_mat.albedo_color = Color(0.16, 0.18, 0.21)
	desk_box.material = desk_mat
	desk.mesh = desk_box
	desk.position = Vector3(0.0, 1.85, -1.25)
	_cab_root.add_child(desk)

	for sx in [-1.35, 1.35]:
		var pillar := MeshInstance3D.new()
		var p_box := BoxMesh.new()
		p_box.size = Vector3(0.14, 1.6, 0.14)
		p_box.material = desk_mat
		pillar.mesh = p_box
		pillar.position = Vector3(sx, 2.75, -1.25)
		_cab_root.add_child(pillar)

# Procedural curve centerline x(s) for fictional Kurihama-Zushi vertical slice
func _track_x(s_m: float) -> float:
	return 28.0 * sin(s_m / 900.0) + 12.0 * sin(s_m / 380.0)

func _track_pos(s_m: float) -> Vector3:
	return Vector3(_track_x(s_m), 0.0, -s_m)

func _is_tunnel_tile(tile_idx: int) -> bool:
	# Fictional tunnel sections between Kinugasa-Yokosuka, Yokosuka-Taura, Taura-HigashiZushi
	return tile_idx in [7, 8, 11, 14]

func _update_streamed_tiles(path_m: float) -> void:
	var min_idx := int(floor((path_m - BACKWARD_KEEP_M) / TILE_LEN_M))
	var max_idx := int(floor((path_m + FORWARD_LOAD_M) / TILE_LEN_M))
	min_idx = maxi(min_idx, -1) # Include origin tail extension [-500m, 0m)
	max_idx = mini(max_idx, 25) # Include terminus extension

	# Retire out-of-range tiles
	var to_remove: Array = []
	for tidx in _active_tiles.keys():
		if tidx < min_idx or tidx > max_idx:
			to_remove.append(tidx)
	for tidx in to_remove:
		var node: Node3D = _active_tiles[tidx]
		node.queue_free()
		_active_tiles.erase(tidx)

	# Load missing tiles
	for tidx in range(min_idx, max_idx + 1):
		if not _active_tiles.has(tidx):
			var tile_node := _build_tile_node(tidx)
			_tiles_root.add_child(tile_node)
			_active_tiles[tidx] = tile_node

	if _active_tiles.size() > _max_active_tiles:
		_max_active_tiles = _active_tiles.size()

func _build_tile_node(tile_idx: int) -> Node3D:
	var root := Node3D.new()
	root.name = "Tile_%d" % tile_idx
	var s0 := float(tile_idx) * TILE_LEN_M
	var is_tunnel := _is_tunnel_tile(tile_idx)

	# Ground strip
	var ground_mat := StandardMaterial3D.new()
	ground_mat.albedo_color = Color(0.24, 0.34, 0.22) if not is_tunnel else Color(0.14, 0.14, 0.16)
	var ballast_mat := StandardMaterial3D.new()
	ballast_mat.albedo_color = Color(0.36, 0.35, 0.33)
	var rail_mat := StandardMaterial3D.new()
	rail_mat.albedo_color = Color(0.70, 0.72, 0.75)
	var tunnel_mat := StandardMaterial3D.new()
	tunnel_mat.albedo_color = Color(0.22, 0.23, 0.26)
	var pole_mat := StandardMaterial3D.new()
	pole_mat.albedo_color = Color(0.42, 0.44, 0.48)

	# 10 sub-segments of 50m each
	var seg_len := 50.0
	for k in range(10):
		var sm := s0 + (float(k) + 0.5) * seg_len
		var p_a := _track_pos(s0 + float(k) * seg_len)
		var p_b := _track_pos(s0 + float(k + 1) * seg_len)
		var mid := (p_a + p_b) * 0.5
		var dir := (p_b - p_a).normalized()
		var yaw := atan2(-dir.x, -dir.z)

		# Ballast bed
		var bed := MeshInstance3D.new()
		var bed_mesh := BoxMesh.new()
		bed_mesh.size = Vector3(4.2, 0.3, seg_len + 0.4)
		bed_mesh.material = ballast_mat
		bed.mesh = bed_mesh
		bed.position = Vector3(mid.x, -0.15, mid.z)
		bed.rotation.y = yaw
		root.add_child(bed)

		# Ground flank
		var gnd := MeshInstance3D.new()
		var gnd_mesh := BoxMesh.new()
		gnd_mesh.size = Vector3(80.0, 0.2, seg_len + 0.5)
		gnd_mesh.material = ground_mat
		gnd.mesh = gnd_mesh
		gnd.position = Vector3(mid.x, -0.4, mid.z)
		gnd.rotation.y = yaw
		root.add_child(gnd)

		# Left & Right rails (1067mm narrow gauge)
		for rx in [-0.533, 0.533]:
			var rail := MeshInstance3D.new()
			var r_mesh := BoxMesh.new()
			r_mesh.size = Vector3(0.08, 0.14, seg_len + 0.2)
			r_mesh.material = rail_mat
			rail.mesh = r_mesh
			rail.position = Vector3(mid.x, 0.07, mid.z) + Vector3(cos(yaw) * rx, 0.0, -sin(yaw) * rx)
			rail.rotation.y = yaw
			root.add_child(rail)

		# Tunnel walls & roof or catenary pole
		if is_tunnel:
			for wx in [-3.4, 3.4]:
				var wall := MeshInstance3D.new()
				var w_mesh := BoxMesh.new()
				w_mesh.size = Vector3(0.6, 6.2, seg_len + 0.4)
				w_mesh.material = tunnel_mat
				wall.mesh = w_mesh
				wall.position = Vector3(mid.x, 3.0, mid.z) + Vector3(cos(yaw) * wx, 0.0, -sin(yaw) * wx)
				wall.rotation.y = yaw
				root.add_child(wall)
			var roof := MeshInstance3D.new()
			var rf_mesh := BoxMesh.new()
			rf_mesh.size = Vector3(7.4, 0.6, seg_len + 0.4)
			rf_mesh.material = tunnel_mat
			roof.mesh = rf_mesh
			roof.position = Vector3(mid.x, 6.2, mid.z)
			roof.rotation.y = yaw
			root.add_child(roof)
		else:
			var pole := MeshInstance3D.new()
			var pl_mesh := BoxMesh.new()
			pl_mesh.size = Vector3(0.25, 6.5, 0.25)
			pl_mesh.material = pole_mat
			pole.mesh = pl_mesh
			pole.position = Vector3(mid.x, 3.2, mid.z) + Vector3(cos(yaw) * 3.0, 0.0, -sin(yaw) * 3.0)
			pole.rotation.y = yaw
			root.add_child(pole)

	# Station platforms inside this tile
	var plat_mat := StandardMaterial3D.new()
	plat_mat.albedo_color = Color(0.76, 0.76, 0.78)
	var stop_mat := StandardMaterial3D.new()
	stop_mat.albedo_color = Color(0.92, 0.32, 0.14)
	for st in _stations:
		var dm: float = float(st["distanceM"])
		if dm >= s0 and dm < s0 + TILE_LEN_M:
			var sp := _track_pos(dm)
			var sp2 := _track_pos(dm + 10.0)
			var sdir := (sp2 - sp).normalized()
			var syaw := atan2(-sdir.x, -sdir.z)

			var plat := MeshInstance3D.new()
			var pm := BoxMesh.new()
			pm.size = Vector3(5.0, 1.1, 220.0)
			pm.material = plat_mat
			plat.mesh = pm
			plat.position = Vector3(sp.x, 0.55, sp.z + 100.0) + Vector3(cos(syaw) * -4.2, 0.0, -sin(syaw) * -4.2)
			plat.rotation.y = syaw
			root.add_child(plat)

			var marker := MeshInstance3D.new()
			var mm := BoxMesh.new()
			mm.size = Vector3(0.5, 1.6, 0.15)
			mm.material = stop_mat
			marker.mesh = mm
			marker.position = Vector3(sp.x, 1.4, sp.z) + Vector3(cos(syaw) * 2.2, 0.0, -sin(syaw) * 2.2)
			marker.rotation.y = syaw
			root.add_child(marker)

	return root

func _update_camera_on_track(path_m: float) -> void:
	var p0 := _track_pos(path_m)
	var p1 := _track_pos(path_m + 8.0)
	var dir := (p1 - p0).normalized()
	_cab_root.position = p0
	_cab_root.rotation.y = atan2(-dir.x, -dir.z)

func _unhandled_input(event: InputEvent) -> void:
	if _autotest or _sim == null:
		return
	if event is InputEventKey and event.pressed and not event.echo:
		match event.keycode:
			KEY_A:
				_atc_mode = not _atc_mode
				_sim.call("set_signal_mode", _atc_mode, _atc_mode, 20.0)
			KEY_P:
				_sim.call("step_frame", 0.0, _throttle, _brake, false, true)
			KEY_R:
				_sim.call("retry_from_last_stop")
			KEY_ESCAPE:
				get_tree().quit(0)

func _compute_autotest_controls(st: Dictionary) -> Array:
	var phase: String = st.get("phase", "Ready")
	if phase == "Ready" or phase == "Stopped":
		return [0.85, 0.0, false]
	if phase == "Joining":
		var jp: Dictionary = st.get("joinPrompt", {})
		var elapsed: int = int(jp.get("elapsedTicks", 0))
		var target: int = int(jp.get("targetTick", 120))
		return [0.0, 0.0, (elapsed + 1 == target)]
	if phase != "Running":
		return [0.0, 0.0, false]

	var call_idx: int = int(st.get("callIndex", 0))
	if call_idx + 1 >= _stations.size():
		return [0.0, 1.0, false]
	var target_m: float = float(_stations[call_idx + 1]["distanceM"])
	var path_m: float = float(st.get("pathM", 0.0))
	var v: float = float(st.get("speedMps", 0.0))
	var rem_m := target_m - path_m
	var brake_dist := (v * v) / (2.0 * 0.95)
	if rem_m <= 1.2:
		return [0.0, 1.0, false]
	elif rem_m <= brake_dist + 15.0:
		var desired := (v * v) / (2.0 * maxf(0.5, rem_m))
		return [0.0, clampf(desired / 1.05, 0.15, 1.0), false]
	elif v < 22.0:
		return [0.9, 0.0, false]
	return [0.0, 0.0, false]

var _pending_shot: String = ""

func _save_shot(name: String) -> void:
	if _out_dir.is_empty() or _shot_flags.has(name):
		return
	_shot_flags[name] = true
	_pending_shot = name

func _capture_pending_shot() -> void:
	if _pending_shot.is_empty():
		return
	var sname := _pending_shot
	_pending_shot = ""
	var img := get_viewport().get_texture().get_image()
	if img != null:
		img.save_png(_out_dir.path_join(sname + ".png"))
		print("OTG1: Saved %s.png" % sname)

func _process(delta: float) -> void:
	if _sim == null or _autotest_done:
		return

	# Capture screenshot requested on previous rendered frame (guarantees updated HUD & 3D)
	if not _pending_shot.is_empty():
		_capture_pending_shot()
		if _shot_flags.has("g1_shot5_zushi_completed"):
			var final_st: Dictionary = JSON.parse_string(_sim.call("get_state_json"))
			_finish_autotest(final_st)
			return

	var now_us := Time.get_ticks_usec()
	var dt_ms := float(now_us - _last_us) / 1000.0
	_last_us = now_us
	if _frames > 0:
		_intervals_ms.append(dt_ms)
	_frames += 1

	var state: Dictionary = JSON.parse_string(_sim.call("get_state_json"))
	var join_pressed := false

	if _autotest:
		# Fast-forward up to 40 fixed ticks per rendered frame in autotest while still rendering real 3D frames
		var sub_iters := 25 if state.get("phase", "") == "Running" else 4
		for _i in range(sub_iters):
			var ctrl := _compute_autotest_controls(state)
			_throttle = ctrl[0]
			_brake = ctrl[1]
			join_pressed = ctrl[2]
			_sim.call("step_frame", 1.0 / 60.0, _throttle, _brake, join_pressed, false)
			state = JSON.parse_string(_sim.call("get_state_json"))
			var ph: String = state.get("phase", "")
			if ph == "Completed" or ph == "Failed" or ph == "Joining" or (ph == "Stopped" and int(state.get("callIndex", 0)) == 3):
				break
		# Toggle ATC mode briefly near Yokosuka-Taura to capture ATC HUD evidence
		var pm_now := float(state.get("pathM", 0.0))
		if pm_now >= 6550.0 and pm_now < 6900.0 and not _atc_mode:
			_atc_mode = true
			_sim.call("set_signal_mode", true, true, 20.0)
			state = JSON.parse_string(_sim.call("get_state_json"))
	else:
		if Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP):
			_throttle = clampf(_throttle + delta * 1.2, 0.0, 1.0)
			_brake = 0.0
		elif Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN):
			_brake = clampf(_brake + delta * 1.5, 0.0, 1.0)
			_throttle = 0.0
		else:
			_throttle = maxf(0.0, _throttle - delta * 0.4)
		join_pressed = Input.is_action_just_pressed("ui_accept") or Input.is_key_pressed(KEY_SPACE)
		_sim.call("step_frame", delta, _throttle, _brake, join_pressed, false)
		state = JSON.parse_string(_sim.call("get_state_json"))

	var path_m: float = float(state.get("pathM", 0.0))
	_update_streamed_tiles(path_m)
	_update_camera_on_track(path_m)
	_hud.call("apply_state", state, _throttle, _brake)

	if _autotest:
		if _frames == 10:
			_save_shot("g1_shot1_kurihama_start")
		if _atc_mode and not _shot_flags.has("g1_shot2_preview_atc"):
			_save_shot("g1_shot2_preview_atc")
		var dc: Dictionary = state.get("doorCut", {})
		if dc.get("active", false) and not _shot_flags.has("g1_shot3_taura_autocut"):
			_save_shot("g1_shot3_taura_autocut")
		var jp: Dictionary = state.get("joinPrompt", {})
		if jp.get("active", false) and not _shot_flags.has("g1_shot4_zushi_join"):
			_save_shot("g1_shot4_zushi_join")
		var ph: String = state.get("phase", "")
		if ph == "Completed" or ph == "Failed" or _frames >= 2400:
			_save_shot("g1_shot5_zushi_completed")

func _finish_autotest(state: Dictionary) -> void:
	_autotest_done = true
	var elapsed_s := maxf(0.001, float(Time.get_ticks_usec() - _start_us) / 1000000.0)
	var avg_fps := float(_frames) / elapsed_s
	var sorted := _intervals_ms.duplicate()
	sorted.sort()
	var p95 := 0.0
	var p99 := 0.0
	if sorted.size() > 0:
		p95 = sorted[clampi(int(ceil(0.95 * sorted.size())) - 1, 0, sorted.size() - 1)]
		p99 = sorted[clampi(int(ceil(0.99 * sorted.size())) - 1, 0, sorted.size() - 1)]

	var summary := (
		"phase=%s\n" +
		"ticks=%d\n" +
		"path_m=%.2f\n" +
		"car_count=%d\n" +
		"stop_count=%d\n" +
		"autocut_count=%d\n" +
		"join_success_count=%d\n" +
		"max_active_tiles=%d\n" +
		"frames=%d\n" +
		"elapsed_s=%.3f\n" +
		"avg_fps=%.2f\n" +
		"p95_ms=%.3f\n" +
		"p99_ms=%.3f\n" +
		"gpu=%s\n"
	) % [
		state.get("phase", "Unknown"),
		int(state.get("tick", 0)),
		float(state.get("pathM", 0.0)),
		int(state.get("carCount", 0)),
		int(state.get("stopCount", 0)),
		int(state.get("autoCutCount", 0)),
		int(state.get("joinSuccessCount", 0)),
		_max_active_tiles,
		_frames,
		elapsed_s,
		avg_fps,
		p95,
		p99,
		RenderingServer.get_video_adapter_name()
	]
	if not _out_dir.is_empty():
		var sf := FileAccess.open(_out_dir.path_join("g1_summary.txt"), FileAccess.WRITE)
		if sf != null:
			sf.store_string(summary)
			sf.close()
	print("OTG1: Autotest finished:\n" + summary)
	get_tree().quit(0 if state.get("phase", "") == "Completed" else 12)
