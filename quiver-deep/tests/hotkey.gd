extends SceneTree

const Save = preload("res://save.gd")
const Run = preload("res://run.gd")
var folder := "user://test-guide-%d-%d" % [OS.get_process_id(), Time.get_ticks_usec()]
var game
var failed := false
var expected := false

func check(ok, what):
	if not ok:
		printerr("FAIL ", what)
		failed = true

func _initialize():
	call_deferred("test")

# FRT reports even repeats as non-echo events. Also feed Godot's frame
# snapshot so a consumed Enter cannot leak back through the pause action.
func key(code, down := true, alt := false):
	var event := InputEventKey.new()
	event.keycode = code
	event.pressed = down
	event.alt_pressed = alt
	root.push_input(event)
	if code == KEY_ENTER:
		if down:
			Input.action_press("pause")
		else:
			Input.action_release("pause")

func test():
	if DirAccess.make_dir_absolute(folder) != OK:
		quit(1)
		return
	game = preload("res://main.tscn").instantiate()
	game.saves = Save.new(folder)
	root.add_child(game)
	await process_frame
	var dir := DirAccess.open(folder)
	var first = game.saves.read_slot(Save.SLOTS[0])
	dir.make_dir(Save.TEMP)
	key(KEY_M)
	key(KEY_ENTER)
	await process_frame
	check(game.paused and not game.unsaved, "keyboard M with Start only pauses")
	key(KEY_M, false)
	key(KEY_F8)
	key(KEY_ENTER)
	await process_frame
	check(game.paused and not game.unsaved, "already held Start cannot repeat into a chord")
	key(KEY_ENTER, false)
	game.notification(Node.NOTIFICATION_APPLICATION_FOCUS_OUT)
	key(KEY_ENTER)
	key(KEY_ENTER, false)
	await process_frame
	check(not game.paused and not game.unsaved, "focus loss releases Guide")
	for code in [KEY_F8, KEY_ENTER]:
		var event := InputEventKey.new()
		event.keycode = code
		event.pressed = true
		Input.parse_input_event(event)
	Input.flush_buffered_events()
	key(KEY_C)
	key(KEY_Z)
	await process_frame
	check(game.unsaved and not game.paused and game.run.clock == 0, "polled chord consumes play inputs")
	for code in [KEY_ENTER, KEY_F8]:
		var event := InputEventKey.new()
		event.keycode = code
		event.pressed = false
		Input.parse_input_event(event)
	Input.flush_buffered_events()
	key(KEY_F8)
	key(KEY_ENTER)
	await process_frame
	key(KEY_C, false)
	key(KEY_Z, false)
	dir.remove(Save.TEMP)
	for i in 3:
		key(KEY_F8)
		key(KEY_ENTER)
		key(KEY_F4, true, true)
		game.notification(Node.NOTIFICATION_WM_CLOSE_REQUEST)
		await process_frame
	check(not game.paused and game.saves.sequence == 1, "repeated keys and duplicate closes ignored")
	key(KEY_F4, false)
	key(KEY_F8, false)
	key(KEY_ENTER, false)
	key(KEY_ENTER)
	key(KEY_ENTER, false)
	await process_frame
	check(game.paused, "fresh Start still pauses")
	dir.make_dir(Save.TEMP)
	game.choice = 1
	game.quit_anyway = true
	key(KEY_ENTER)
	key(KEY_F8)
	key(KEY_ENTER, false)
	key(KEY_F8, false)
	await process_frame
	check(game.paused and not game.quit_anyway and game.unsaved, "both edges before pause cannot discard")
	game.start(Run.new(34, 5))
	game.run.chest = Run.READY
	game.run.hero = game.run.map.chest
	game.run.open_chest(game.run.map.pixel(game.run.map.entrance))
	game.choice = 0
	game.confirming = true
	key(KEY_F8)
	key(KEY_ENTER)
	key(KEY_ENTER, false)
	key(KEY_F8, false)
	key(KEY_C)
	await process_frame
	check(game.confirming and game.run.offers and not game.run.snapshot().taken, "failed exit preserves reward")
	check(game.saves.read_slot(Save.SLOTS[0]) == first, "original save intact")
	key(KEY_C, false)
	dir.remove(Save.TEMP)
	expected = true
	key(KEY_F8)
	key(KEY_ENTER)
	key(KEY_F4, true, true)
	game.notification(Node.NOTIFICATION_WM_CLOSE_REQUEST)
	key(KEY_ENTER, false)
	key(KEY_F8, false)
	create_timer(0.25).timeout.connect(func():
		check(false, "successful chord did not quit")
		quit(1))

func _finalize():
	check(expected, "premature quit")
	var saves := Save.new(folder)
	var restored := saves.restore()
	check(restored and restored.stage == 5 and restored.chest == Run.HIDDEN and restored.bow.stats() == Run.Bow.new().stats(), "resume at stage start with unspent reward")
	check(saves.sequence == 2, "one write on clean exit")
	var dir := DirAccess.open(folder)
	if dir:
		for name in Save.SLOTS:
			if dir.file_exists(name):
				dir.remove(name)
		if dir.dir_exists(Save.TEMP):
			dir.remove(Save.TEMP)
		DirAccess.remove_absolute(folder)
	print("Handheld exit ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
