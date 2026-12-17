extends CanvasLayer

# Common Read-Only Digital HUD (OTView / DATA_SCHEMA.md)
# Zero write-back to simulation state; seek bars are strictly display-only.

var _speed_lbl: Label
var _route_lbl: Label
var _next_lbl: Label
var _leg_bar: ProgressBar
var _route_bar: ProgressBar
var _limit_lbl: Label
var _atc_lbl: Label
var _preview_lbl: Label
var _formation_lbl: Label
var _event_banner: PanelContainer
var _event_lbl: Label
var _join_bar: ProgressBar

func _ready() -> void:
	# Bottom-left digital speed & formation panel
	var bl := PanelContainer.new()
	bl.position = Vector2(20, 560)
	bl.size = Vector2(360, 140)
	bl.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(bl)

	var bl_v := VBoxContainer.new()
	bl_v.mouse_filter = Control.MOUSE_FILTER_IGNORE
	bl.add_child(bl_v)

	_speed_lbl = Label.new()
	_speed_lbl.add_theme_font_size_override("font_size", 42)
	_speed_lbl.text = "0 km/h"
	bl_v.add_child(_speed_lbl)

	_formation_lbl = Label.new()
	_formation_lbl.add_theme_font_size_override("font_size", 16)
	_formation_lbl.text = "編成: 11両"
	bl_v.add_child(_formation_lbl)

	# Top bar: next station, leg seek bar (display-only), route progress bar (display-only)
	var top := PanelContainer.new()
	top.position = Vector2(20, 12)
	top.size = Vector2(1240, 114)
	top.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(top)

	var top_v := VBoxContainer.new()
	top_v.mouse_filter = Control.MOUSE_FILTER_IGNORE
	top.add_child(top_v)

	_route_lbl = Label.new()
	_route_lbl.add_theme_font_size_override("font_size", 14)
	_route_lbl.add_theme_color_override("font_color", Color(0.80, 0.88, 0.98))
	_route_lbl.text = "系統: ---  |  [Tab] 系統切替  [V] 視点切替  [G] 展示室  [A] ATC切替"
	top_v.add_child(_route_lbl)

	_next_lbl = Label.new()
	_next_lbl.add_theme_font_size_override("font_size", 22)
	_next_lbl.text = "次駅: ---"
	top_v.add_child(_next_lbl)

	_leg_bar = ProgressBar.new()
	_leg_bar.min_value = 0.0
	_leg_bar.max_value = 1.0
	_leg_bar.show_percentage = false
	_leg_bar.custom_minimum_size = Vector2(1200, 14)
	_leg_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	top_v.add_child(_leg_bar)

	_route_bar = ProgressBar.new()
	_route_bar.min_value = 0.0
	_route_bar.max_value = 1.0
	_route_bar.show_percentage = false
	_route_bar.custom_minimum_size = Vector2(1200, 10)
	_route_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	top_v.add_child(_route_bar)

	# Bottom-right: speed limit (white circle), ATC command (blue diamond), speed preview
	var br := PanelContainer.new()
	br.position = Vector2(880, 540)
	br.size = Vector2(380, 160)
	br.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(br)

	var br_v := VBoxContainer.new()
	br_v.mouse_filter = Control.MOUSE_FILTER_IGNORE
	br.add_child(br_v)

	_limit_lbl = Label.new()
	_limit_lbl.add_theme_font_size_override("font_size", 24)
	_limit_lbl.text = "○ 制限 -- km/h"
	br_v.add_child(_limit_lbl)

	_atc_lbl = Label.new()
	_atc_lbl.add_theme_font_size_override("font_size", 24)
	_atc_lbl.add_theme_color_override("font_color", Color(0.35, 0.78, 1.0))
	_atc_lbl.visible = false
	br_v.add_child(_atc_lbl)

	_preview_lbl = Label.new()
	_preview_lbl.add_theme_font_size_override("font_size", 20)
	_preview_lbl.add_theme_color_override("font_color", Color(1.0, 0.85, 0.30))
	_preview_lbl.visible = false
	br_v.add_child(_preview_lbl)

	# Center event banner (Taura AutoCut / Zushi RhythmJoin)
	_event_banner = PanelContainer.new()
	_event_banner.position = Vector2(340, 140)
	_event_banner.size = Vector2(600, 96)
	_event_banner.visible = false
	_event_banner.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_event_banner)

	var ev_v := VBoxContainer.new()
	ev_v.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_event_banner.add_child(ev_v)

	_event_lbl = Label.new()
	_event_lbl.add_theme_font_size_override("font_size", 22)
	_event_lbl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	ev_v.add_child(_event_lbl)

	_join_bar = ProgressBar.new()
	_join_bar.min_value = 0.0
	_join_bar.max_value = 1.0
	_join_bar.show_percentage = false
	_join_bar.visible = false
	_join_bar.mouse_filter = Control.MOUSE_FILTER_IGNORE
	ev_v.add_child(_join_bar)

func set_route_label(route_text: String) -> void:
	if _route_lbl != null:
		_route_lbl.text = "%s  |  [Tab] 系統切替  [V] 視点切替  [G] 展示室  [A] ATC切替" % route_text

func apply_state(state: Dictionary, throttle: float, brake: float) -> void:
	var hud: Dictionary = state.get("hud", {})
	_speed_lbl.text = "%d km/h" % int(hud.get("speedKmh", 0))
	_formation_lbl.text = "編成: %d両 (Gen %d) | %s | P:%.0f%% B:%.0f%%" % [
		int(state.get("carCount", 0)),
		int(state.get("generation", 0)),
		String(state.get("phase", "")),
		throttle * 100.0,
		brake * 100.0
	]

	var next_st = hud.get("nextStation", null)
	var rem_m = hud.get("remainingM", null)
	if next_st == null or rem_m == null:
		_next_lbl.text = "終着駅 到着完了（全区間 100%）"
	else:
		_next_lbl.text = "次駅: %s  残 %.0f m   |   全区間 %.1f%%" % [
			String(next_st), float(rem_m), float(hud.get("routeRatio", 0.0)) * 100.0
		]

	_leg_bar.value = float(hud.get("legRatio", 0.0))
	_route_bar.value = float(hud.get("routeRatio", 0.0))

	var lim = hud.get("limitKmh", null)
	_limit_lbl.text = "○ %s %s" % [String(hud.get("limitLabel", "制限")), ("-- km/h" if lim == null else "%d km/h" % int(lim))]

	var show_atc: bool = bool(hud.get("showAtc", false))
	_atc_lbl.visible = show_atc
	if show_atc:
		var cmd = hud.get("commandKmh", null)
		_atc_lbl.text = "◆ %s %s" % [String(hud.get("commandLabel", "指示")), ("--" if cmd == null else "%d km/h" % int(cmd))]

	var show_prev: bool = bool(hud.get("showPreview", false))
	_preview_lbl.visible = show_prev
	if show_prev:
		_preview_lbl.text = "予告: %.0f m先 %d km/h" % [
			float(hud.get("previewRemainingM", 0.0)),
			int(hud.get("previewLimitKmh", 0))
		]

	var dc: Dictionary = state.get("doorCut", {})
	var jp: Dictionary = state.get("joinPrompt", {})
	if bool(jp.get("active", false)):
		_event_banner.visible = true
		_join_bar.visible = true
		var el := float(jp.get("elapsedTicks", 0))
		var tgt := maxf(1.0, float(jp.get("targetTick", 120)))
		_join_bar.value = clampf(el / (tgt * 1.25), 0.0, 1.0)
		_event_lbl.text = "連結ミニゲーム [Space] (%d / %d tick ±%d)" % [
			int(el), int(tgt), int(jp.get("halfWindowTicks", 6))
		]
	elif bool(dc.get("active", false)):
		_event_banner.visible = true
		_join_bar.visible = false
		_event_lbl.text = "田浦ドアカット自動演出中（Car %d / %s）" % [
			int(dc.get("carIndex", 0)), String(dc.get("doorGroup", ""))
		]
	else:
		_event_banner.visible = false
		_join_bar.visible = false
