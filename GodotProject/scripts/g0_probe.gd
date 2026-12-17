extends Node3D

var _camera: Camera3D
var _frames_presented: int = 0
var _target_frames: int = 310
var _out_dir: String = ""
var _start_us: int = 0
var _last_us: int = 0
var _intervals_ms: Array[float] = []
var _shot1_done: bool = false
var _shot2_done: bool = false
var _done: bool = false

func _ready() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg.begins_with("--out="):
			_out_dir = arg.substr(6)
		elif arg.begins_with("--frames="):
			_target_frames = clampi(int(arg.substr(9)), 300, 1000)

	if _out_dir.is_empty():
		_out_dir = ProjectSettings.globalize_path("user://probe")
	DirAccess.make_dir_recursive_absolute(_out_dir)

	# Simple ambient environment (no heavy sky/clouds)
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(0.12, 0.16, 0.22)
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.35, 0.38, 0.42)
	env.ambient_light_energy = 1.0
	var world_env := WorldEnvironment.new()
	world_env.environment = env
	add_child(world_env)

	# Single directional light
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-40.0, -35.0, 0.0)
	light.light_energy = 1.8
	light.shadow_enabled = false
	add_child(light)

	# 3 colored cubes (1 m scale)
	_spawn_cube(Vector3(-2.2, 0.0, -5.0), Vector3(1.2, 1.2, 1.2), Color(0.85, 0.20, 0.20))
	_spawn_cube(Vector3(0.0, 0.4, -6.0), Vector3(1.4, 1.8, 1.4), Color(0.20, 0.78, 0.30))
	_spawn_cube(Vector3(2.2, -0.2, -5.0), Vector3(1.2, 1.0, 1.6), Color(0.18, 0.48, 0.92))

	# Moving camera
	_camera = Camera3D.new()
	_camera.position = Vector3(-2.0, 1.0, 0.0)
	_camera.current = true
	add_child(_camera)
	_camera.look_at(Vector3(0.0, 0.1, -5.5), Vector3.UP)

	_start_us = Time.get_ticks_usec()
	_last_us = _start_us
	print("OTGodotProbe: Started gpu=%s driver=%s method=%s target_frames=%d" % [
		RenderingServer.get_video_adapter_name(),
		RenderingServer.get_current_rendering_driver_name(),
		RenderingServer.get_current_rendering_method(),
		_target_frames
	])

func _spawn_cube(pos: Vector3, sz: Vector3, col: Color) -> void:
	var mi := MeshInstance3D.new()
	var box := BoxMesh.new()
	box.size = sz
	var mat := StandardMaterial3D.new()
	mat.albedo_color = col
	mat.roughness = 0.5
	box.material = mat
	mi.mesh = box
	mi.position = pos
	add_child(mi)

func _process(_delta: float) -> void:
	if _done:
		return

	var now_us := Time.get_ticks_usec()
	var dt_ms := float(now_us - _last_us) / 1000.0
	_last_us = now_us

	if _frames_presented > 0:
		_intervals_ms.append(dt_ms)
	_frames_presented += 1

	var alpha := clampf(float(_frames_presented) / float(_target_frames), 0.0, 1.0)
	var cam_x := lerpf(-2.2, 2.2, alpha)
	var cam_y := 0.8 + 0.6 * sin(alpha * PI)
	_camera.position = Vector3(cam_x, cam_y, 0.0)
	_camera.look_at(Vector3(0.0, 0.1, -5.5), Vector3.UP)

	if not _shot1_done and _frames_presented == 30:
		_shot1_done = true
		var img := get_viewport().get_texture().get_image()
		if img != null:
			img.save_png(_out_dir.path_join("shot1_frame30.png"))
			print("OTGodotProbe: Saved shot1_frame30.png")
	elif not _shot2_done and _frames_presented == 240:
		_shot2_done = true
		var img := get_viewport().get_texture().get_image()
		if img != null:
			img.save_png(_out_dir.path_join("shot2_frame240.png"))
			print("OTGodotProbe: Saved shot2_frame240.png")
	elif _frames_presented >= _target_frames:
		_finish()

func _finish() -> void:
	_done = true
	var elapsed_s := maxf(0.001, float(Time.get_ticks_usec() - _start_us) / 1000000.0)
	var avg_fps := float(_frames_presented) / elapsed_s

	var sorted := _intervals_ms.duplicate()
	sorted.sort()
	var p95 := 0.0
	var p99 := 0.0
	var max_ms := 0.0
	if sorted.size() > 0:
		var i95 := clampi(int(ceil(0.95 * sorted.size())) - 1, 0, sorted.size() - 1)
		var i99 := clampi(int(ceil(0.99 * sorted.size())) - 1, 0, sorted.size() - 1)
		p95 = sorted[i95]
		p99 = sorted[i99]
		max_ms = sorted[sorted.size() - 1]

	var csv := FileAccess.open(_out_dir.path_join("frames.csv"), FileAccess.WRITE)
	if csv != null:
		csv.store_line("frame,interval_ms")
		for i in range(_intervals_ms.size()):
			csv.store_line("%d,%.3f" % [i + 1, _intervals_ms[i]])
		csv.close()

	var summary_text := (
		"engine=Godot %s\n" +
		"gpu=%s\n" +
		"driver=%s\n" +
		"method=%s\n" +
		"frames=%d\n" +
		"elapsed_s=%.3f\n" +
		"avg_fps=%.2f\n" +
		"p95_ms=%.3f\n" +
		"p99_ms=%.3f\n" +
		"max_ms=%.3f\n"
	) % [
		Engine.get_version_info().get("string", "4.x"),
		RenderingServer.get_video_adapter_name(),
		RenderingServer.get_current_rendering_driver_name(),
		RenderingServer.get_current_rendering_method(),
		_frames_presented,
		elapsed_s,
		avg_fps,
		p95,
		p99,
		max_ms
	]
	var sf := FileAccess.open(_out_dir.path_join("summary.txt"), FileAccess.WRITE)
	if sf != null:
		sf.store_string(summary_text)
		sf.close()

	print("OTGodotProbe: Completed %d frames in %.2fs (avg=%.2f fps, p95=%.2f ms, p99=%.2f ms)" % [
		_frames_presented, elapsed_s, avg_fps, p95, p99
	])
	get_tree().quit(0)
