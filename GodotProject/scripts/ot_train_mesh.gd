class_name OTTrainMesh
extends RefCounted

# Original procedural 3D train car generator (no official operator/train logos).
# Preserves authentic prototype proportions & color schemes for 113, E217, and E235-1000.
# 1 unit = 1 meter. Car length = 19.6m (20m pitch with 0.4m gangway gap).

static func _make_mat(col: Color, rough: float = 0.45, metal: float = 0.05) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = col
	m.roughness = rough
	m.metallic = metal
	return m

static func _add_box(parent: Node3D, sz: Vector3, pos: Vector3, mat: Material) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var bm := BoxMesh.new()
	bm.size = sz
	bm.material = mat
	mi.mesh = bm
	mi.position = pos
	parent.add_child(mi)
	return mi

static func build_car(series: String, is_lead: bool = false, is_tail: bool = false, has_panto: bool = false) -> Node3D:
	var car := Node3D.new()
	car.name = "Car_%s" % series

	var length := 19.4
	var width := 2.95
	var height := 2.85
	var floor_y := 1.15

	var dark_mat := _make_mat(Color(0.14, 0.15, 0.17), 0.75, 0.1)
	var roof_mat := _make_mat(Color(0.55, 0.57, 0.60), 0.65, 0.1)
	var glass_mat := _make_mat(Color(0.10, 0.16, 0.22), 0.12, 0.25)
	var light_mat := _make_mat(Color(0.98, 0.96, 0.82), 0.2, 0.0)
	light_mat.emission_enabled = true
	light_mat.emission = Color(0.98, 0.94, 0.78)
	light_mat.emission_energy_multiplier = 1.4
	var tail_mat := _make_mat(Color(0.90, 0.12, 0.12), 0.2, 0.0)
	tail_mat.emission_enabled = true
	tail_mat.emission = Color(0.90, 0.12, 0.12)
	tail_mat.emission_energy_multiplier = 1.2

	# Palette per series (no official logos)
	var cream := Color(0.91, 0.87, 0.74)       # Cream #1 (Yokosuka cream)
	var deep_blue := Color(0.09, 0.22, 0.42)   # Blue #15 (Yokosuka navy)
	var stainless := Color(0.76, 0.79, 0.83)   # Brushed stainless steel
	var e235_blue := Color(0.10, 0.28, 0.56)

	var body_mat: StandardMaterial3D
	var lower_band_mat: StandardMaterial3D
	var upper_band_mat: StandardMaterial3D

	if series == "113":
		# 113 Series Yokosuka livery: Cream window belt, Blue #15 top & bottom
		body_mat = _make_mat(cream, 0.42, 0.06)
		lower_band_mat = _make_mat(deep_blue, 0.42, 0.08)
		upper_band_mat = _make_mat(deep_blue, 0.42, 0.08)
	elif series == "e235_1000":
		# E235-1000: Stainless body + bright Yokosuka blue & cream accents
		body_mat = _make_mat(stainless, 0.28, 0.55)
		lower_band_mat = _make_mat(e235_blue, 0.35, 0.12)
		upper_band_mat = _make_mat(cream, 0.38, 0.08)
	else:
		# E217: Stainless body + classic Yokosuka navy + cream horizontal stripes
		body_mat = _make_mat(stainless, 0.30, 0.50)
		lower_band_mat = _make_mat(deep_blue, 0.38, 0.10)
		upper_band_mat = _make_mat(cream, 0.38, 0.08)

	# Underframe & Bogies
	_add_box(car, Vector3(width - 0.35, 0.55, length - 0.8), Vector3(0, 0.82, 0), dark_mat)
	for bz in [-6.8, 6.8]:
		_add_box(car, Vector3(2.1, 0.52, 2.6), Vector3(0, 0.44, bz), dark_mat)

	# Main body shell
	_add_box(car, Vector3(width, height, length), Vector3(0, floor_y + height * 0.5, 0), body_mat)

	# Livery bands along both sides
	if series == "113":
		# Lower blue skirt band + upper blue header band
		_add_box(car, Vector3(width + 0.03, 0.95, length + 0.01), Vector3(0, floor_y + 0.48, 0), lower_band_mat)
		_add_box(car, Vector3(width + 0.03, 0.52, length + 0.01), Vector3(0, floor_y + height - 0.26, 0), upper_band_mat)
	else:
		# E217 / E235-1000: lower navy stripe + cream accent + upper roof stripe
		_add_box(car, Vector3(width + 0.03, 0.32, length + 0.01), Vector3(0, floor_y + 0.72, 0), lower_band_mat)
		_add_box(car, Vector3(width + 0.035, 0.12, length + 0.01), Vector3(0, floor_y + 0.94, 0), upper_band_mat)
		_add_box(car, Vector3(width + 0.03, 0.16, length + 0.01), Vector3(0, floor_y + height - 0.14, 0), lower_band_mat)

	# Side windows & doors (4 doors per side for E217/E235, 3 doors for 113)
	var door_count := 3 if series == "113" else 4
	var door_mat := _make_mat(Color(0.68, 0.71, 0.75), 0.35, 0.35)
	for i in range(door_count):
		var dz := lerpf(-length * 0.36, length * 0.36, float(i) / maxf(1.0, float(door_count - 1)))
		_add_box(car, Vector3(width + 0.04, 1.95, 1.32), Vector3(0, floor_y + 1.02, dz), door_mat)
		_add_box(car, Vector3(width + 0.05, 0.85, 0.92), Vector3(0, floor_y + 1.55, dz), glass_mat)
	# Continuous window band between doors
	_add_box(car, Vector3(width + 0.025, 0.92, length - 1.6), Vector3(0, floor_y + 1.65, 0), glass_mat)

	# Roof + AC units + optional pantograph
	_add_box(car, Vector3(width - 0.2, 0.22, length - 0.2), Vector3(0, floor_y + height + 0.11, 0), roof_mat)
	var ac_mat := _make_mat(Color(0.70, 0.72, 0.75), 0.45, 0.25)
	_add_box(car, Vector3(1.5, 0.34, 4.2), Vector3(0, floor_y + height + 0.34, 0), ac_mat)
	if has_panto:
		_add_box(car, Vector3(1.3, 0.12, 1.6), Vector3(0, floor_y + height + 0.32, -5.8), dark_mat)
		_add_box(car, Vector3(1.55, 0.08, 0.25), Vector3(0, floor_y + height + 0.92, -5.8), dark_mat)

	# Front / Tail cab detailing
	if is_lead or is_tail:
		var z_sign := -1.0 if is_lead else 1.0
		var z_face := z_sign * (length * 0.5 + 0.04)
		if series == "e235_1000":
			# Black face frame + vertical LED headlights + blue/cream bottom accent
			var black_face := _make_mat(Color(0.08, 0.09, 0.11), 0.25, 0.2)
			_add_box(car, Vector3(width - 0.08, height - 0.1, 0.12), Vector3(0, floor_y + height * 0.5, z_face), black_face)
			_add_box(car, Vector3(width - 0.25, 0.55, 0.15), Vector3(0, floor_y + 0.32, z_face), lower_band_mat)
			_add_box(car, Vector3(width - 0.25, 0.18, 0.16), Vector3(0, floor_y + 0.68, z_face), upper_band_mat)
			_add_box(car, Vector3(width - 0.45, 1.05, 0.15), Vector3(0, floor_y + 1.80, z_face), glass_mat)
		elif series == "e217":
			# High-cab FRP silver-white front + center gangway door + upper headlights
			var frp_mat := _make_mat(Color(0.84, 0.86, 0.89), 0.32, 0.15)
			_add_box(car, Vector3(width - 0.06, height - 0.06, 0.16), Vector3(0, floor_y + height * 0.5, z_face), frp_mat)
			_add_box(car, Vector3(width - 0.10, 0.34, 0.18), Vector3(0, floor_y + 0.72, z_face), lower_band_mat)
			_add_box(car, Vector3(width - 0.10, 0.14, 0.19), Vector3(0, floor_y + 0.94, z_face), upper_band_mat)
			_add_box(car, Vector3(width - 0.38, 0.95, 0.19), Vector3(0, floor_y + 1.82, z_face), glass_mat)
		else:
			# 113 Series classic Tokai/Yokosuka front with V-shaped cream/blue + central gangway
			_add_box(car, Vector3(width - 0.36, 0.88, 0.12), Vector3(0, floor_y + 1.78, z_face), glass_mat)
			_add_box(car, Vector3(0.75, 2.05, 0.10), Vector3(0, floor_y + 1.10, z_face), dark_mat)

		# Headlights / Taillights
		var lmat := light_mat if is_lead else tail_mat
		var ly := floor_y + (2.38 if series == "e217" else 0.75)
		for lx in [-0.95, 0.95]:
			_add_box(car, Vector3(0.28, 0.22, 0.22), Vector3(lx, ly, z_face), lmat)

	return car

static func build_formation(series_list: Array) -> Node3D:
	var root := Node3D.new()
	root.name = "TrainFormation"
	var n := series_list.size()
	for i in range(n):
		var s: String = String(series_list[i])
		var car := build_car(s, i == 0, i == n - 1, (i % 3 == 1))
		car.position = Vector3(0, 0, float(i) * 20.0)
		root.add_child(car)
	return root
