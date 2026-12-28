extends Node3D

const Trial = preload("res://trial.gd")
const Island = preload("res://island.gd")
const Run = preload("res://run.gd")
const Save = preload("res://save.gd")
const Hud = preload("res://hud.gd")
var saves := Save.new()
var run: Run
var island := Island.new()
var camera := Camera3D.new()
var hero: MeshInstance3D
var cursor: MeshInstance3D
var chest: MeshInstance3D
var opened: MeshInstance3D
var hud := Hud.new()
var target: Vector2i
var paused := false
var choice := 0
var menu_held := false
var unsaved := false
var quit_anyway := false
var close_requested := false
var close_failed := false
var held := {}
var taps := {}
var trial: Trial
var status := ""
var results := ""
var clock := 0.0
var effect := 0.0
var pickup := false
var action_pos := Vector2.ZERO
var idle_save := 0.0

func _ready():
	if not OS.has_feature("web"):
		get_tree().auto_accept_quit = false
	preload("res://controls.gd").setup()
	add_child(island)
	hero = island.explorer()
	cursor = island.cursor()
	chest = island.chest(false)
	opened = island.chest(true)
	chest.position = surface(Run.CHEST)
	opened.position = chest.position
	add_child(camera)
	camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	camera.size = 13.3
	camera.rotation_degrees = Vector3(-35,45,0)
	add_child(hud)
	run = saves.restore()
	unsaved = saves.locked
	if not run:
		run = Run.new()
		if not unsaved:
			checkpoint()
	show_run()

func checkpoint() -> bool:
	idle_save = 0.0
	unsaved = not saves.store(run)
	if not unsaved:
		close_failed = false
	return not unsaved

func surface(cell: Vector2i) -> Vector3:
	return Vector3(cell.x, island.height(cell), cell.y)

func show_run():
	trial = null
	status = ""
	results = ""
	island.cuts = run.cuts
	island.rebuild()
	target = run.target()
	place(run.pos)

func place(pos: Vector2):
	var y := island.height(Vector2i(pos.round()))
	var feet := Vector3(pos.x, y, pos.y)
	hero.position = feet
	camera.position = Vector3(pos.x*0.54, 1.75, pos.y*0.54) + camera.basis.z*24
	cursor.visible = (trial != null or not run.won) and (Run.diggable(target) or target == Run.CHEST)
	cursor.position = Vector3(target.x,island.heights.get(target,0)+0.04,target.y)
	chest.visible = trial != null or not run.won
	opened.visible = not chest.visible

func act():
	if run.won:
		if effect <= 0.0:
			run = Run.new()
			show_run()
			checkpoint()
		return
	pickup = false
	action_pos = camera.unproject_position(surface(target))
	if target == Run.CHEST:
		run.won = run.gems == 7
	elif Run.diggable(target):
		var before := run.gems
		island.toggle(target)
		run.collect(target)
		pickup = before != run.gems
	else:
		return
	effect = 0.7 if pickup or run.won else 0.35
	place(run.pos)
	if target != Run.CHEST or run.won:
		checkpoint()

func _notification(what):
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_WM_WINDOW_FOCUS_OUT:
		held.clear()
		taps.clear()
		if InputMap.has_action("guide"):
			Input.action_release("guide")
			Input.action_release("port_start")
	elif what == NOTIFICATION_WM_CLOSE_REQUEST and not OS.has_feature("web") and not close_failed:
		close_requested = true

func _input(event):
	if event is InputEventKey:
		# FRT repeats can arrive as ordinary presses. Keep both edges even
		# when the entire Guide + Start chord fits between two frames.
		var code = event.keycode
		if code == KEY_ENTER and not OS.has_feature("web"):
			taps["enter_event"] = true
		if not event.pressed:
			held.erase(code)
			return
		if event.echo or held.has(code):
			return
		held[code] = true
		if not OS.has_feature("web"):
			if code == KEY_F8:
				if held.has(KEY_ENTER) and taps.has("start"):
					close_requested = true
				return
			if code == KEY_ENTER:
				if held.has(KEY_F8):
					close_requested = true
				else:
					taps["start"] = true
				return
			if code == KEY_F4 and event.alt_pressed and not close_failed:
				close_requested = true
				return
	elif not event is InputEventJoypadButton:
		return
	for action in ["fire","back","pause","west","east","north","south"]:
		if event.is_action_pressed(action):
			taps[action] = true

func edge(action: String) -> bool:
	# The web bridge calls action_press without generating native events.
	return taps.has(action) or Input.is_action_just_pressed(action)

func menu(dir: Vector2, accept: bool):
	if dir.length() < 0.25:
		menu_held = false
	elif not menu_held and absf(dir.y) > 0.45:
		choice = posmod(choice + int(signf(dir.y)), 3)
		menu_held = true
		quit_anyway = false
		return
	if not accept:
		return
	match choice:
		0:
			paused = false
		1:
			paused = false
			island.cuts = {}
			island.rebuild()
			trial = Trial.new(false)
			status = "WALK"
		2:
			if quit_anyway or checkpoint():
				get_tree().quit()
			else:
				quit_anyway = true

func _process(delta):
	hud.queue_redraw()
	# Prefer ordered Enter edges. Some backends only deliver action state.
	if not OS.has_feature("web") and not taps.has("enter_event") and Input.is_action_just_pressed("port_start"):
		if Input.is_action_pressed("guide") or Input.is_action_just_pressed("guide"):
			close_requested = true
	if close_requested:
		close_requested = false
		taps.clear()
		quit_anyway = false
		close_failed = not checkpoint()
		if not close_failed:
			get_tree().quit()
		return
	var accept := edge("fire") or edge("confirm")
	var back := edge("back")
	var pause := taps.has("start") or taps.has("pause") or (
		not taps.has("enter_event") and Input.is_action_just_pressed("pause"))
	var dir := Input.get_vector("west","east","north","south")
	if not dir:
		dir = Vector2(int(edge("east"))-int(edge("west")),int(edge("south"))-int(edge("north"))).normalized()
	taps.clear()
	if not status.is_empty():
		if back or pause or (not trial and accept):
			show_run()
			paused = true
			menu_held = dir.length() > 0.25
		elif trial and trial.step(self):
			if not trial.editing and trial.valid:
				trial = Trial.new(true)
			else:
				trial = null
		return
	if pause or (paused and back):
		paused = not paused
		menu_held = dir.length() > 0.25
		quit_anyway = false
		choice = 0
		return
	if paused:
		menu(dir, accept)
		return
	clock += delta
	effect = maxf(0.0, effect-delta)
	if dir and not run.won:
		run.move(dir, minf(delta,0.07))
		target = run.target()
		place(run.pos)
		idle_save = 0.65
	elif idle_save > 0.0:
		idle_save -= delta
		if idle_save <= 0.0:
			checkpoint()
	if accept:
		act()
	if not run.won:
		hero.rotation.z = sin(clock*18)*0.08 if dir else 0.0
		hero.position.y = island.height(Vector2i(run.pos.round())) + (absf(sin(clock*9))*0.13 if dir else 0.0)
