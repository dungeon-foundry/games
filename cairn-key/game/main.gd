extends Node3D

const Enemy = preload("res://trial.gd")
const Island = preload("res://island.gd")
const Run = preload("res://run.gd")
const Hud = preload("res://hud.gd")
var run := Run.new()
var choosing := true
var block_fire := false
var island := Island.new()
var camera := Camera3D.new()
var heroes := []
var shade: MeshInstance3D
var models := []
var shadows := []
var chest: MeshInstance3D
var opened: MeshInstance3D
var hud := Hud.new()
var paused := false
var choice := 0
var menu_held := false
var close_requested := false
var held := {}
var taps := {}
var clock := 0.0
var result_delay := 0.0

func _ready():
	if not OS.has_feature("web"):
		get_tree().auto_accept_quit = false
	preload("res://controls.gd").setup()
	add_child(island)
	for role in 3:
		heroes.append(island.explorer(role))
	shade = island.shadow()
	for kind in [Enemy.CRAB,Enemy.SQUID,Enemy.KING,Enemy.RAM,Enemy.CRAB]:
		models.append(island.opponent(kind))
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
	add_child(hud)
	place(Vector2.ZERO)

func surface(p: Vector2, height := 0.0) -> Vector3:
	var world := p.rotated(-PI/4)
	return Vector3(world.x,1+height,world.y)

func project(p: Vector2, height := 0.0) -> Vector2:
	return camera.unproject_position(surface(p,height))

func place(dir: Vector2):
	var center: Vector2 = Run.ROUTE[run.stage]
	if run.stage < Run.BOSS and run.enemies.is_empty():
		center = center.lerp(Run.ROUTE[run.stage+1],clampf((center.y-run.pos.y-4)/6,0,1))
	camera.position = surface(center,-0.15)+camera.basis.z*24
	shade.position = surface(run.pos,0.015)
	var hero = heroes[run.role]
	for model in heroes:
		model.visible = model == hero
	var bounce := absf(sin(clock*11))*0.16 if dir else 0.0
	# Orthographic depth offset keeps the hero visible behind the King.
	hero.position = surface(run.pos,bounce + (0.25 if run.roll>0 else 0.0))+camera.basis.z*3
	hero.rotation.z = sin(clock*18)*0.08 if dir else 0.0
	hero.rotation.z += -0.5*run.facing.x if run.roll>0 else 0.0
	hero.scale.y = 0.62 if run.roll>0 or run.hp==0 else 1.0
	chest.visible = not run.won
	opened.visible = run.won
	for i in models.size():
		models[i].visible = false
		shadows[i].visible = false
	for foe in run.enemies:
		var index: int = 4 if models[foe.kind].visible else foe.kind
		var body = models[index]
		var shadow = shadows[index]
		body.visible = true
		shadow.visible = true
		shadow.position = surface(foe.pos,0.02)
		body.position = surface(foe.pos,absf(sin(foe.phase*6))*0.12 + foe.flash)
		body.scale.y = 0.8 if foe.mode == Enemy.WINDUP else 1.0
		body.rotation.z = sin(foe.phase*30)*0.13 if foe.flash>0 else 0

func _notification(what):
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_WM_WINDOW_FOCUS_OUT:
		held.clear()
		taps.clear()
		if InputMap.has_action("guide"):
			Input.action_release("guide")
			Input.action_release("port_start")
	elif what == NOTIFICATION_WM_CLOSE_REQUEST and not OS.has_feature("web"):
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
			if code == KEY_F4 and event.alt_pressed:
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
	var axis := dir.y if paused else dir.x
	if dir.length() < 0.25:
		menu_held = false
	elif not menu_held and absf(axis) > 0.45:
		menu_held = true
		if paused:
			choice = 1-choice
		else:
			run.role = posmod(run.role+int(signf(axis)),3)
			place(Vector2.ZERO)
		return
	if accept:
		if paused:
			if choice == 1:
				get_tree().quit()
			paused = false
		else:
			choosing = false

func _process(delta):
	hud.queue_redraw()
	# Prefer ordered Enter edges. Some backends only deliver action state.
	if not OS.has_feature("web") and not taps.has("enter_event") and Input.is_action_just_pressed("port_start"):
		if Input.is_action_pressed("guide") or Input.is_action_just_pressed("guide"):
			close_requested = true
	if close_requested:
		close_requested = false
		taps.clear()
		get_tree().quit()
		return
	var fire := edge("fire")
	var accept := fire or edge("confirm")
	var firing := Input.is_action_pressed("fire")
	var back := edge("back")
	var pause := taps.has("start") or taps.has("pause") or (
		not taps.has("enter_event") and Input.is_action_just_pressed("pause"))
	var dir := Input.get_vector("west","east","north","south")
	if not dir:
		dir = Vector2(int(edge("east"))-int(edge("west")),int(edge("south"))-int(edge("north"))).normalized()
	taps.clear()
	# Only fire repeats while held. A fresh press can follow a release between frames.
	if not firing or fire:
		block_fire = firing and (paused or choosing or run.hp == 0 or run.won or pause)
	if pause or (paused and back):
		paused = not paused
		menu_held = dir.length() > 0.25
		choice = 0
		return
	if paused or choosing:
		menu(dir,accept)
		return
	delta = minf(delta,0.07)
	clock += delta
	if run.hp == 0 or run.won:
		result_delay = maxf(0,result_delay-delta)
		if accept and result_delay <= 0:
			choosing = run.won
			run = Run.new(run.role,0 if choosing else run.stage)
			menu_held = dir.length() > 0.25
			place(Vector2.ZERO)
		return
	if accept and run.can_open_chest():
		run.won = true
		result_delay = 0.55
	else:
		run.tick(delta,dir,accept or (firing and not block_fire),back)
		if run.hp == 0:
			result_delay = 0.35
	place(dir)
