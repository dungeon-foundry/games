extends Node3D

const Enemy = preload("res://trial.gd")
const Island = preload("res://island.gd")
const Run = preload("res://run.gd")
const Save = preload("res://save.gd")
const Hud = preload("res://hud.gd")
var saves := Save.new()
var run: Run
var island := Island.new()
var camera := Camera3D.new()
var hero: MeshInstance3D
var blade: MeshInstance3D
var shade: MeshInstance3D
var models := []
var shadows := []
var chest: MeshInstance3D
var opened: MeshInstance3D
var hud := Hud.new()
var paused := false
var choice := 0
var menu_held := false
var unsaved := false
var quit_anyway := false
var close_requested := false
var close_failed := false
var held := {}
var taps := {}
var clock := 0.0
var result_delay := 0.0

func _ready():
	if not OS.has_feature("web"):
		get_tree().auto_accept_quit = false
	preload("res://controls.gd").setup()
	add_child(island)
	hero = island.explorer()
	blade = island.sword()
	shade = island.shadow()
	for i in 3:
		models.append(island.opponent(i))
		shadows.append(island.shadow())
	shadows[Enemy.KING].scale = Vector3.ONE*1.85
	chest = island.chest(false)
	opened = island.chest(true)
	chest.position = surface(Run.CHEST)
	opened.position = chest.position
	add_child(camera)
	camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	camera.size = 13.35
	camera.rotation_degrees = Vector3(-46,45,0)
	camera.position = Vector3.UP*0.85 + camera.basis.z*24
	add_child(hud)
	run = saves.restore()
	unsaved = saves.locked
	if not run:
		run = Run.new()
		if not unsaved:
			checkpoint()
	place(Vector2.ZERO)

func checkpoint() -> bool:
	unsaved = not saves.store(run)
	if not unsaved:
		close_failed = false
	return not unsaved

func surface(p: Vector2, height := 0.0) -> Vector3:
	var world := p.rotated(-PI/4)
	return Vector3(world.x,1+height,world.y)

func project(p: Vector2, height := 0.0) -> Vector2:
	return camera.unproject_position(surface(p,height))

func place(dir: Vector2):
	shade.position = surface(run.pos,0.015)
	var bounce := absf(sin(clock*11))*0.16 if dir else 0.0
	hero.position = surface(run.pos,bounce + (0.25 if run.roll>0 else 0.0))
	hero.rotation.z = sin(clock*18)*0.08 if dir else 0.0
	hero.rotation.z += -0.5*run.facing.x if run.roll>0 else 0.0
	hero.scale.y = 0.62 if run.roll>0 or run.hp==0 else 1.0
	blade.visible = run.swing <= 0 and run.roll <= 0
	blade.transform = hero.transform
	chest.visible = run.stage != 4
	opened.visible = not chest.visible
	for i in 3:
		models[i].visible = false
		shadows[i].visible = false
	for foe in run.enemies:
		var body = models[foe.kind]
		var shadow = shadows[foe.kind]
		body.visible = true
		shadow.visible = true
		shadow.position = surface(foe.pos,0.02)
		body.position = surface(foe.pos,absf(sin(foe.phase*6))*0.12 + foe.flash)
		body.scale.y = 0.8 if foe.mode == Enemy.WINDUP else 1.0
		body.rotation.z = sin(foe.phase*30)*0.13 if foe.flash>0 else 0

func advance():
	var old := run
	run = Run.new(old.stage+1)
	run.burst = old.burst
	run.burst_time = old.burst_time
	if run.stage == 3:
		run.pos = old.pos
	run.celebration = 1.25
	if run.stage == 4:
		result_delay = 0.55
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
	for action in ["fire","back","shoot","pause","west","east","north","south"]:
		if event.is_action_pressed(action):
			taps[action] = true

func edge(action: String) -> bool:
	# The web bridge calls action_press without generating native events.
	return taps.has(action) or Input.is_action_just_pressed(action)

func menu(dir: Vector2, accept: bool):
	if dir.length() < 0.25:
		menu_held = false
	elif not menu_held and absf(dir.y) > 0.45:
		choice = posmod(choice + int(signf(dir.y)), 2)
		menu_held = true
		quit_anyway = false
		return
	if not accept:
		return
	if choice == 0:
		paused = false
	elif quit_anyway or checkpoint():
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
	var shoot := edge("shoot")
	var pause := taps.has("start") or taps.has("pause") or (
		not taps.has("enter_event") and Input.is_action_just_pressed("pause"))
	var dir := Input.get_vector("west","east","north","south")
	if not dir:
		dir = Vector2(int(edge("east"))-int(edge("west")),int(edge("south"))-int(edge("north"))).normalized()
	taps.clear()
	if pause or (paused and back):
		paused = not paused
		menu_held = dir.length() > 0.25
		quit_anyway = false
		choice = 0
		return
	if paused:
		menu(dir, accept)
		return
	delta = minf(delta,0.07)
	clock += delta
	if run.hp == 0 or run.stage == 4:
		result_delay = maxf(0,result_delay-delta)
		if accept and result_delay <= 0:
			if run.stage == 4:
				run = Run.new()
				checkpoint()
			else:
				run = Run.new(run.stage)
			place(Vector2.ZERO)
		return
	if accept and run.can_open_chest():
		advance()
	else:
		run.tick(delta,dir,accept,back,shoot)
		if run.hp == 0:
			result_delay = 0.35
		elif run.stage < 3 and run.enemies.is_empty():
			advance()
	place(dir)
