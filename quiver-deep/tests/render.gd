extends SceneTree

var game
var failed := false
var captures := false
var cameras := {}
var peak := 0
var headless := DisplayServer.get_name() == "headless"
var frame: Signal

func _initialize():
	frame = process_frame if headless else RenderingServer.frame_post_draw
	call_deferred("test")

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func inject(event):
	Input.parse_input_event(event)
	Input.flush_buffered_events()
	if headless:
		await frame
	await frame

func key(code, pressed):
	var event := InputEventKey.new()
	event.keycode = code
	event.pressed = pressed
	await inject(event)

func pad(button, pressed):
	var event := InputEventJoypadButton.new()
	event.device = 0
	event.button_index = button
	event.pressed = pressed
	await inject(event)

func stick(value, axis = JOY_AXIS_LEFT_Y):
	var event := InputEventJoypadMotion.new()
	event.device = 0
	event.axis = axis
	event.axis_value = value
	await inject(event)

func capture(name):
	if captures and not headless:
		var img := root.get_texture().get_image()
		check(img.get_size() == Vector2i(320, 240), "viewport")
		img.resize(640, 480, Image.INTERPOLATE_NEAREST)
		check(img.save_png(ProjectSettings.globalize_path("res://../tests/work/" + name + ".png")) == OK, "capture")

func centered():
	check(game.camera + game.run.hero.round() == Vector2(160, 120), "center")
	check(game.camera.round() == game.camera, "pixel alignment")

func fire_taps():
	for i in 4:
		await key(KEY_C, true)
		await key(KEY_C, false)
		await create_timer(0.16).timeout

func test():
	captures = "--capture" in OS.get_cmdline_user_args()
	if captures and not headless:
		DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://../tests/work"))
	game = preload("res://main.tscn").instantiate()
	root.add_child(game)
	# Allow the window to finish taking focus before injecting inputs.
	await create_timer(0.5).timeout
	game.start(game.Run.new(7))
	await frame
	check(game.run.clock == 0, "safe opening")
	capture("opening")
	await key(KEY_C, true)
	var deadline := Time.get_ticks_msec() + 5000
	while game.run.chest == game.Run.HIDDEN and Time.get_ticks_msec() < deadline:
		await frame
	check(game.run.chest == game.Run.READY and not game.run.offers, "opening kill")
	var dir = game.run.hero.direction_to(game.run.map.chest)
	var toward = {Vector2.UP: KEY_W, Vector2.DOWN: KEY_S, Vector2.LEFT: KEY_A, Vector2.RIGHT: KEY_D}[dir]
	await key(toward, true)
	while not game.run.offers and Time.get_ticks_msec() < deadline:
		await frame
		centered()
	check(game.run.offers.size() == 3 and game.choice == -1, "walk into chest with fire held")
	if not game.run.offers:
		quit(1)
		return
	var frozen_clock = game.run.clock
	var first = game.run.offers.duplicate()
	await key(KEY_T, true)
	await key(KEY_T, false)
	await key(KEY_ENTER, true)
	await key(KEY_ENTER, false)
	check(game.run.clock == frozen_clock and game.run.offers == first and game.choice == -1, "full pause, latch, no reroll")
	await key(KEY_C, false)
	await key(toward, false)
	await fire_taps()
	check(game.choice == -1 and game.run.offers == first, "rapid taps cannot choose")
	await pad(JOY_BUTTON_DPAD_RIGHT, true)
	await pad(JOY_BUTTON_DPAD_RIGHT, false)
	check(game.choice == 1, "D-pad right")
	await stick(0.9, JOY_AXIS_LEFT_X)
	await stick(0.85, JOY_AXIS_LEFT_X)
	await stick(0.0, JOY_AXIS_LEFT_X)
	check(game.choice == 2, "stick right once")
	await key(KEY_A, true)
	await key(KEY_A, false)
	check(game.choice == 1, "keyboard left")
	capture("bows")
	await pad(JOY_BUTTON_B, true)
	for i in 50:
		await frame
	check(game.run.bow == first[1] and game.run.reload <= 0 and not game.run.aim_locked, "confirm cannot shoot")
	await pad(JOY_BUTTON_B, false)
	var equipped = game.run.bow
	check(game.run.chest == game.Run.TAKEN, "one chest")
	game.run.hero = game.run.map.pixel(game.run.map.exit)
	await frame
	check(game.run.bow == equipped and game.run.chest == game.Run.SKIP, "gear carries, quiet floor")
	check(game.run.depth == 2 and game.run.map.rng.seed != 7, "next floor")
	game.run.health = 1
	game.run.enemies[0].pos = game.run.hero
	await frame
	check(game.run.health == 0, "death")
	capture("retry")
	await fire_taps()
	check(game.run.health == 0 and not game.retry_ready, "rapid taps cannot retry")
	await key(KEY_LEFT, true)
	await key(KEY_LEFT, false)
	await pad(JOY_BUTTON_B, true)
	await pad(JOY_BUTTON_B, false)
	check(game.run.bow.kind == game.Run.FROST and game.run.bow != equipped, "starter bow restored")
	check(game.run.health == 5 and game.run.depth == 1 and not game.run.aim_locked, "retry")
	game.start(game.Run.new(7))
	var original = game.run
	var at = original.hero
	await key(KEY_D, true)
	await key(KEY_C, true)
	for i in 5:
		await frame
	check(original.hero.x > at.x, "keyboard move")
	check(original.reload > 0 and not original.shots.is_empty(), "held keyboard fire")
	await key(KEY_D, false)
	at = original.hero
	await key(KEY_A, true)
	await key(KEY_A, false)
	check(original.hero.x < at.x and original.facing == Vector2.RIGHT, "backpedal while holding C")
	await key(KEY_W, true)
	check(original.hero.y < at.y and original.facing == Vector2.RIGHT, "strafe while holding C")
	await key(KEY_C, false)
	check(original.facing == Vector2.UP, "release C to turn")
	await key(KEY_W, false)
	check(original.facing == Vector2.UP, "resting bow")
	centered()
	at = original.hero
	await pad(JOY_BUTTON_DPAD_LEFT, true)
	for i in 3:
		await frame
	await pad(JOY_BUTTON_DPAD_UP, true)
	check(original.facing.is_equal_approx(Vector2(-1, -1).normalized()), "D-pad diagonal")
	await pad(JOY_BUTTON_DPAD_UP, false)
	await pad(JOY_BUTTON_DPAD_LEFT, false)
	check(original.hero.x < at.x, "D-pad")
	at = original.hero
	await stick(0.1)
	check(original.hero == at, "dead zone")
	await stick(0.9)
	for i in 3:
		await frame
	await stick(0.0)
	check(original.hero.y > at.y and original.facing == Vector2.DOWN, "stick and release")
	await pad(JOY_BUTTON_B, true)
	await pad(JOY_BUTTON_DPAD_UP, true)
	await pad(JOY_BUTTON_DPAD_UP, false)
	check(original.facing == Vector2.DOWN and original.aim_locked, "pad hold after stick release")
	await pad(JOY_BUTTON_START, true)
	await pad(JOY_BUTTON_START, false)
	check(game.paused and not original.aim_locked, "Start clears lock")
	await pad(JOY_BUTTON_B, false)
	await stick(1.0)
	await stick(0.8)
	await stick(0.0)
	check(game.choice == 1, "single menu step")
	capture("menu")
	await pad(JOY_BUTTON_B, true)
	await pad(JOY_BUTTON_B, false)
	check(game.run.load_count == 5, "menu benchmark")
	await pad(JOY_BUTTON_A, true)
	await pad(JOY_BUTTON_A, false)
	check(game.run == original and not game.paused, "cancel")
	await key(KEY_C, true)
	original.bow = equipped
	await key(KEY_T, true)
	await key(KEY_C, false)
	await key(KEY_T, false)
	check(game.saved == original and not original.aim_locked, "T clears lock")
	if headless:
		print("Headless controls ", "FAIL" if failed else "PASS")
		quit(1 if failed else 0)
		return
	deadline = Time.get_ticks_msec() + 45000
	while game.results.size() < 2:
		if not game.saved or Time.get_ticks_msec() > deadline:
			printerr("Benchmark did not finish")
			quit(1)
			return
		await frame
		centered()
		var count = game.run.load_count
		check(game.run.enemies.size() == count, "population")
		check(game.run.chest == game.Run.SKIP and game.run.bow.kind == game.Run.FROST, "fixed benchmark loadout")
		check(not game.run.aim_locked, "scripted benchmark turns freely")
		cameras[game.camera] = true
		peak = maxi(peak, game.run.shots.size())
		if game.sample_start and game.intervals.size() == 1:
			capture(str(count))
		if game.results.size() == (1 if count == 5 else 2):
			print(count, " foes ", game.intervals.size(), " frames, ", game.previous - game.sample_start,
				" us, peak shots ", peak, ", positions ", cameras.size(), ", FPS/p95 ms/slow % ", game.results.back())
			check(cameras.size() > 100 and peak > 0, "scroll and fire")
			cameras.clear()
			peak = 0
	var final = game.results.duplicate(true)
	var frozen = game.run.clock
	for i in 10:
		await frame
	capture("results")
	check(game.results == final and game.run.clock == frozen, "freeze")
	await key(KEY_ESCAPE, true)
	await key(KEY_ESCAPE, false)
	check(game.run == original and game.run.bow == equipped and not game.paused and not original.aim_locked, "restore")
	print("Rendered checks ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
