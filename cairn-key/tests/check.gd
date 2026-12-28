extends SceneTree

const Save = preload("res://save.gd")
const Run = preload("res://run.gd")
var game
var rendered := DisplayServer.get_name() != "headless"
var folder := OS.get_environment("HOME") + "/test-saves"
var failed := false
var expected := false
var final_sequence := 0

func _initialize():
	if rendered:
		DisplayServer.window_set_position(Vector2i(8192,8192))
	call_deferred("test")
	create_timer(42).timeout.connect(func():
		printerr("TIMEOUT")
		quit(1))

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func snap(name: String):
	if not rendered:
		return
	await RenderingServer.frame_post_draw
	var im := root.get_texture().get_image()
	check(im.get_size() == Vector2i(640,480), "640x480")
	var path := ProjectSettings.globalize_path("res://../tests/work/") + name
	check(im.save_png(path+".png")==OK, "capture")
	im.resize(320,240,Image.INTERPOLATE_LANCZOS)
	check(im.save_png(path+"-small.png")==OK, "handheld")
	for y in 240:
		for x in 320:
			var gray := im.get_pixel(x,y).get_luminance()
			im.set_pixel(x,y,Color(gray,gray,gray))
	check(im.save_png(path+"-gray.png")==OK, "grayscale")

func inject(e):
	# Step the game at a fixed rate. Deliver edges to the viewport directly
	# so a single Godot frame can include many simulated updates.
	if e is InputEventJoypadMotion or e.is_action("west") or e.is_action("east") or e.is_action("north") or e.is_action("south"):
		Input.parse_input_event(e)
		Input.flush_buffered_events()
		if rendered or Engine.get_version_info().minor != 1:
			return
	root.push_input(e)

func key(code, pressed := true, alt := false):
	var e := InputEventKey.new()
	e.keycode = code
	e.pressed = pressed
	e.alt_pressed = alt
	inject(e)

func tap(code):
	key(code)
	game._process(0.016)
	key(code,false)
	game._process(0.016)

func pad(button, pressed: bool):
	var e := InputEventJoypadButton.new()
	e.button_index = button
	e.pressed = pressed
	inject(e)

func stick(value: float, axis := JOY_AXIS_LEFT_X):
	var e := InputEventJoypadMotion.new()
	e.axis = axis
	e.axis_value = value
	inject(e)

func walk(code, frames: int):
	key(code)
	for i in frames:
		game._process(1.0/60)
	key(code,false)

func controls():
	check(game.saves.sequence == 1 and not game.paused and not game.trial, "start in game")
	stick(0.15)
	game._process(0.05)
	check(game.run.pos == Vector2.ZERO, "stick drift")
	stick(0)
	for code in [KEY_LEFT,KEY_UP,KEY_RIGHT,KEY_DOWN]:
		var before = game.camera.unproject_position(Vector3(game.run.pos.x,1,game.run.pos.y))
		walk(code,3)
		var heading = game.camera.unproject_position(Vector3(game.run.pos.x,1,game.run.pos.y))-before
		var want = {KEY_LEFT:Vector2.LEFT,KEY_RIGHT:Vector2.RIGHT,KEY_UP:Vector2.UP,KEY_DOWN:Vector2.DOWN}
		check(heading.normalized().distance_to(want[code])<0.01,"screen direction "+str(code))
	check(game.run.pos.is_zero_approx(), "return")
	pad(JOY_BUTTON_START,true)
	pad(JOY_BUTTON_START,false)
	game._process(0.016)
	check(game.paused, "Start")
	stick(1,JOY_AXIS_LEFT_Y)
	for i in 5:
		game._process(0.016)
	stick(1)
	stick(-1,JOY_AXIS_LEFT_Y)
	game._process(0.016)
	check(game.choice==1,"one stick edge through diagonal")
	stick(0)
	stick(0,JOY_AXIS_LEFT_Y)
	game._process(0.016)
	pad(JOY_BUTTON_A,true)
	pad(JOY_BUTTON_A,false)
	game._process(0.016)
	check(not game.paused,"printed B back")
	tap(KEY_ENTER)
	tap(KEY_SPACE)
	check(not game.paused and game.run.gems==0,"resume without dig")
	walk(KEY_UP,30)
	tap(KEY_C)
	check(game.target==Run.CHEST and not game.run.won and game.run.cuts.is_empty(),"locked chest")
	walk(KEY_DOWN,30)
	print("PASS movement, drift, menu edges, back, locked chest")

func loop():
	key(KEY_C)
	game._process(0.016)
	for i in 4:
		key(KEY_C)
		game._process(0.016)
	key(KEY_C,false)
	check(game.run.gems==1 and game.island.height(Vector2i.ONE)==0, "C digs once")
	var loaded := Save.new(folder).restore()
	check(loaded.pos.is_equal_approx(game.run.pos) and loaded.cuts==game.run.cuts and loaded.gems==1, "restore gem and cut")
	await snap("dig")
	var seq = game.saves.sequence
	unload_game()
	load_game()
	check(game.saves.sequence == seq and game.run.gems == 1 and game.island.height(Vector2i.ONE) == 0, "resume scene")
	tap(KEY_SPACE)
	check(game.run.cuts.is_empty() and game.run.gems==1, "fill keeps gem")
	tap(KEY_C)
	check(game.run.gems==1, "no duplicate after refill")
	pad(JOY_BUTTON_DPAD_LEFT,true)
	for i in 46:
		game._process(1.0/60)
	pad(JOY_BUTTON_DPAD_LEFT,false)
	pad(JOY_BUTTON_B,true)
	pad(JOY_BUTTON_B,false)
	game._process(0.016)
	check(game.run.gems==3, "D-pad and printed A")
	await snap("left")
	stick(1)
	for i in 92:
		game._process(1.0/60)
	stick(0)
	tap(KEY_SPACE)
	check(game.run.gems==7, "stick right and Space")
	game._process(0.8)
	await snap("ready")
	walk(KEY_LEFT,46)
	walk(KEY_UP,30)
	key(KEY_C)
	game._process(0.016)
	game._process(0.8)
	key(KEY_C)
	game._process(0.016)
	check(game.run.won and game.opened.visible and Save.new(folder).restore().won, "chest and held replay")
	await snap("won")
	key(KEY_C,false)
	tap(KEY_C)
	check(not game.run.won and game.run.gems==0 and game.run.cuts.is_empty(), "fresh replay")
	print("PASS dig, fill, gems, chest, win, held input and replay")

func trial_check():
	tap(KEY_C)
	var state = game.run.snapshot()
	var sequence = game.saves.sequence
	tap(KEY_ENTER)
	tap(KEY_DOWN)
	await snap("menu")
	tap(KEY_C)
	check(game.trial and not game.trial.editing and game.island.cuts.is_empty(), "opt-in walk")
	tap(KEY_Z)
	check(game.paused and not game.trial and game.run.snapshot()==state, "cancel")
	tap(KEY_C)
	if "--trial" in OS.get_cmdline_user_args():
		game.set_process(true)
		while game.trial:
			await process_frame
		game.set_process(false)
		check(game.status.contains("BUILD ×24") and game.results.contains("WALK") and game.results.contains("DIG"), "trial results")
		await snap("results")
	tap(KEY_ENTER)
	tap(KEY_Z)
	check(game.saves.sequence==sequence and game.run.snapshot()==state and game.island.cuts==game.run.cuts, "trial isolation")
	print("PASS trial selection, cancel and original island")

func save_checks():
	var dir := DirAccess.open(folder)
	var slots := Save.SLOTS
	var original = game.saves.originals.duplicate()
	var damaged := FileAccess.open(folder.path_join(slots[0]),FileAccess.WRITE)
	damaged.store_string("incomplete")
	damaged.close()
	var recovery := Save.new(folder)
	check(recovery.restore()!=null and recovery.locked and not recovery.store(game.run),"damaged slot recovery")
	check(not game.checkpoint() and game.saves.locked, "external change protected")
	var restore := FileAccess.open(folder.path_join(slots[0]),FileAccess.WRITE)
	restore.store_string(original[0])
	restore.close()
	game.saves = Save.new(folder)
	check(game.saves.restore().snapshot()==game.run.snapshot() and game.checkpoint(), "known-good recovery")
	for patch in [{"version":2},{"x":999},{"x":"a"},{"won":true},{"gems":-1},{"holes":[[1,1],[1,1]]},{"holes":[[-2,-2]]}]:
		var bad = game.run.snapshot()
		bad.merge(patch,true)
		check(Run.from_snapshot(bad)==null,"invalid snapshot "+str(patch))
	check(dir.make_dir(Save.TEMP)==OK,"block temporary write")
	tap(KEY_ENTER)
	tap(KEY_UP)
	key(KEY_SPACE)
	game._process(0.016)
	key(KEY_SPACE)
	game._process(0.016)
	check(game.paused and game.unsaved and game.quit_anyway,"repeat cannot discard")
	await snap("failed")
	key(KEY_SPACE,false)
	tap(KEY_Z)
	print("PASS damaged save, restore, invalid data, failed exit")

func polled():
	# Deliver a snapshot with no viewport events, just like the web pad.
	Input.action_press("guide")
	Input.action_press("port_start")
	Input.action_press("pause")
	Input.action_press("fire")
	game._process(0.016)
	for action in ["guide","port_start","pause","fire"]:
		Input.action_release(action)
	await process_frame
	check(game.close_failed and not game.paused and game.run.cuts.size()==1,"polled chord consumes pause and dig")
	game.close_failed = false

func hotkey():
	var dir := DirAccess.open(folder)
	var before = game.saves.originals.duplicate()
	var seq = game.saves.sequence
	key(KEY_M)
	key(KEY_ENTER)
	game._process(0.016)
	key(KEY_F8)
	key(KEY_ENTER)
	game._process(0.016)
	check(game.paused and not game.close_failed, "keyboard M or already-held Start")
	key(KEY_ENTER,false)
	key(KEY_M,false)
	game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
	tap(KEY_ENTER)
	check(not game.paused, "focus loss clears Guide")
	key(KEY_F8,false)
	key(KEY_ENTER)
	key(KEY_F8)
	key(KEY_C)
	key(KEY_Z)
	game._process(0.016)
	check(game.close_failed and not game.paused and not game.quit_anyway and game.run.gems==1, "both orders consume frame on failure")
	key(KEY_C,false)
	key(KEY_Z,false)
	dir.remove(Save.TEMP)
	for i in 3:
		key(KEY_F8)
		key(KEY_ENTER)
		key(KEY_F4,true,true)
		game.notification(Node.NOTIFICATION_WM_CLOSE_REQUEST)
		game._process(0.016)
	check(game.saves.sequence==seq and not game.paused,"duplicate closes ignored")
	for i in 2:
		check(game.saves.read_slot(Save.SLOTS[i])==before[i],"previous slot preserved")
	key(KEY_F4,false)
	key(KEY_ENTER,false)
	key(KEY_F8,false)
	tap(KEY_ENTER)
	check(game.paused,"fresh Start")
	final_sequence = seq+1
	expected = true
	key(KEY_F8)
	key(KEY_ENTER)
	key(KEY_ENTER,false)
	key(KEY_F8,false)
	game.notification(Node.NOTIFICATION_WM_CLOSE_REQUEST)
	game._process(0.016)
	unload_game()

func unload_game():
	# Release mesh references before the 4.1 dummy renderer tears down RIDs.
	for part in game.island.get_children():
		part.mesh = null
	game.free()

func load_game():
	game = preload("res://main.tscn").instantiate()
	game.saves = Save.new(folder)
	root.add_child(game)
	game.set_process(false)

func test():
	if not folder.contains("/tests/work/test.") or DirAccess.make_dir_absolute(folder) != OK:
		printerr("Use tests/run.sh with a disposable home")
		quit(1)
		return
	load_game()
	await process_frame
	await snap("start")
	controls()
	await loop()
	await trial_check()
	await save_checks()
	await polled()
	hotkey()

func _finalize():
	check(expected,"unexpected exit")
	var saves := Save.new(folder)
	var restored := saves.restore()
	check(restored and restored.gems==1 and saves.sequence==final_sequence,"one save on fresh chord")
	print("Cairn Key ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
