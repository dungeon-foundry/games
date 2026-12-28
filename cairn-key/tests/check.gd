extends SceneTree

const Enemy = preload("res://trial.gd")
const Run = preload("res://run.gd")
var game
var rendered := DisplayServer.get_name() != "headless"
var folder := ""
var failed := false
var expected := false

func _initialize():
	if rendered:
		DisplayServer.window_set_position(Vector2i(8192,8192))
	call_deferred("test")
	create_timer(120).timeout.connect(func():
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
		if rendered:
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

func frames(count: int):
	for i in count:
		game._process(1.0/60)

func action(button):
	pad(button,true)
	pad(button,false)
	frames(1)

func unload_game():
	# Release mesh references before the 4.1 dummy renderer tears down RIDs.
	for part in game.island.get_children():
		for child in part.get_children():
			child.mesh = null
		part.mesh = null
	game.free()

func load_game():
	game = preload("res://main.tscn").instantiate()
	root.add_child(game)
	game.set_process(false)

func controls():
	check(game.choosing and game.run.role==0,"fresh choice")
	stick(0.15)
	frames(1)
	check(game.run.role==0,"stick drift")
	stick(1)
	frames(4)
	stick(1,JOY_AXIS_LEFT_Y)
	stick(-1)
	frames(2)
	check(game.run.role==1,"one choice per tilt")
	stick(0)
	stick(0,JOY_AXIS_LEFT_Y)
	frames(1)
	tap(KEY_ENTER)
	check(game.paused,"pause in choice")
	action(JOY_BUTTON_A)
	check(not game.paused and game.choosing,"B back")
	await process_frame
	frames(1)
	Input.action_press("fire")
	frames(1)
	await process_frame
	frames(20)
	check(not game.choosing and not game.run.awake,"no attack from held confirm")
	Input.action_press("east")
	var x = game.run.pos.x
	frames(1)
	check(game.run.pos.x>x and game.run.reload==0,"move while selection confirm held")
	Input.action_release("fire")
	await process_frame
	action(JOY_BUTTON_START)
	x = game.run.pos.x
	action(JOY_BUTTON_START)
	Input.action_press("fire")
	frames(1)
	check(not game.paused and game.run.pos.x>x and game.run.reload>0,"Start resume, move and shoot")
	Input.action_release("fire")
	await process_frame
	frames(15)
	tap(KEY_ENTER)
	x = game.run.pos.x
	Input.action_press("fire")
	frames(1)
	await process_frame
	frames(1)
	check(not game.paused and game.run.pos.x>x and game.run.reload==0,"A resume moves without firing")
	Input.action_press("back")
	frames(1)
	check(game.run.roll>0 and game.run.facing==Vector2.RIGHT,"dodge while resume held")
	Input.action_release("back")
	Input.action_release("fire")
	Input.action_release("east")
	await process_frame
	frames(55)
	Input.action_press("north")
	Input.action_press("back")
	Input.action_release("north")
	Input.action_release("back")
	frames(1)
	check(game.run.roll>0 and game.run.facing==Vector2.UP,"quick dodge follows direction")
	await process_frame
	tap(KEY_ENTER)
	var clock = game.clock
	frames(10)
	check(game.paused and game.clock==clock,"pause freezes fight")
	tap(KEY_SPACE)
	check(not game.paused and game.run.shots.is_empty(),"Space resumes")
	unload_game()
	load_game()

func framing():
	var run: Run = game.run
	var center: Vector2 = game.project(run.pos,0.88)
	check(center.distance_to(Vector2(320,240))<0.01,"center on hero")
	var right: Vector2 = game.project(run.pos+Vector2.RIGHT,0.88)-center
	var down: Vector2 = game.project(run.pos+Vector2.DOWN,0.88)-center
	check(right.distance_to(Vector2(480.0/14,0))<0.01 and down.distance_to(Vector2(0,480.0/14*sin(deg_to_rad(46))))<0.01,"fixed isometric axes")
	var front: Vector3 = game.heroes[run.role].basis.z
	check(Vector2(front.x,front.z).normalized().rotated(PI/4).dot(run.facing)>0.999,"model heading")

func movement():
	for role in 3:
		for i in 8:
			var run := Run.new(role)
			game.run = run
			run.pos = Vector2.ZERO
			run.enemies.clear()
			var dir := Vector2.from_angle(i*PI/4)
			run.tick(0.12,dir,false,false)
			game.place()
			framing()
			run.tick(0.1,Vector2.ZERO,false,false)
			check(run.facing.is_equal_approx(dir),"retain heading")
			run.tick(0.1,Vector2.ZERO,false,true)
			run.tick(0.02,-dir,false,false)
			check(run.facing.is_equal_approx(dir),"dodge keeps heading")
			game.place()
			framing()
			run.pos = Run.SPAN*Vector2(signf(dir.x),signf(dir.y))
			game.place()
			framing()
	game.run = Run.new()
	game.place()

func motion_frame(dir: Vector2, dodge: bool, max_step: float):
	var run: Run = game.run
	var before := run.pos
	run.tick(1.0/60,dir,false,dodge)
	game.place()
	framing()
	# Measure the world moving under the camera, not just the hero's anchor.
	var shift: Vector2 = game.project(before)-game.project(run.pos)
	check(shift.length()<=max_step*480/14+0.01,"continuous camera motion")
	check(run.pos.distance_to(Run.CHEST)>=1.049 and run.pos.y>=-95,"clear chest and wall")

func boss_motion():
	for distance in [2.05,2.77]:
		var run := Run.new(Run.WARRIOR,Run.BOSS)
		game.run = run
		var king := run.nearest()
		king.mode = Enemy.REST
		king.timer = 1.65
		run.pos = king.pos+Vector2.LEFT*distance
		for i in 40:
			motion_frame(Vector2.RIGHT if i==0 else Vector2.ZERO,i==0,0.2 if i<14 else 0.101)
		check(run.pos.x>king.pos.x+1.53 and is_equal_approx(run.pos.y,king.pos.y),"roll through resting King")
		king.pos = Run.ROUTE[Run.BOSS]+Vector2(6.15,0)
		run.pos = Run.ROUTE[Run.BOSS]+Vector2(6.7,2)
		for i in 20:
			motion_frame(Vector2.UP,false,0.078 if i<10 else 0.0)
		king.pos = Run.ROUTE[Run.BOSS]+Vector2(6.15,-4.45)
		run.pos = Run.ROUTE[Run.BOSS]+Vector2(6.7,-5)
		for i in 36:
			motion_frame(Vector2.ZERO,false,0.101)
		check(run.pos.distance_to(king.pos)>1.53,"escape corner")
		run.enemies.clear()
		run.pos = Run.CHEST+Vector2(-distance,-0.5)
		for i in 38:
			motion_frame(Vector2.RIGHT,false,0.078)
		check(run.can_open_chest() and run.pos.x<0,"stop beside chest")
		for i in 30:
			motion_frame(Vector2(1,1).normalized(),false,0.078)
		check(run.pos.y>Run.CHEST.y+1,"slide around chest")
	game.run = Run.new()
	game.place()

func king_at_chest():
	for side in [-1,1]:
		for x in [1.3,2.0]:
			for role in [Run.ARCHER,Run.MAGE]:
				var run := Run.new(role,Run.BOSS)
				var king := run.nearest()
				king.pos = Vector2(-1.725*side,-94.45)
				king.slam = true
				run.pos = Vector2(x*side,-95)
				run.awake = true
				for frame in 1800:
					run.tick(1.0/60,Vector2.ZERO,true,false)
					if frame==59:
						check(king.pos.distance_to(run.pos)<=2.25,"round chest into slam range")
					if frame==125:
						check(run.hp<Run.HEARTS and not king.guarded(),"slam then opening")
					if not run.hp or run.enemies.is_empty():
						break
				check(run.hp==0 and king.hp>0,"stationary attack beside chest loses")

func magic():
	var mage := Run.new(Run.MAGE,4)
	mage.pos = Run.ROUTE[4]+Vector2(-2,1)
	mage.tick(0.02,Vector2.ZERO,true,false)
	check(mage.enemies[0].hp==6 and mage.shots.size()==1,"bolt in flight")
	mage.tick(0.23,Vector2.ZERO,false,false)
	check(mage.enemies[0].hp==2 and mage.enemies[1].hp==2 and mage.enemies[2].hp==8,"splash radius")
	check(mage.shots.is_empty() and mage.blast_time>0,"impact consumes bolt")
	mage.tick(0.4,Vector2.ZERO,false,false)
	check(mage.blast_time==0 and mage.enemies[0].hp==2,"no repeated damage")
	for guarded in [true,false]:
		var run := Run.new(Run.MAGE,Run.BOSS)
		var king := run.nearest()
		run.pos = king.pos+Vector2.DOWN*4
		king.mode = Enemy.REST if guarded else Enemy.WALK
		run.tick(0.1,Vector2.DOWN,true,false)
		check(run.shots.size()==1 and run.shots[0].velocity.y<0 and run.facing==Vector2.DOWN,"kite and cast")
		king.mode = Enemy.WALK if guarded else Enemy.REST
		run.tick(0.28,Vector2.ZERO,false,false)
		check(run.shots.is_empty() and king.hp==Enemy.HEALTH[Enemy.KING]-(0 if guarded else 4),"shield sampled at contact")
	var sweep := Run.new(Run.MAGE,1)
	sweep.enemies[0].pos = sweep.pos+Vector2.RIGHT*4.6
	sweep.enemies[1].pos = sweep.pos+Vector2.RIGHT*1.6
	sweep.strike()
	sweep.projectiles(1)
	check(sweep.enemies[0].hp==6 and sweep.enemies[1].hp==2,"first crossing on long step")
	sweep.strike()
	sweep.enemies[1].pos += Vector2.UP
	sweep.enemies[0].pos += Vector2.RIGHT
	sweep.projectiles(1)
	check(sweep.shots.is_empty() and sweep.enemies[0].hp==6 and sweep.enemies[1].hp==2,"miss expires at max range")

	var clear := Run.new(Run.MAGE)
	clear.nearest().hp = 4
	clear.launch(clear.pos+Vector2.UP,Vector2.DOWN,false)
	clear.strike()
	clear.projectiles(0.18)
	check(clear.enemies.is_empty() and clear.shots.is_empty() and clear.hp==Run.HEARTS,"last hit clears pending shots")

func mechanics():
	magic()
	king_at_chest()
	var distant := Run.new(Run.WARRIOR,Run.BOSS)
	distant.pos.y += 1.2
	distant.nearest().pos.y -= 0.6
	distant.nearest().timer = 0
	distant.tick(0.02,Vector2.ZERO,true,false)
	check(distant.nearest().mode==Enemy.WALK,"approach before offscreen charge")
	var bow := Run.new(Run.ARCHER,Run.BOSS)
	bow.pos = Run.ROUTE[Run.BOSS]+Vector2(6,4)
	bow.tick(0.05,Vector2.ZERO,true,false)
	check(bow.shots.is_empty(),"no distant sniping")
	bow.pos = Run.ROUTE[Run.BOSS]+Vector2(0,2)
	bow.tick(0.3,Vector2.ZERO,true,false)
	check(bow.nearest().hp==Enemy.HEALTH[Enemy.KING] and not bow.can_open_chest(),"guard and locked chest")
	# The newer arrow hits first. The older miss must stay in flight.
	var volley := Run.new(Run.ARCHER)
	volley.launch(volley.pos,Vector2.RIGHT,true)
	volley.launch(volley.pos,Vector2.UP,true)
	volley.projectiles(0.13)
	check(volley.nearest().hp==5 and volley.shots.size()==1 and volley.shots[0].velocity.x>0,"independent arrow targets")
	var melee := Run.new()
	melee.tick(0.016,Vector2.ZERO,false,true)
	melee.hurt()
	check(melee.hp==Run.HEARTS,"dodge immunity")
	melee.tick(0.25,Vector2.ZERO,false,false)
	melee.hurt()
	melee.hurt()
	check(melee.hp==Run.HEARTS-1,"one heart per hit")
	# Holding attack in place cannot win the boss fight.
	for role in 3:
		var idle := Run.new(role,Run.BOSS)
		for frame in 1800:
			idle.tick(1.0/60,Vector2.ZERO,true,false)
			if not idle.hp or idle.enemies.is_empty():
				break
		check(idle.hp==0 and not idle.enemies.is_empty(),"stationary attack loses")

func steer(dir: Vector2, role: int):
	if role == Run.MAGE:
		stick(dir.x)
		stick(dir.y,JOY_AXIS_LEFT_Y)
	else:
		var directions := [dir.x<0,dir.x>0,dir.y<0,dir.y>0]
		for i in 4:
			if role == Run.ARCHER:
				pad([JOY_BUTTON_DPAD_LEFT,JOY_BUTTON_DPAD_RIGHT,JOY_BUTTON_DPAD_UP,JOY_BUTTON_DPAD_DOWN][i],directions[i])
			else:
				key([KEY_LEFT,KEY_RIGHT,KEY_UP,KEY_DOWN][i],directions[i])

func play(role: int):
	check(game.choosing,"start in chooser")
	for i in role:
		pad(JOY_BUTTON_DPAD_RIGHT,true)
		frames(1)
		pad(JOY_BUTTON_DPAD_RIGHT,false)
		await process_frame
		frames(1)
	if role == Run.MAGE:
		tap(KEY_SPACE)
	else:
		action(JOY_BUTTON_B)
	await process_frame
	frames(1)
	check(not game.choosing and game.run.role==role,"choose "+Run.NAMES[role])
	var visited := {}
	var patterns := {}
	var retry := false
	var captured := {}
	for frame in 4200:
		var run: Run = game.run
		var stage := run.stage
		framing()
		if not visited.has(stage):
			check(run.shots.is_empty() and run.blast_time==0,"clean arrival")
		visited[stage] = true
		var target := run.pos
		var dodge := false
		var attack := false
		if run.won:
			steer(Vector2.ZERO,role)
			await process_frame
			frames(45)
			await snap(Run.NAMES[role]+"-win")
			print(Run.NAMES[role]," won in ",frame," input frames, hearts ",run.hp," courts ",visited.size()," patterns ",patterns)
			check(visited.size()==Run.ROUTE.size() and patterns.size()==2 and retry,"route, retry, both tells")
			tap(KEY_SPACE)
			check(game.choosing and game.run.stage==0,"replay to classes")
			return
		elif run.hp==0:
			steer(Vector2.ZERO,role)
			await process_frame
			check(not retry and stage==1,"only planned defeat")
			if retry:
				return
			frames(30)
			Input.action_press("east")
			Input.action_press("fire")
			frames(1)
			await process_frame
			var x = game.run.pos.x
			frames(1)
			check(game.run.shots.is_empty() and game.run.blast_time==0,"clean retry")
			check(game.run.stage==stage and game.run.role==role and game.run.hp==Run.HEARTS,"local retry")
			check(game.run.pos.x>x and game.run.swing==0 and game.run.reload==0,"retry moves without firing")
			Input.action_release("fire")
			Input.action_release("east")
			await process_frame
			retry = true
		elif run.enemies.is_empty():
			if stage==Run.BOSS:
				target = Run.CHEST
				attack = run.can_open_chest()
			else:
				target = run.gate()
				if run.pos.y < target.y+2.5:
					target.y -= 4
		elif stage==1 and not retry:
			target = run.nearest().pos
		else:
			var foe := run.nearest()
			attack = true
			if run.pos.distance_to(foe.pos)>[2.05,4.9,3.8][role]:
				target = foe.pos
			if foe.mode == Enemy.WINDUP:
				if stage==Run.BOSS:
					patterns[foe.slam] = true
				if foe.timer < 0.19 and run.cooldown<=0:
					dodge = true
					target = run.pos+foe.aim*3
			if not captured.has(stage) and (run.swing>0 or run.reload>0) and foe.flash>0:
				captured[stage]=true
				await snap(Run.NAMES[role]+str(stage))
		var delta := target-run.pos
		var dir := Vector2(signf(delta.x) if absf(delta.x)>0.21 else 0,signf(delta.y) if absf(delta.y)>0.21 else 0)
		steer(dir,role)
		if attack and not run.enemies.is_empty():
			if not Input.is_action_pressed("fire"):
				Input.action_press("fire")
		else:
			Input.action_release("fire")
			if attack:
				pad(JOY_BUTTON_B,true)
				pad(JOY_BUTTON_B,false)
		if dodge:
			pad(JOY_BUTTON_A,true)
			pad(JOY_BUTTON_A,false)
		game._process(1.0/30)
		await process_frame
	check(false,"stalled "+str([role,game.run.stage,game.run.pos,game.run.hp]))

# Keep timing outside the shipped game. Exercise the normal update and
# rendering path, without disk writes, screenshots or readbacks in samples.
func profile():
	game.choosing = false
	for stage in [0,5,Run.BOSS]:
		game.run = Run.new(Run.WARRIOR,stage)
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
				if frame%33==0:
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
			Run.PLACES[stage],times.size(),times.size()*1000.0/times.reduce(func(a,b): return a+b),
			times[times.size()>>1],times[int(times.size()*0.95)],times[-1]])
	stick(0)
	stick(0,JOY_AXIS_LEFT_Y)
	expected = true
	unload_game()
	quit()

const FILES = ["quest0.sav","quest1.sav","quest.tmp","cairn-1.sav","cairn-2.sav","cairn.tmp"]

func test():
	var home := OS.get_environment("HOME")
	var path := OS.get_user_data_dir().simplify_path()
	if not home.get_base_dir().ends_with("/cairn-key/tests/work") or not home.get_file().begins_with("test.") or not path.begins_with(home+"/"):
		printerr("Use tests/run.sh with a disposable home")
		quit(1)
		return
	folder = path
	for name in FILES:
		var file := FileAccess.open(folder.path_join(name),FileAccess.WRITE)
		file.store_string("sentinel "+name)
		file.close()
	mechanics()
	load_game()
	await process_frame
	if "--profile" in OS.get_cmdline_user_args():
		await profile()
		return
	await snap("start")
	await controls()
	movement()
	boss_motion()
	for role in 3:
		await play(role)
		unload_game()
		load_game()
		await process_frame
		if failed:
			break
	key(KEY_M)
	tap(KEY_ENTER)
	check(game.paused,"keyboard M is ordinary")
	game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
	tap(KEY_ENTER)
	check(not game.paused,"focus clears keys")
	expected = true
	key(KEY_F8)
	key(KEY_ENTER)
	key(KEY_ENTER,false)
	key(KEY_F8,false)
	game._process(0.016)
	check(not game.paused and game.choosing,"M + Start consumes menu input")
	unload_game()

func _finalize():
	if folder.is_empty():
		return
	check(expected,"unexpected exit")
	for name in FILES:
		check(FileAccess.get_file_as_string(folder.path_join(name))=="sentinel "+name,"preserved "+name)
	print("Cairn Key ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
