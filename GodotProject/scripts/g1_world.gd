extends Node3D

const OTTrainMesh = preload("res://scripts/ot_train_mesh.gd")

const TILE_LEN_M: float = 500.0
const FORWARD_LOAD_M: float = 1500.0
const BACKWARD_KEEP_M: float = 800.0
const TRACK_SPACING_M: float = 3.8 # Double-track center spacing

const ROUTE_PRESETS := [
	{"label": "G1: 久里浜→逗子（113系11両＋逗子E217系4両併結）", "file": "res://../Data/Slice/kurihama_zushi_slice.json", "service": "g1_local_113_mix", "series": "113"},
	{"label": "M4: 久里浜→成田空港（E217系・佐倉連結）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_narita_airport_e217", "series": "e217"},
	{"label": "M4: 久里浜→鹿島神宮（113系＋佐倉E217系混結）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_kashima_jingu_113mix", "series": "113"},
	{"label": "M4: 久里浜→君津（E235系1000番台・逗子連結）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_kimitsu_e235", "series": "e235_1000"},
	{"label": "M4: 久里浜→館山（113+E217混結15両・過去直通）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_tateyama_113_classic", "series": "113"},
	{"label": "M4: 久里浜→上総一ノ宮（E217系15両）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_kazusa_ichinomiya_e217", "series": "e217"},
	{"label": "M4: 久里浜→大原（E235系15両・過去直通）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_ohara_e235", "series": "e235_1000"},
	{"label": "M4: 久里浜→勝浦（113系11両・過去直通）", "file": "res://../Data/Routes/yokosuka_sobu_network.json", "service": "svc_katsuura_113", "series": "113"}
]

var _sim: Object
var _hud: Node
var _cab_camera: Camera3D
var _ext_camera: Camera3D
var _cab_root: Node3D
var _cab_interior: Node3D
var _throttle_lever: Node3D
var _brake_lever: Node3D
var _train_visual: Node3D
var _horizon_hills: Node3D
var _tiles_root: Node3D
var _active_tiles: Dictionary = {}
var _stations: Array = []

var _preset_idx: int = 0
var _external_view: bool = false
var _last_car_count: int = 0
var _throttle: float = 0.0
var _brake: float = 0.0
var _atc_mode: bool = false

# Shared reusable PBR materials (low draw overhead & consistent visuals)
var _mat_grass: StandardMaterial3D
var _mat_grass_dark: StandardMaterial3D
var _mat_urban_ground: StandardMaterial3D
var _mat_ballast: StandardMaterial3D
var _mat_sleeper: StandardMaterial3D
var _mat_rail: StandardMaterial3D
var _mat_tunnel: StandardMaterial3D
var _mat_tunnel_lamp: StandardMaterial3D
var _mat_pole: StandardMaterial3D
var _mat_wire: StandardMaterial3D
var _mat_signal_green: StandardMaterial3D
var _mat_plat: StandardMaterial3D
var _mat_yellow_line: StandardMaterial3D
var _mat_roof: StandardMaterial3D
var _mat_stop_marker: StandardMaterial3D
var _mat_trunk: StandardMaterial3D
var _mat_foliage_a: StandardMaterial3D
var _mat_foliage_b: StandardMaterial3D
var _mat_bldg_list: Array[StandardMaterial3D] = []
var _mat_bldg_win: StandardMaterial3D

var _autotest: bool = false
var _bench_frames: int = 2400
var _out_dir: String = ""
var _shot_flags: Dictionary = {}
var _pending_shot: String = ""
var _start_us: int = 0
var _last_us: int = 0
var _intervals_ms: Array[float] = []
var _frames: int = 0
var _autotest_done: bool = false
var _max_active_tiles: int = 0

func _mk_mat(col: Color, rough: float = 0.75, metal: float = 0.05) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = col
	m.roughness = rough
	m.metallic = metal
	return m

func _init_shared_materials() -> void:
	_mat_grass = _mk_mat(Color(0.24, 0.38, 0.20), 0.92, 0.0)
	_mat_grass_dark = _mk_mat(Color(0.18, 0.30, 0.16), 0.95, 0.0)
	_mat_urban_ground = _mk_mat(Color(0.32, 0.33, 0.35), 0.88, 0.0)
	_mat_ballast = _mk_mat(Color(0.42, 0.40, 0.37), 0.95, 0.0)
	_mat_sleeper = _mk_mat(Color(0.56, 0.55, 0.52), 0.88, 0.0)
	_mat_rail = _mk_mat(Color(0.74, 0.76, 0.80), 0.28, 0.75)
	_mat_tunnel = _mk_mat(Color(0.20, 0.21, 0.24), 0.92, 0.0)
	_mat_tunnel_lamp = _mk_mat(Color(1.0, 0.92, 0.72), 0.2, 0.0)
	_mat_tunnel_lamp.emission_enabled = true
	_mat_tunnel_lamp.emission = Color(1.0, 0.90, 0.65)
	_mat_tunnel_lamp.emission_energy_multiplier = 2.0
	_mat_pole = _mk_mat(Color(0.46, 0.49, 0.53), 0.55, 0.35)
	_mat_wire = _mk_mat(Color(0.18, 0.20, 0.22), 0.6, 0.4)
	_mat_signal_green = _mk_mat(Color(0.15, 0.95, 0.45), 0.2, 0.0)
	_mat_signal_green.emission_enabled = true
	_mat_signal_green.emission = Color(0.15, 0.95, 0.45)
	_mat_signal_green.emission_energy_multiplier = 2.5
	_mat_plat = _mk_mat(Color(0.72, 0.73, 0.75), 0.82, 0.0)
	_mat_yellow_line = _mk_mat(Color(0.95, 0.80, 0.12), 0.65, 0.0)
	_mat_roof = _mk_mat(Color(0.32, 0.36, 0.42), 0.60, 0.25)
	_mat_stop_marker = _mk_mat(Color(0.95, 0.30, 0.12), 0.45, 0.0)
	_mat_trunk = _mk_mat(Color(0.30, 0.22, 0.14), 0.92, 0.0)
	_mat_foliage_a = _mk_mat(Color(0.16, 0.36, 0.14), 0.90, 0.0)
	_mat_foliage_b = _mk_mat(Color(0.22, 0.44, 0.18), 0.88, 0.0)
	_mat_bldg_list = [
		_mk_mat(Color(0.82, 0.80, 0.76), 0.78, 0.0),
		_mk_mat(Color(0.70, 0.73, 0.77), 0.72, 0.05),
		_mk_mat(Color(0.76, 0.67, 0.58), 0.82, 0.0),
		_mk_mat(Color(0.86, 0.87, 0.89), 0.68, 0.05)
	]
	_mat_bldg_win = _mk_mat(Color(0.22, 0.30, 0.40), 0.25, 0.2)

func _ready() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg == "--autotest":
			_autotest = true
		elif arg.begins_with("--out="):
			_out_dir = arg.substr(6)
		elif arg.begins_with("--preset="):
			_preset_idx = clampi(int(arg.substr(9)), 0, ROUTE_PRESETS.size() - 1)
		elif arg.begins_with("--bench-frames="):
			_bench_frames = maxi(60, int(arg.substr(15)))

	if not _out_dir.is_empty():
		DirAccess.make_dir_recursive_absolute(_out_dir)

	_init_shared_materials()
	_hud = get_node("HUD")
	_tiles_root = Node3D.new()
	_tiles_root.name = "StreamedTiles"
	add_child(_tiles_root)

	_setup_sky_hills_and_cab()

	if not ClassDB.class_exists("OTSimBridge"):
		push_error("OTSimBridge GDExtension class not loaded!")
		if _autotest:
			get_tree().quit(10)
		return

	_sim = ClassDB.instantiate("OTSimBridge")
	_load_preset(_preset_idx)

	_start_us = Time.get_ticks_usec()
	_last_us = _start_us

func _load_preset(idx: int) -> void:
	_preset_idx = idx % ROUTE_PRESETS.size()
	var preset: Dictionary = ROUTE_PRESETS[_preset_idx]
	var abs_path := ProjectSettings.globalize_path(preset["file"])
	var json_text := FileAccess.get_file_as_string(abs_path)
	var ok: bool = _sim.call("load_slice_json", json_text, preset["service"], "run_%d" % _preset_idx)
	if not ok:
		push_error("Failed to load preset: " + preset["service"])
		return

	# Clear previous tiles
	for tidx in _active_tiles.keys():
		_active_tiles[tidx].queue_free()
	_active_tiles.clear()

	_throttle = 0.0
	_brake = 0.0
	_atc_mode = false
	var st: Dictionary = JSON.parse_string(_sim.call("get_state_json"))
	_stations = st.get("stations", [])
	_rebuild_train_visual(int(st.get("carCount", 11)), preset["series"])
	_update_streamed_tiles(0.0)
	_update_camera_on_track(0.0)
	_hud.call("set_route_label", preset["label"])
	_hud.call("apply_state", st, _throttle, _brake)
	print("OTG1/M4: Loaded %s (stations=%d, cars=%d)" % [preset["label"], _stations.size(), int(st.get("carCount", 0))])

func _rebuild_train_visual(car_count: int, lead_series: String) -> void:
	_last_car_count = car_count
	if _train_visual != null:
		_train_visual.queue_free()
	var list: Array = []
	for i in range(car_count):
		# Represent fictional 113(11)+E217(4) mix visually when 15 cars on 113 lead
		if lead_series == "113" and car_count == 15 and i >= 11:
			list.append("e217")
		else:
			list.append(lead_series)
	_train_visual = OTTrainMesh.build_formation(list)
	_train_visual.position = Vector3(0, 0, 10.2) # Place lead cab just behind camera origin
	_cab_root.add_child(_train_visual)
	_train_visual.visible = _external_view

func _setup_sky_hills_and_cab() -> void:
	# Sky with procedural horizon gradient + atmospheric depth fog
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color(0.24, 0.50, 0.84)
	sky_mat.sky_horizon_color = Color(0.72, 0.84, 0.94)
	sky_mat.ground_bottom_color = Color(0.22, 0.30, 0.22)
	sky_mat.ground_horizon_color = Color(0.64, 0.76, 0.82)
	sky_mat.sun_angle_max = 22.0
	var sky := Sky.new()
	sky.sky_material = sky_mat

	var env := Environment.new()
	env.background_mode = Environment.BG_SKY
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY
	env.ambient_light_energy = 0.85
	env.fog_enabled = true
	env.fog_light_color = Color(0.72, 0.83, 0.92)
	env.fog_density = 0.00055
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-40.0, -32.0, 0.0)
	sun.light_energy = 1.55
	sun.light_color = Color(1.0, 0.97, 0.92)
	sun.shadow_enabled = false
	add_child(sun)

	# Distant Miura / Boso hills ring following camera
	_horizon_hills = Node3D.new()
	add_child(_horizon_hills)
	var hill_mat := _mk_mat(Color(0.32, 0.44, 0.40), 0.95, 0.0)
	for i in range(18):
		var ang := float(i) * TAU / 18.0
		var dist := 950.0 + float((i * 73) % 240)
		var h := MeshInstance3D.new()
		var cyl := CylinderMesh.new()
		cyl.top_radius = 40.0 + float((i * 29) % 50)
		cyl.bottom_radius = 180.0 + float((i * 53) % 120)
		cyl.height = 75.0 + float((i * 41) % 95)
		cyl.radial_segments = 8
		cyl.material = hill_mat
		h.mesh = cyl
		h.position = Vector3(sin(ang) * dist, cyl.height * 0.38 - 10.0, -cos(ang) * dist)
		_horizon_hills.add_child(h)

	# Cab & Train root
	_cab_root = Node3D.new()
	add_child(_cab_root)

	_cab_camera = Camera3D.new()
	_cab_camera.position = Vector3(-0.35, 2.55, 0.0)
	_cab_camera.fov = 60.0
	_cab_camera.far = 1700.0
	_cab_camera.current = true
	_cab_root.add_child(_cab_camera)

	_ext_camera = Camera3D.new()
	_ext_camera.position = Vector3(11.5, 6.2, -16.0)
	_ext_camera.fov = 55.0
	_ext_camera.far = 1700.0
	_cab_root.add_child(_ext_camera)
	_ext_camera.look_at_from_position(Vector3(11.5, 6.2, -16.0), Vector3(0.0, 2.2, 16.0), Vector3.UP)

	# Detailed 3D Cab interior (desk, visor, pillars, animated throttle & brake levers)
	_cab_interior = Node3D.new()
	_cab_root.add_child(_cab_interior)
	var desk_mat := _mk_mat(Color(0.16, 0.18, 0.21), 0.55, 0.2)
	var panel_mat := _mk_mat(Color(0.10, 0.12, 0.14), 0.35, 0.25)
	var accent_mat := _mk_mat(Color(0.24, 0.28, 0.34), 0.45, 0.35)
	var lever_mat := _mk_mat(Color(0.82, 0.84, 0.86), 0.25, 0.7)
	var grip_mat := _mk_mat(Color(0.12, 0.12, 0.12), 0.7, 0.05)

	var add_cbox := func(parent: Node3D, sz: Vector3, pos: Vector3, mat: Material, rot_deg: Vector3 = Vector3.ZERO) -> MeshInstance3D:
		var m := MeshInstance3D.new()
		var bm := BoxMesh.new()
		bm.size = sz
		bm.material = mat
		m.mesh = bm
		m.position = pos
		m.rotation_degrees = rot_deg
		parent.add_child(m)
		return m

	# Main console desk & angled meter hood
	add_cbox.call(_cab_interior, Vector3(2.9, 0.52, 0.95), Vector3(0.0, 1.78, -1.20), desk_mat)
	add_cbox.call(_cab_interior, Vector3(1.15, 0.24, 0.45), Vector3(-0.35, 2.08, -1.32), panel_mat, Vector3(-22, 0, 0))
	# Windshield frame pillars + top header + center mullion
	for px in [-1.42, 1.42]:
		add_cbox.call(_cab_interior, Vector3(0.14, 1.75, 0.16), Vector3(px, 2.75, -1.35), desk_mat)
	add_cbox.call(_cab_interior, Vector3(0.07, 1.65, 0.10), Vector3(0.45, 2.75, -1.38), accent_mat)
	add_cbox.call(_cab_interior, Vector3(3.0, 0.22, 0.35), Vector3(0.0, 3.55, -1.25), desk_mat)

	# Animated Master Controller (Throttle) & Brake Handles
	_throttle_lever = Node3D.new()
	_throttle_lever.position = Vector3(-0.78, 2.05, -1.05)
	_cab_interior.add_child(_throttle_lever)
	add_cbox.call(_throttle_lever, Vector3(0.04, 0.22, 0.04), Vector3(0, 0.10, 0), lever_mat)
	add_cbox.call(_throttle_lever, Vector3(0.16, 0.045, 0.045), Vector3(0, 0.22, 0), grip_mat)

	_brake_lever = Node3D.new()
	_brake_lever.position = Vector3(0.08, 2.05, -1.05)
	_cab_interior.add_child(_brake_lever)
	add_cbox.call(_brake_lever, Vector3(0.04, 0.22, 0.04), Vector3(0, 0.10, 0), lever_mat)
	add_cbox.call(_brake_lever, Vector3(0.16, 0.045, 0.045), Vector3(0, 0.22, 0), _mk_mat(Color(0.68, 0.18, 0.15), 0.45, 0.1))

func _track_x(s_m: float) -> float:
	return 28.0 * sin(s_m / 900.0) + 12.0 * sin(s_m / 380.0)

func _track_pos(s_m: float) -> Vector3:
	return Vector3(_track_x(s_m), 0.0, -s_m)

func _is_tunnel_tile(tile_idx: int) -> bool:
	return tile_idx in [7, 8, 11, 14, 72, 73, 74] # Yokosuka hills + Tokyo underground approach

func _is_urban_tile(tile_idx: int) -> bool:
	return (tile_idx >= 18 and tile_idx <= 120) or tile_idx in [0, 5, 6, 10]

func _update_streamed_tiles(path_m: float) -> void:
	var min_idx := maxi(int(floor((path_m - BACKWARD_KEEP_M) / TILE_LEN_M)), -1)
	var max_idx := int(floor((path_m + FORWARD_LOAD_M) / TILE_LEN_M))

	var to_remove: Array = []
	for tidx in _active_tiles.keys():
		if tidx < min_idx or tidx > max_idx:
			to_remove.append(tidx)
	for tidx in to_remove:
		_active_tiles[tidx].queue_free()
		_active_tiles.erase(tidx)

	for tidx in range(min_idx, max_idx + 1):
		if not _active_tiles.has(tidx):
			var node := _build_tile_node(tidx)
			_tiles_root.add_child(node)
			_active_tiles[tidx] = node

	if _active_tiles.size() > _max_active_tiles:
		_max_active_tiles = _active_tiles.size()

func _add_box_rot(parent: Node3D, sz: Vector3, pos: Vector3, yaw: float, mat: Material) -> void:
	var mi := MeshInstance3D.new()
	var bm := BoxMesh.new()
	bm.size = sz
	bm.material = mat
	mi.mesh = bm
	mi.position = pos
	mi.rotation.y = yaw
	parent.add_child(mi)

func _build_tile_node(tile_idx: int) -> Node3D:
	var root := Node3D.new()
	root.name = "Tile_%d" % tile_idx
	var s0 := float(tile_idx) * TILE_LEN_M
	var is_tunnel := _is_tunnel_tile(tile_idx)
	var is_urban := _is_urban_tile(tile_idx)

	var seg_len := 100.0
	for k in range(5):
		var p_a := _track_pos(s0 + float(k) * seg_len)
		var p_b := _track_pos(s0 + float(k + 1) * seg_len)
		var mid := (p_a + p_b) * 0.5
		var dir := (p_b - p_a).normalized()
		var yaw := atan2(-dir.x, -dir.z)
		var right := Vector3(cos(yaw), 0.0, -sin(yaw))

		# Wide terrain flank
		var gmat := _mat_tunnel if is_tunnel else (_mat_urban_ground if is_urban else _mat_grass)
		_add_box_rot(root, Vector3(220.0, 0.3, seg_len + 0.6), Vector3(mid.x, -0.45, mid.z), yaw, gmat)

		# Double-track ballast bed + rails + PC sleepers
		_add_box_rot(root, Vector3(8.6, 0.34, seg_len + 0.4), Vector3(mid.x, -0.17, mid.z) + right * (TRACK_SPACING_M * 0.5), yaw, _mat_ballast)
		for trk_off in [0.0, TRACK_SPACING_M]:
			for rx in [-0.533, 0.533]:
				_add_box_rot(root, Vector3(0.08, 0.14, seg_len + 0.2), Vector3(mid.x, 0.07, mid.z) + right * (trk_off + rx), yaw, _mat_rail)
		# Periodic concrete sleepers (every 50m for crisp rhythm & high FPS on Intel GPU)
		for sl in [0, 50]:
			var sp := p_a.lerp(p_b, float(sl) / 100.0)
			_add_box_rot(root, Vector3(2.2, 0.06, 0.28), Vector3(sp.x, 0.01, sp.z), yaw, _mat_sleeper)
			_add_box_rot(root, Vector3(2.2, 0.06, 0.28), Vector3(sp.x, 0.01, sp.z) + right * TRACK_SPACING_M, yaw, _mat_sleeper)

		if is_tunnel:
			# Double-track tunnel walls, arched ceiling, and interior lighting strip
			_add_box_rot(root, Vector3(0.7, 6.8, seg_len + 0.4), Vector3(mid.x, 3.3, mid.z) + right * -3.4, yaw, _mat_tunnel)
			_add_box_rot(root, Vector3(0.7, 6.8, seg_len + 0.4), Vector3(mid.x, 3.3, mid.z) + right * (TRACK_SPACING_M + 3.4), yaw, _mat_tunnel)
			_add_box_rot(root, Vector3(11.4, 0.7, seg_len + 0.4), Vector3(mid.x, 6.8, mid.z) + right * (TRACK_SPACING_M * 0.5), yaw, _mat_tunnel)
			_add_box_rot(root, Vector3(0.18, 0.12, 3.2), Vector3(mid.x, 6.3, mid.z) + right * (TRACK_SPACING_M * 0.5), yaw, _mat_tunnel_lamp)
		else:
			# Overhead portal gantry (left/right poles + crossbeam + contact wire)
			_add_box_rot(root, Vector3(0.28, 6.8, 0.28), Vector3(p_a.x, 3.4, p_a.z) + right * -2.9, yaw, _mat_pole)
			_add_box_rot(root, Vector3(0.28, 6.8, 0.28), Vector3(p_a.x, 3.4, p_a.z) + right * (TRACK_SPACING_M + 2.9), yaw, _mat_pole)
			_add_box_rot(root, Vector3(TRACK_SPACING_M + 6.2, 0.28, 0.24), Vector3(p_a.x, 6.4, p_a.z) + right * (TRACK_SPACING_M * 0.5), yaw, _mat_pole)
			# Contact wires along both tracks
			_add_box_rot(root, Vector3(0.03, 0.03, seg_len + 0.2), Vector3(mid.x, 5.25, mid.z), yaw, _mat_wire)
			_add_box_rot(root, Vector3(0.03, 0.03, seg_len + 0.2), Vector3(mid.x, 5.25, mid.z) + right * TRACK_SPACING_M, yaw, _mat_wire)

			# Wayside green signal mast every 250m
			if k == 0 or k == 2:
				_add_box_rot(root, Vector3(0.18, 4.4, 0.18), Vector3(p_a.x, 2.2, p_a.z) + right * -2.2, yaw, _mat_pole)
				_add_box_rot(root, Vector3(0.36, 0.95, 0.24), Vector3(p_a.x, 4.1, p_a.z) + right * -2.0, yaw, _mat_tunnel)
				_add_box_rot(root, Vector3(0.20, 0.20, 0.28), Vector3(p_a.x, 4.3, p_a.z) + right * -2.0, yaw, _mat_signal_green)

			# Deterministic scenery (buildings in urban zones, trees & houses in suburban/hill zones)
			var seed_val: int = abs(tile_idx * 31 + k * 17)
			for side_raw in [-1.0, 1.0]:
				var side: float = float(side_raw)
				var base_off: float = -15.0 if side < 0.0 else (TRACK_SPACING_M + 15.0)
				if is_urban:
					var bw: float = 8.0 + float((seed_val * 7 + (5 if side > 0.0 else 0)) % 10)
					var bh: float = 9.0 + float((seed_val * 13 + (11 if side > 0.0 else 0)) % 24)
					var bd: float = 14.0 + float((seed_val * 3) % 14)
					var bpos: Vector3 = Vector3(mid.x, bh * 0.5 - 0.3, mid.z) + right * (base_off + side * (bw * 0.5 + 3.0))
					var bmat: StandardMaterial3D = _mat_bldg_list[(seed_val + (1 if side > 0.0 else 0)) % _mat_bldg_list.size()]
					_add_box_rot(root, Vector3(bw, bh, bd), bpos, yaw, bmat)
					_add_box_rot(root, Vector3(bw + 0.1, bh * 0.65, bd * 0.82), bpos + Vector3(0, 0.8, 0), yaw, _mat_bldg_win)
				else:
					# Trees + occasional suburban house
					for t_i in range(2):
						var t_off: float = base_off + side * (4.0 + float((seed_val + t_i * 9) % 22))
						var t_z: Vector3 = p_a.lerp(p_b, 0.25 + 0.5 * float(t_i))
						var tpos: Vector3 = Vector3(t_z.x, 0.0, t_z.z) + right * t_off
						_add_box_rot(root, Vector3(0.55, 3.2, 0.55), tpos + Vector3(0, 1.5, 0), yaw, _mat_trunk)
						var crown_mat: StandardMaterial3D = _mat_foliage_a if (t_i % 2 == 0) else _mat_foliage_b
						_add_box_rot(root, Vector3(3.8, 3.6, 3.8), tpos + Vector3(0, 4.4, 0), yaw, crown_mat)
					if (seed_val + k) % 3 == 0:
						var hpos: Vector3 = Vector3(mid.x, 2.8, mid.z) + right * (base_off + side * 12.0)
						_add_box_rot(root, Vector3(7.5, 5.8, 9.0), hpos, yaw, _mat_bldg_list[seed_val % _mat_bldg_list.size()])

	# Station platforms with canopy roof, yellow tactile strip, 3D station signboard, stop marker
	for st in _stations:
		var dm: float = float(st["distanceM"])
		if dm >= s0 and dm < s0 + TILE_LEN_M:
			var sp := _track_pos(dm)
			var sp2 := _track_pos(dm + 10.0)
			var sdir := (sp2 - sp).normalized()
			var syaw := atan2(-sdir.x, -sdir.z)
			var sright := Vector3(cos(syaw), 0.0, -sin(syaw))

			var plat_center := Vector3(sp.x, 0.55, sp.z + 100.0) + sright * -4.2
			_add_box_rot(root, Vector3(5.6, 1.1, 220.0), plat_center, syaw, _mat_plat)
			_add_box_rot(root, Vector3(0.32, 1.12, 220.0), plat_center + sright * 2.25, syaw, _mat_yellow_line)
			# Platform canopy roof & pillars
			_add_box_rot(root, Vector3(5.2, 0.24, 160.0), plat_center + Vector3(0, 3.85, 0), syaw, _mat_roof)
			for p_off in [-60.0, -20.0, 20.0, 60.0]:
				_add_box_rot(root, Vector3(0.28, 3.6, 0.28), plat_center + Vector3(0, 2.1, p_off), syaw, _mat_pole)
			# 3D Station Name Signboard
			var sign_lbl := Label3D.new()
			sign_lbl.text = String(st["name"])
			sign_lbl.font_size = 96
			sign_lbl.modulate = Color(0.98, 0.98, 1.0)
			sign_lbl.outline_size = 12
			sign_lbl.position = Vector3(sp.x, 3.4, sp.z + 18.0) + sright * -3.6
			sign_lbl.rotation.y = syaw
			root.add_child(sign_lbl)
			# Stop target board
			_add_box_rot(root, Vector3(0.55, 1.65, 0.16), Vector3(sp.x, 1.45, sp.z) + sright * 2.1, syaw, _mat_stop_marker)

	return root

func _update_camera_on_track(path_m: float) -> void:
	var p0 := _track_pos(path_m)
	var p1 := _track_pos(path_m + 8.0)
	var dir := (p1 - p0).normalized()
	_cab_root.position = p0
	_cab_root.rotation.y = atan2(-dir.x, -dir.z)
	_horizon_hills.position = Vector3(p0.x, 0.0, p0.z)

func _unhandled_input(event: InputEvent) -> void:
	if _autotest or _sim == null:
		return
	if event is InputEventKey and event.pressed and not event.echo:
		match event.keycode:
			KEY_A:
				_atc_mode = not _atc_mode
				_sim.call("set_signal_mode", _atc_mode, _atc_mode, 20.0)
			KEY_V:
				_external_view = not _external_view
				_cab_camera.current = not _external_view
				_ext_camera.current = _external_view
				_cab_interior.visible = not _external_view
				if _train_visual != null:
					_train_visual.visible = _external_view
			KEY_G:
				get_tree().change_scene_to_file("res://scenes/Gallery.tscn")
			KEY_TAB:
				_load_preset(_preset_idx + 1)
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
		print("OTG1/M4: Saved %s.png" % sname)

func _process(delta: float) -> void:
	if _sim == null or _autotest_done:
		return

	if not _pending_shot.is_empty():
		_capture_pending_shot()
		if _shot_flags.has("m4_shot_completed"):
			var fst: Dictionary = JSON.parse_string(_sim.call("get_state_json"))
			_finish_autotest(fst)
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
		var sub_iters := 55 if state.get("phase", "") == "Running" else 6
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

	# Animate cab levers
	_throttle_lever.rotation_degrees.x = lerpf(0.0, 42.0, _throttle)
	_brake_lever.rotation_degrees.x = lerpf(0.0, -45.0, _brake)

	# Rebuild 3D formation if car count changed (e.g. Zushi / Sakura 11 -> 15 join!)
	var cc := int(state.get("carCount", 11))
	if cc != _last_car_count:
		_rebuild_train_visual(cc, ROUTE_PRESETS[_preset_idx]["series"])

	var path_m: float = float(state.get("pathM", 0.0))
	_update_streamed_tiles(path_m)
	_update_camera_on_track(path_m)
	_hud.call("apply_state", state, _throttle, _brake)

	if _autotest:
		if _frames == 12:
			_save_shot("m4_shot1_cab_scenery")
		if _frames == 28 and not _shot_flags.has("m4_shot2_ext_train"):
			# Briefly switch to exterior view to capture 3D train + scenery
			_external_view = true
			_cab_camera.current = false
			_ext_camera.current = true
			_cab_interior.visible = false
			if _train_visual != null:
				_train_visual.visible = true
			_save_shot("m4_shot2_ext_train")
		elif _frames == 32 and _external_view:
			_external_view = false
			_cab_camera.current = true
			_ext_camera.current = false
			_cab_interior.visible = true
			if _train_visual != null:
				_train_visual.visible = false
		var dc: Dictionary = state.get("doorCut", {})
		if dc.get("active", false) and not _shot_flags.has("m4_shot3_taura_station"):
			_save_shot("m4_shot3_taura_station")
		var ph: String = state.get("phase", "")
		if ph == "Completed" or ph == "Failed" or _frames >= _bench_frames:
			_save_shot("m4_shot_completed")

func _finish_autotest(state: Dictionary) -> void:
	_autotest_done = true
	var elapsed_s := maxf(0.001, float(Time.get_ticks_usec() - _start_us) / 1000000.0)
	var avg_fps := float(_frames) / elapsed_s
	var sorted := _intervals_ms.duplicate()
	sorted.sort()
	var p95: float = float(sorted[clampi(int(ceil(0.95 * sorted.size())) - 1, 0, sorted.size() - 1)]) if sorted.size() > 0 else 0.0
	var p99: float = float(sorted[clampi(int(ceil(0.99 * sorted.size())) - 1, 0, sorted.size() - 1)]) if sorted.size() > 0 else 0.0

	var summary := (
		"preset=%s\nphase=%s\nticks=%d\npath_m=%.2f\ncar_count=%d\nstop_count=%d\nautocut_count=%d\njoin_success_count=%d\nmax_active_tiles=%d\nframes=%d\nelapsed_s=%.3f\navg_fps=%.2f\np95_ms=%.3f\np99_ms=%.3f\ngpu=%s\n"
	) % [
		ROUTE_PRESETS[_preset_idx]["service"],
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
		var sf := FileAccess.open(_out_dir.path_join("m4_summary.txt"), FileAccess.WRITE)
		if sf != null:
			sf.store_string(summary)
			sf.close()
	print("OTM4: Autotest finished:\n" + summary)
	get_tree().quit(0 if state.get("phase", "") == "Completed" else 12)
