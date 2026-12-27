extends SceneTree

const Save = preload("res://save.gd")
const Run = preload("res://run.gd")
var failed := false
var folder := "user://test-quiver-%d-%d" % [OS.get_process_id(), Time.get_ticks_usec()]

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func put(name: String, data: String):
	var file := FileAccess.open(folder.path_join(name), FileAccess.WRITE)
	file.store_string(data)
	file.close()

func _initialize():
	if DirAccess.make_dir_absolute(folder) != OK:
		quit(1)
		return
	var saves := Save.new(folder)
	var run := Run.new(7)
	check(saves.restore() == null and not saves.locked, "empty install")
	check(saves.store(run), "first checkpoint")
	run.hero = run.map.chest
	run.open_chest(run.map.pixel(run.map.entrance))
	run.equip(1)
	run.health = 1
	check(saves.store(run), "chosen bow")
	var next := Save.new(folder)
	var restored := next.restore()
	check(restored != null and restored.snapshot() == run.snapshot(), "latest gear, chest and seed")
	check(restored != null and restored.health == 5 and restored.clock == 0, "fresh fight")
	var directory := DirAccess.open(folder)
	directory.make_dir(Save.TEMP)
	var before = saves.read_slot(Save.SLOTS[0])
	check(not next.store(Run.new(9, 6)) and saves.read_slot(Save.SLOTS[0]) == before, "write failure leaves backup")
	directory.remove(Save.TEMP)
	put(Save.TEMP, "interrupted")
	check(next.store(Run.new(9, 6)), "retry after interrupted write")
	check(not saves.store(run), "stale session cannot overwrite newer progress")
	check(saves.restore().stage == 6, "third checkpoint rotates")
	var win := Run.new(10, 9)
	win.finish()
	check(saves.store(win) and next.restore().won, "victory persists")
	check(next.store(win.next_floor(11)) and saves.restore().stage == 1, "intentional replay supersedes victory")

	var invalid := run.snapshot()
	invalid.version += 1
	var payload := JSON.stringify({"seq": 5, "run": invalid})
	var other = saves.read_slot(Save.SLOTS[1])
	for damaged in ["", "truncated", "X" + saves.read_slot(Save.SLOTS[0]).substr(1),
			payload.sha256_text() + "\n" + payload, "a".repeat(Save.MAX_BYTES + 1)]:
		put(Save.SLOTS[0], damaged)
		var backup := saves.restore()
		check(backup != null and backup.won and saves.locked, "recover backup read-only")
		check(not saves.store(run) and saves.read_slot(Save.SLOTS[1]) == other, "protect good slot")
		check(FileAccess.get_file_as_string(folder.path_join(Save.SLOTS[0])) == damaged, "preserve rejected import")
	put(Save.SLOTS[1], "bad")
	check(saves.restore() == null and not saves.store(run), "no usable slot stays read-only")
	for name in Save.SLOTS:
		directory.remove(name)
	DirAccess.remove_absolute(folder)
	print("Checkpoints ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
