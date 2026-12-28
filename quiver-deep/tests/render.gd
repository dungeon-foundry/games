extends SceneTree

const Save = preload("res://save.gd")
var game
var folder := "user://test-render-%d-%d" % [OS.get_process_id(), Time.get_ticks_usec()]
var directory: DirAccess
var failed := false
var expect_quit := false
var captures := false
var headless := DisplayServer.get_name() == "headless"
var frame: Signal

func _initialize():
	frame = process_frame if headless else RenderingServer.frame_post_draw
	call_deferred("test")

func _finalize():
	if directory:
		for name in Save.SLOTS:
			if directory.file_exists(name):
				directory.remove(name)
		DirAccess.remove_absolute(folder)
	# An accidental Quit would otherwise end the suite with exit code zero.
	check(expect_quit, "exited before a fresh Quit confirmation")
	print("Controls ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)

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

func key(code, pressed, echo := false):
	var event := InputEventKey.new()
	event.keycode = code
	event.echo = echo
	event.pressed = pressed
	await inject(event)

func pad_event(button, pressed):
	var event := InputEventJoypadButton.new()
	event.device = 0
	event.button_index = button
	event.pressed = pressed
	return event

func pad(button, pressed):
	await inject(pad_event(button, pressed))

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
	await frame

func tap(code):
	var event := InputEventKey.new()
	event.keycode = code
	event.pressed = true
	Input.parse_input_event(event)
	event = event.duplicate()
	event.pressed = false
	await inject(event)

func enter_arch():
	game.run.hero = game.run.map.pixel(game.run.map.exit) + Vector2.LEFT * 12
	await key(KEY_RIGHT, true)
	await key(KEY_RIGHT, false)

func collect_crystals():
	for p in game.run.crystals.duplicate():
		game.run.hero = p
		await frame
		await frame
	check(not game.run.crystals, "all collected")

func windup_frames():
	# Both opening foes approach from the right. Only the wolf marks the floor.
	var lane := Rect2i(190, 118, 22, 4)
	for stage in [2, 5]:
		game.start(game.Run.new(7, stage))
		await key(KEY_RIGHT, true)
		await key(KEY_RIGHT, false)
		var before := root.get_texture().get_image().get_region(lane)
		for i in 50:
			await frame
		check(game.run.enemies[0].windup > 0, "windup visible")
		var during := root.get_texture().get_image().get_region(lane)
		check((before.get_data() == during.get_data()) == (stage == 5), "only wolf draws a path")
		capture("wolf-charge" if stage == 2 else "archer-windup")
	await key(KEY_UP, true)
	for i in 44:
		await frame
	await key(KEY_UP, false)
	check(game.run.shots.size() == 1 and game.run.shots[0].hostile, "archer fired")
	capture("archer-shot")

func campaign():
	for stage in range(3, 10):
		game.start(game.Run.new(7, stage))
		await frame
		check(game.run.clock == 0 and not game.run.exit_open, "safe entry %d" % stage)
		check(game.art.region == (stage - 1) / 3, "biome %d" % stage)
		centered()
		capture("stage-%d" % stage)
		if game.run.boss:
			await tap(KEY_C)
			for i in 45:
				await frame
			capture("warning-%d" % stage)
			var sequence = game.saves.sequence
			if stage < 9:
				game.run.hero = game.run.map.pixel(game.run.map.exit)
			else:
				await key(KEY_LEFT, true)
			game.run.boss.hp = 0
			await frame
			check(not game.run.boss, "boss gone")
			if stage < 9:
				await frame
				check(game.run.stage == stage and game.saves.sequence == sequence, "unlock underfoot stays on stage")
				check(not game.run.exit_open and game.run.chest == game.Run.READY, "boss rewards")
				await collect_crystals()
				await enter_arch()
				check(game.run.stage == stage and not game.run.exit_open, "cannot skip chest")
				capture("clear-%d" % stage)
				game.run.hero = game.run.map.chest + Vector2.LEFT * 15
				await key(KEY_RIGHT, true)
				await key(KEY_RIGHT, false)
				var kept = game.run.bow
				await key(KEY_LEFT, true)
				await key(KEY_LEFT, false)
				check(game.choice == 2 and game.run.offers[2] == kept, "third card keeps current")
				# Inject action edges before _process. After drawing, that frame's input was already read.
				await process_frame
				Input.action_press("confirm")
				for i in 12:
					await process_frame
				check(game.confirming and game.run.offers and game.saves.sequence == sequence, "Space held on Keep")
				Input.action_press("confirm") # Repeated down, no release.
				await tap(KEY_C)
				check(game.confirming and game.run.offers and game.saves.sequence == sequence, "repeat or overlapping fire cannot equip")
				# The web bridge can deliver both edges before the next update.
				await process_frame
				Input.action_release("confirm")
				Input.action_press("confirm")
				await process_frame
				await process_frame
				Input.action_release("confirm")
				check(game.run.bow == kept and game.run.exit_open and not game.run.offers, "same-frame Space release and repress keeps bow")
				check(not game.run.shots and not game.run.pending_shot, "keep cannot shoot")
				await enter_arch()
				check(game.run.stage == stage + 1 and game.saves.sequence == sequence + 2, "claimed reward then exit")
			else:
				await key(KEY_LEFT, false)
				check(not game.run.won, "dragon alone cannot win")
				await collect_crystals()
	check(game.run.won, "dragon ends campaign")
	check(Save.new(folder).restore().won, "victory checkpoint")
	await fire_taps()
	check(game.run.won and not game.retry_ready, "held movement and mashed fire cannot replay")
	capture("victory")
	await key(KEY_C, true)
	for i in 50:
		await frame
	check(not game.retry_ready and game.run.won, "held fire cannot replay")
	await key(KEY_C, false)
	for i in 45:
		await frame
	check(game.retry_ready and game.run.won, "replay ready after release")
	await tap(KEY_C)
	check(not game.run.won and game.run.stage == 1 and game.run.clock == 0, "fresh replay")
	check(game.run.bow.kind == game.Run.FROST and game.run.chest == game.Run.HIDDEN, "fresh gear and rewards")
	check(Save.new(folder).restore().snapshot() == game.run.snapshot(), "replay checkpoint")
	game.start(game.Run.new(7, 9))
	game.run.finish()
	await key(KEY_RIGHT, true)
	for i in 45:
		await frame
	check(game.run.won, "held direction alone cannot replay")
	await tap(KEY_C)
	check(game.run.stage == 1 and game.run.clock == 0, "A replays with direction held")
	await key(KEY_RIGHT, false)

func test():
	captures = "--capture" in OS.get_cmdline_user_args()
	if captures and not headless:
		DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://../tests/work"))
	if DirAccess.make_dir_absolute(folder) != OK:
		quit(1)
		return
	directory = DirAccess.open(folder)
	game = preload("res://main.tscn").instantiate()
	game.saves = Save.new(folder)
	var seed_save := Save.new(folder)
	seed_save.restore()
	check(seed_save.store(game.Run.new(7)), "seed isolated checkpoint")
	root.add_child(game)
	# Allow the window to finish taking focus before injecting inputs.
	await create_timer(0.5).timeout
	await frame
	check(game.run.map.rng.seed == 7 and game.saves.sequence == 1, "resume without rewriting")
	check(game.run.clock == 0, "safe opening")
	capture("opening")
	await tap(KEY_C)
	check(game.run.shots.size() == 1, "press and release C between frames")
	var deadline := Time.get_ticks_msec() + 5000
	for remaining in [2, 1, 0]:
		if remaining < 2:
			await key(KEY_C, false)
			# Bring the next patrol into range without depending on its spawn tile.
			game.run.enemies.front().pos = game.run.hero + Vector2.RIGHT * 128
			await tap(KEY_C)
			while game.run.pending_shot and Time.get_ticks_msec() < deadline:
				await frame
		for hit in 2:
			await tap(KEY_C)
			while game.run.pending_shot and Time.get_ticks_msec() < deadline:
				await frame
		await key(KEY_C, true)
		while game.run.remaining > remaining and Time.get_ticks_msec() < deadline:
			await frame
		check(game.run.remaining == remaining, "four hits per slime")
		check(not game.run.exit_open, "crystals and chest still needed")
	check(game.run.chest == game.Run.READY and not game.run.offers, "opening chest")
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
	await key(KEY_Z, true)
	await key(KEY_ENTER, true)
	await key(KEY_ENTER, false)
	check(game.run.clock == frozen_clock and game.run.offers == first and game.choice == -1, "full pause, latch, no reroll")
	await key(KEY_C, false)
	await key(KEY_Z, false)
	await key(toward, false)
	await fire_taps()
	check(game.choice == -1 and game.run.offers == first, "rapid taps cannot choose")
	await process_frame
	Input.action_press("confirm")
	await pad(JOY_BUTTON_DPAD_RIGHT, true)
	await pad(JOY_BUTTON_DPAD_RIGHT, false)
	Input.action_release("confirm")
	await frame
	await frame
	check(game.choice == 0 and not game.confirming and game.run.offers == first, "first selection beats web confirm")
	await stick(0.9, JOY_AXIS_LEFT_X)
	await stick(0.85, JOY_AXIS_LEFT_X)
	await stick(0.0, JOY_AXIS_LEFT_X)
	check(game.choice == 1, "stick right once")
	Input.parse_input_event(pad_event(JOY_BUTTON_B, true))
	await key(KEY_A, true)
	await key(KEY_A, false)
	await pad(JOY_BUTTON_B, false)
	check(game.choice == 0 and not game.confirming and game.run.offers == first, "changing bows beats simultaneous fire")
	capture("bows")
	await pad(JOY_BUTTON_B, true)
	for i in 50:
		await frame
	check(game.confirming and game.run.offers == first and not game.run.snapshot().taken, "held A only proposes")
	capture("confirm")
	Input.parse_input_event(pad_event(JOY_BUTTON_B, false))
	await tap(KEY_Z)
	check(not game.confirming and game.run.offers == first and game.choice == 0, "same-frame A release and Back without reroll")
	await tap(KEY_C)
	check(game.confirming and game.saves.sequence == 1, "no checkpoint before second tap")
	await key(KEY_Z, true)
	await tap(KEY_Z) # Unmarked key repeat and release together.
	check(not game.confirming and game.choice == 0, "holding Back only cancels once")
	await tap(KEY_C)
	await pad(JOY_BUTTON_B, true)
	for i in 50:
		await frame
	check(not game.run.offers and game.run.bow == first[0], "fresh A equips changed selection")
	check(game.run.reload <= 0 and game.run.cooldown <= 0, "confirm cannot shoot")
	await pad(JOY_BUTTON_B, false)
	var equipped = game.run.bow
	check(game.run.chest == game.Run.TAKEN, "one chest")
	check(seed_save.restore().snapshot() == game.run.snapshot(), "choice checkpoint")
	await enter_arch()
	check(game.run.stage == 1 and not game.run.exit_open, "missing crystals block the arch")
	await collect_crystals()
	await enter_arch()
	check(game.run.bow == equipped and game.run.chest == game.Run.SKIP, "gear carries, quiet floor")
	check(game.run.depth == 2 and game.run.map.rng.seed != 7, "next floor")
	var checkpoint = game.run.snapshot()
	check(seed_save.restore().snapshot() == checkpoint, "arch checkpoint")
	game.run.hero = game.run.map.pixel(game.run.map.exit)
	await tap(KEY_C)
	check(game.run.stage == 2, "locked arch cannot skip fight")
	await key(KEY_C, true)
	game.run.health = 1
	game.run.immune = 0 # A random patrol may have touched the locked arch.
	game.run.enemies[0].pos = game.run.hero
	await frame
	check(game.run.health == 0, "death")
	capture("retry")
	await pad(JOY_BUTTON_A, true)
	await pad(JOY_BUTTON_A, false)
	check(not game.paused and not game.retry_ready, "printed B leaves retry visible")
	await key(KEY_C, false)
	check(game.run.health == 0 and game.retry_ready, "release arms retry")
	await pad(JOY_BUTTON_START, true)
	await pad(JOY_BUTTON_START, false)
	check(game.paused, "Start still pauses after defeat")
	await tap(KEY_Z)
	check(not game.paused and game.retry_ready, "B returns to selected retry")
	await key(KEY_Z, true)
	check(not game.paused and game.retry_ready, "B cannot hide selected retry")
	await pad(JOY_BUTTON_B, true)
	for i in 12:
		await frame
	await key(KEY_Z, false)
	await pad(JOY_BUTTON_B, false)
	check(game.run.snapshot() == checkpoint, "same stage, map and earned bow")
	check(game.run.health == 3 and game.run.depth == 2 and game.run.clock == 0, "retry ignores held buttons")
	await key(KEY_RIGHT, true)
	game.run.health = 1
	game.run.immune = 0 # A random patrol may have touched the locked arch.
	game.run.enemies[0].pos = game.run.hero
	await frame
	await tap(KEY_C)
	check(game.run.snapshot() == checkpoint and game.run.health == 3, "A retries with direction held")
	check(game.run.clock == 0, "holding movement does not start the retry")
	await key(KEY_RIGHT, false)
	await campaign()
	if captures and not headless:
		game.start(game.Run.new(7, 3))
		await key(KEY_RIGHT, true)
		for i in 25:
			await frame
		await key(KEY_RIGHT, false)
		for i in 30:
			await frame
		await key(KEY_UP, true)
		await tap(KEY_Z)
		await key(KEY_UP, false)
		for i in 4:
			await frame
		capture("gameplay")
		await windup_frames()
	game.start(game.Run.new(7))
	var original = game.run
	await tap(KEY_T)
	await pad(JOY_BUTTON_Y, true)
	await pad(JOY_BUTTON_Y, false)
	check(original.clock == 0 and game.run == original and not game.paused, "unused shortcuts")
	var at = original.hero
	await pad(JOY_BUTTON_DPAD_LEFT, true)
	await pad(JOY_BUTTON_B, true)
	check(original.hero.x < at.x and original.shots.size() == 1, "printed A while retreating")
	check(original.shots.front().velocity.x > 0, "target behind")
	await pad(JOY_BUTTON_DPAD_LEFT, false)
	for i in 48:
		await frame
	check(original.reload <= 0 and original.enemies[0].hp == 12 and not original.shots, "holding A fires once")
	await pad(JOY_BUTTON_B, false)
	await pad(JOY_BUTTON_DPAD_UP, true)
	await pad(JOY_BUTTON_DPAD_LEFT, true)
	check(original.facing.is_equal_approx(Vector2(-1, -1).normalized()), "D-pad diagonal")
	await pad(JOY_BUTTON_DPAD_UP, false)
	await pad(JOY_BUTTON_DPAD_LEFT, false)
	at = original.hero
	await stick(0.1)
	check(original.hero == at, "dead zone")
	await stick(0.9)
	await stick(0.0)
	check(original.hero.y > at.y and original.facing == Vector2.DOWN, "stick and release")
	at = original.hero
	await pad(JOY_BUTTON_A, true)
	check(original.dodge_time > 0 and not game.paused, "printed B dodges")
	capture("dodge")
	for i in 55:
		await frame
	check(is_equal_approx(original.hero.y - at.y, 55.2) and original.cooldown <= 0, "hold B once")
	await pad(JOY_BUTTON_A, false)
	await tap(KEY_Z)
	check(original.dodge_time > 0, "short Z tap")
	await pad(JOY_BUTTON_START, true)
	await pad(JOY_BUTTON_START, false)
	check(game.paused and original.dodge_time <= 0, "Start cancels dash")
	await stick(1.0)
	await stick(0.8)
	await stick(0.0)
	check(game.choice == 1, "single menu step")
	capture("menu")
	at = original.hero
	await pad(JOY_BUTTON_A, true)
	for i in 50:
		await frame
	check(not game.paused and original.hero == at, "back cannot dodge")
	await pad(JOY_BUTTON_A, false)
	await tap(KEY_ESCAPE)
	check(game.paused, "Escape pauses")
	await process_frame
	Input.action_press("confirm")
	for i in 25:
		await frame
	check(not game.paused and not original.shots and original.reload <= 0, "web confirm cannot shoot")
	Input.action_release("confirm")
	original.enemies.clear()
	await process_frame
	Input.action_press("confirm")
	await frame
	await frame
	Input.action_release("confirm")
	check(original.shots.size() == 1, "web Space fires")
	await tap(KEY_C)
	check(original.pending_shot, "second tap buffered")
	await tap(KEY_ESCAPE)
	await key(KEY_C, true)
	for i in 35:
		await frame
	check(not game.paused and original.reload <= 0 and original.shots.size() == 1, "pause clears pending shot and held confirm")
	await key(KEY_C, true, true)
	await key(KEY_C, true)
	check(original.reload <= 0 and not original.pending_shot, "keyboard auto-repeat ignored")
	await key(KEY_C, false)
	original.shots.clear()
	# Headless 4.1 polls parsed keys but needs viewport input to exercise _input.
	var press := InputEventKey.new()
	press.keycode = KEY_C
	press.pressed = true
	root.push_input(press)
	await frame
	root.push_input(press)
	for i in 18:
		await frame
	check(original.shots.size() == 1 and not original.pending_shot, "unmarked repeat cannot fire twice")
	press.pressed = false
	root.push_input(press)
	await tap(KEY_C)
	for i in 18:
		await frame
	check(original.shots.size() == 2 and not original.pending_shot, "one shot per same-frame tap")
	centered()
	await tap(KEY_ESCAPE)
	Input.parse_input_event(pad_event(JOY_BUTTON_B, true))
	await pad(JOY_BUTTON_DPAD_UP, true)
	await pad(JOY_BUTTON_DPAD_UP, false)
	await pad(JOY_BUTTON_B, false)
	check(game.paused and game.choice == 1, "Resume to Quit beats simultaneous fire")
	directory.make_dir(Save.TEMP)
	game.checkpoint()
	await tap(KEY_C)
	check(game.paused and game.unsaved and game.quit_anyway, "failed save needs explicit quit")
	directory.remove(Save.TEMP)
	await key(KEY_DOWN, true)
	await key(KEY_DOWN, false)
	await key(KEY_UP, true)
	await key(KEY_UP, false)
	check(not game.quit_anyway, "changing selection allows save retry")
	expect_quit = true
	Input.parse_input_event(pad_event(JOY_BUTTON_B, true))
	Input.flush_buffered_events()
	create_timer(0.25).timeout.connect(func():
		check(false, "fresh A did not quit")
		quit(1))
