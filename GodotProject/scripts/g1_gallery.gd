extends Node3D

const OTTrainMesh = preload("res://scripts/ot_train_mesh.gd")

# Minimal Rolling Stock Gallery (N11 / DATA_SCHEMA.md)
# Uses existing OTTrainMesh models only: select series, drag rotate, wheel zoom.
# Zero dedicated facility models, zero duplicated train assets.

const SERIES_LIST := ["113", "e217", "e235_1000"]
const SERIES_LABELS := {
	"113": "113系（横須賀色・スカ色）",
	"e217": "E217系（横須賀・総武快速線）",
	"e235_1000": "E235系1000番台（横須賀・総武快速線）"
}

var _idx: int = 1
var _pivot: Node3D
var _camera: Camera3D
var _yaw: float = 0.55
var _pitch: float = -0.22
var _dist: float = 16.0
var _dragging: bool = false
var _title_lbl: Label
var _shot_out: String = ""
var _frames: int = 0

func _ready() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--gallery-shot="):
			_shot_out = arg.substr(15)

	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(0.14, 0.17, 0.22)
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.55, 0.58, 0.62)
	env.ambient_light_energy = 1.1
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)

	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-42.0, -35.0, 0.0)
	light.light_energy = 1.6
	light.shadow_enabled = false
	add_child(light)

	_pivot = Node3D.new()
	add_child(_pivot)

	_camera = Camera3D.new()
	_camera.current = true
	add_child(_camera)

	# Minimal HUD overlay for selection & return
	var ui := CanvasLayer.new()
	add_child(ui)

	var panel := PanelContainer.new()
	panel.position = Vector2(20, 20)
	panel.size = Vector2(620, 92)
	ui.add_child(panel)

	var vb := VBoxContainer.new()
	panel.add_child(vb)

	_title_lbl = Label.new()
	_title_lbl.add_theme_font_size_override("font_size", 22)
	vb.add_child(_title_lbl)

	var hint := Label.new()
	hint.text = "[1] 113系  [2] E217系  [3] E235系1000番台  |  ドラッグ回転 / ホイール拡大縮小  |  [G] 運転へ戻る"
	vb.add_child(hint)

	_select_series(_idx)
	_update_camera()

func _select_series(new_idx: int) -> void:
	_idx = clampi(new_idx, 0, SERIES_LIST.size() - 1)
	for c in _pivot.get_children():
		c.queue_free()
	var s: String = SERIES_LIST[_idx]
	var car := OTTrainMesh.build_car(s, true, false, true)
	_pivot.add_child(car)
	_title_lbl.text = "最小展示室: %s" % SERIES_LABELS[s]

func _update_camera() -> void:
	var offset := Vector3(
		_dist * cos(_pitch) * sin(_yaw),
		2.2 + _dist * sin(-_pitch),
		_dist * cos(_pitch) * cos(_yaw)
	)
	_camera.position = offset
	_camera.look_at(Vector3(0, 2.0, 0), Vector3.UP)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo:
		match event.keycode:
			KEY_1: _select_series(0)
			KEY_2: _select_series(1)
			KEY_3: _select_series(2)
			KEY_G, KEY_ESCAPE:
				get_tree().change_scene_to_file("res://scenes/G1Main.tscn")
	elif event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_LEFT:
			_dragging = event.pressed
		elif event.button_index == MOUSE_BUTTON_WHEEL_UP:
			_dist = clampf(_dist - 1.2, 6.0, 32.0)
			_update_camera()
		elif event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			_dist = clampf(_dist + 1.2, 6.0, 32.0)
			_update_camera()
	elif event is InputEventMouseMotion and _dragging:
		_yaw -= event.relative.x * 0.008
		_pitch = clampf(_pitch - event.relative.y * 0.006, -0.75, 0.15)
		_update_camera()

func _process(_delta: float) -> void:
	_frames += 1
	if not _shot_out.is_empty():
		if _frames == 8:
			var img := get_viewport().get_texture().get_image()
			if img != null:
				img.save_png(_shot_out)
				print("OTGallery: Saved " + _shot_out)
			get_tree().quit(0)
