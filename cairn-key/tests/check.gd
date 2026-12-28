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
	check(game.saves.sequence == 1 and not game.paused and game.run.stage==0, "start in game")
	stick(0.15)
	game._process(0.05)
	check(game.run.pos == Run.START, "stick drift")
	stick(0)
	for code in [KEY_LEFT,KEY_UP,KEY_RIGHT,KEY_DOWN]:
		var before = game.project(game.run.pos)
		walk(code,3)
		var heading = game.project(game.run.pos)-before
		var want = {KEY_LEFT:Vector2.LEFT,KEY_RIGHT:Vector2.RIGHT,KEY_UP:Vector2.UP,KEY_DOWN:Vector2.DOWN}
		check(heading.normalized().distance_to(want[code])<0.01,"screen direction "+str(code))
	check(game.run.pos.is_equal_approx(Run.START), "return")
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
	var clock = game.clock
	frames(20)
	check(game.clock==clock,"pause freezes fight")
	tap(KEY_SPACE)
	check(not game.paused and game.run.swing==0,"resume without attacking")
	await process_frame
	load_checkpoint()
	print("PASS screen movement, drift, menu edges, pause and back")

func frames(count: int):
	for i in count:
		game._process(1.0/60)

func load_checkpoint():
	var seq = game.saves.sequence
	var stage = game.run.stage
	unload_game()
	load_game()
	check(game.saves.sequence==seq and game.run.stage==stage,"resume encounter")
	check(game.run.hp==5 and game.run.ammo==3 and not game.run.awake,"full reset")

func action(button):
	pad(button,true)
	pad(button,false)
	frames(1)

func quick_dodge():
	# The web bridge can press and release both actions before one update.
	Input.action_press("north")
	Input.action_press("back")
	Input.action_release("north")
	Input.action_release("back")
	frames(1)
	check(game.run.roll>0 and game.run.facing==Vector2.UP and game.run.pos.y<Run.START.y,"quick north + dodge follows tap")
	await process_frame
	frames(60)
	check(game.run.roll==0 and game.run.cooldown==0,"released dodge ends")
	Input.action_press("back")
	frames(1)
	check(game.run.roll>0,"fresh dodge")
	await process_frame
	frames(60)
	check(game.run.cooldown==0,"held dodge cannot repeat")
	Input.action_release("back")
	await process_frame
	load_checkpoint()

func mechanics():
	var run := Run.new(1)
	run.tick(0.016,Vector2.ZERO,false,false,true)
	var shot = run.shots[0]
	check(shot.velocity.normalized().is_equal_approx(run.pos.direction_to(run.nearest().pos)),"nearest target")
	var v = shot.velocity
	var start = shot.pos
	run.enemies[1].pos = Vector2(-4,1)
	run.tick(0.35,Vector2.ZERO,false,false,false)
	check(shot.pos.is_equal_approx(start+v*0.35) and run.enemies[1].hp==3,"straight arrow misses moving target")
	for i in 3:
		run.tick(0.24,Vector2.ZERO,false,false,true)
	check(run.ammo==0,"no fourth arrow")
	run = Run.new(1)
	run.ammo = 0
	run.enemies[0].pos = run.pos+Vector2(1.5,0.5)
	run.enemies[1].pos = run.pos+Vector2(1.5,-0.5)
	var before = run.enemies[0].hp+run.enemies[1].hp
	run.tick(0.02,Vector2.ZERO,true,false,false)
	check(run.ammo==2 and run.enemies[0].hp+run.enemies[1].hp==before-2,"sweep hits both and recharges")
	run.hurt()
	run.hurt()
	check(run.hp==4,"damage immunity")
	run = Run.new()
	run.tick(0.1,Vector2.DOWN,false,true,false)
	run.hurt()
	check(run.hp==5 and run.roll>0,"dodge immunity")
	run.tick(0.2,Vector2.DOWN,false,false,false)
	run.tick(0.016,Vector2.ZERO,false,true,false)
	run.hurt()
	check(run.hp==4 and run.roll==0 and run.cooldown>0,"dodge cooldown")
	print("PASS straight arrows, closest enemy, ammo, sweep, damage and dodge immunity")

func opening():
	frames(180)
	check(game.run.pos==Run.START and game.run.hp==5 and not game.run.awake,"safe opening")
	key(KEY_C)
	for i in 26:
		key(KEY_C)
		frames(1)
	key(KEY_C,false)
	check(game.run.enemies[0].hp==2,"no held swing")
	tap(KEY_ENTER)
	tap(KEY_UP)
	await snap("menu")
	await process_frame
	tap(KEY_Z)
	load_checkpoint()
	action(JOY_BUTTON_Y)
	check(game.run.ammo==2 and game.run.shots.size()==1,"printed X launches")
	frames(10)
	check(game.run.enemies[0].hp==2 and game.run.shots.is_empty(),"arrow lands")
	action(JOY_BUTTON_B)
	check(game.run.ammo==3 and game.run.enemies[0].hp==1,"printed A recharges")
	frames(23)
	tap(KEY_SPACE)
	check(game.run.stage==1 and game.saves.sequence==2,"first fight saved")
	load_checkpoint()
	print("PASS crab, printed A / X, Space, checkpoint")

func ranged():
	key(KEY_X)
	frames(29)
	key(KEY_X,false)
	check(game.run.ammo==2 and game.run.nearest().hp==2,"held X fires once")
	tap(KEY_X)
	frames(31)
	await snap("ranged")
	frames(31)
	check(not game.run.shots.is_empty() and not game.run.shots[0].friendly,"squid projectile")
	tap(KEY_C)
	check(game.run.enemies.size()==1 and game.run.nearest().kind==Run.Enemy.SQUID,"finish crab")
	frames(7)
	await snap("swing")
	pad(JOY_BUTTON_DPAD_RIGHT,true)
	pad(JOY_BUTTON_DPAD_UP,true)
	frames(12)
	action(JOY_BUTTON_A)
	check(game.run.roll>0,"printed B dodge")
	frames(14)
	pad(JOY_BUTTON_DPAD_RIGHT,false)
	pad(JOY_BUTTON_DPAD_UP,false)
	stick(1)
	frames(13)
	stick(0)
	await process_frame
	for i in 5:
		if game.run.stage==2:
			break
		tap(KEY_C)
		frames(20)
	check(game.run.stage==2 and game.run.power()==2,"squid cleared and sword doubled")
	await snap("power")
	load_checkpoint()
	print("PASS ranged enemy, dodge, D-pad, stick, sword upgrade")

func boss():
	# Approach diagonally, then swing just inside sword reach.
	walk(KEY_UP,15)
	walk(KEY_RIGHT,26)
	await process_frame
	tap(KEY_X)
	frames(13)
	tap(KEY_SPACE)
	frames(2)
	await snap("gallery")
	frames(3)
	await snap("slash")
	check(game.run.nearest().hp==21,"boss takes one arrow and double sword damage")
	load_checkpoint()
	tap(KEY_X)
	frames(96)
	var king = game.run.nearest()
	check(king.mode==Run.Enemy.WINDUP and not king.slam,"charge telegraph")
	await snap("charge")
	var aim = king.aim
	walk(KEY_RIGHT,4)
	await process_frame
	check(king.aim==aim,"locked aim")
	frames(48)
	check(game.run.hp==4,"charge damage")
	for i in 180:
		if king.slam and king.mode==Run.Enemy.WINDUP:
			break
		frames(1)
	check(king.slam and king.mode==Run.Enemy.WINDUP,"slam telegraph")
	frames(22)
	await snap("slam")
	frames(35)
	check(game.run.hp==3,"slam damage")
	frames(1200)
	check(game.run.hp==0,"defeat")
	await snap("retry")
	tap(KEY_SPACE)
	check(game.run.hp==5 and game.run.stage==2 and game.run.power()==2,"fast boss retry")
	# Take a step into the lane, slash, then roll across it.
	walk(KEY_RIGHT,35)
	await process_frame
	frames(46)
	tap(KEY_SPACE)
	frames(7)
	await snap("action")
	tap(KEY_X)
	frames(4)
	await snap("combo")
	frames(20)
	key(KEY_UP)
	tap(KEY_Z)
	key(KEY_UP,false)
	await process_frame
	check(game.run.roll>0,"Z roll")
	frames(36)
	check(game.run.hp==5,"dodged charge")
	for i in 1500:
		if game.run.stage!=2 or game.run.hp==0:
			break
		var distance = game.run.pos.distance_to(game.run.nearest().pos)
		var dir = game.run.pos.direction_to(game.run.nearest().pos) if distance>2.1 else Vector2.ZERO
		stick(dir.x)
		stick(dir.y,JOY_AXIS_LEFT_Y)
		if i%22==0:
			action(JOY_BUTTON_B)
		elif i%22==10:
			action(JOY_BUTTON_Y)
		else:
			frames(1)
	stick(0)
	stick(0,JOY_AXIS_LEFT_Y)
	await process_frame
	check(game.run.stage==3 and game.run.enemies.is_empty(),"defeat guardian")
	frames(31)
	await snap("key")
	load_checkpoint()
	print("PASS boss warnings, charge, slam, death, retry, dodge, key")

func treasure():
	tap(KEY_C)
	check(game.run.stage==3,"out of reach")
	walk(KEY_RIGHT,21)
	walk(KEY_UP,63)
	await process_frame
	await snap("open")
	key(KEY_C)
	frames(50)
	key(KEY_C)
	frames(1)
	check(game.run.stage==4 and game.opened.visible and Save.new(folder).restore().stage==4,"victory saved, held replay blocked")
	await snap("won")
	key(KEY_C,false)
	load_checkpoint()
	tap(KEY_SPACE)
	check(game.run.stage==0 and game.run.power()==1 and Save.new(folder).restore().stage==0,"fresh replay")
	print("PASS chest, win, held input and replay")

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
	for patch in [{"version":1},{"stage":-1},{"stage":5},{"stage":"a"},{"stage":0.5},{"holes":[]}]:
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
	check(game.close_failed and not game.paused and game.run.stage==0 and game.run.swing==0,"polled chord consumes pause and swing")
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
	check(game.close_failed and not game.paused and not game.quit_anyway and game.run.stage==0, "both orders consume frame on failure")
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

# Keep timing outside the shipped game. Exercise the normal update and
# rendering path, without disk writes, screenshots or readbacks in samples.
func profile():
	for stage in [0,1,2]:
		game.run = Run.new(stage)
		var times := []
		var start := Time.get_ticks_usec()
		var last := start
		var previous := -1
		var delta := 0.001
		while last-start < 4000000:
			var frame := int((last-start)*0.00006)
			var dir := Vector2.from_angle(frame*0.056)
			stick(dir.x)
			stick(dir.y,JOY_AXIS_LEFT_Y)
			if frame!=previous and stage>0:
				if frame%41==0:
					game.taps.shoot = true
				elif frame%33==0:
					game.taps.fire = true
				elif frame%71==0:
					game.taps.back = true
			previous = frame
			game._process(delta)
			await RenderingServer.frame_post_draw
			var now := Time.get_ticks_usec()
			delta = (now-last)/1000000.0
			if last-start >= 500000:
				times.append((now-last)/1000.0)
			last = now
		times.sort()
		check(game.run.stage==stage and game.run.hp>0,"profile encounter active")
		print("%s %d frames %.1f FPS median %.2f ms p95 %.2f ms peak %.2f ms" % [
			["Move","Squid + crab","King"][stage],times.size(),times.size()*1000.0/times.reduce(func(a,b): return a+b),
			times[times.size()>>1],times[int(times.size()*0.95)],times[-1]])
	stick(0)
	stick(0,JOY_AXIS_LEFT_Y)
	load_menu_exit()

func load_menu_exit():
	unload_game()
	load_game()
	tap(KEY_ENTER)
	tap(KEY_UP)
	final_sequence = game.saves.sequence+1
	expected = true
	tap(KEY_SPACE)
	unload_game()

func test():
	if not folder.contains("/tests/work/test.") or DirAccess.make_dir_absolute(folder) != OK:
		printerr("Use tests/run.sh with a disposable home")
		quit(1)
		return
	for name in ["cairn-1.sav","cairn-2.sav","cairn.tmp","quiver-1.sav","quiver-2.sav"]:
		var file := FileAccess.open(folder.path_join(name),FileAccess.WRITE)
		file.store_string("sentinel "+name)
		file.close()
	load_game()
	await process_frame
	if "--profile" in OS.get_cmdline_user_args():
		await profile()
		return
	await snap("start")
	await controls()
	await quick_dodge()
	mechanics()
	await opening()
	await ranged()
	await boss()
	await treasure()
	await save_checks()
	await polled()
	hotkey()

func _finalize():
	check(expected,"unexpected exit")
	var saves := Save.new(folder)
	var restored := saves.restore()
	check(restored and restored.stage==0 and saves.sequence==final_sequence,"one save on exit")
	for name in ["cairn-1.sav","cairn-2.sav","cairn.tmp","quiver-1.sav","quiver-2.sav"]:
		check(saves.read_slot(name)=="sentinel "+name,"preserved "+name)
	print("Cairn Key ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
