extends RefCounted

const Run = preload("res://run.gd")
const SLOTS = ["cairn-1.sav", "cairn-2.sav"]
const TEMP = "cairn.tmp"
const MAX_SEQUENCE = 2147483647
const MAX_BYTES = 16384

var folder: String
var locked := true
var sequence := 0
var originals := []

func _init(path := "user://"):
	folder = path

# Empty string means absent. Unreadable and empty files must block writes.
func read_slot(name: String):
	var directory := DirAccess.open(folder)
	if not directory or directory.dir_exists(name):
		return null
	var file := FileAccess.open(folder.path_join(name), FileAccess.READ)
	if not file:
		return "" if FileAccess.get_open_error() == ERR_FILE_NOT_FOUND else null
	var size := file.get_length()
	if size <= 0 or size > MAX_BYTES:
		return null
	var bytes := file.get_buffer(size)
	var value := bytes.get_string_from_utf8()
	if bytes.size() != size or value.to_utf8_buffer() != bytes:
		return null
	return value

func restore() -> Run:
	sequence = 0
	originals.clear()
	locked = OS.has_feature("web") and not OS.is_userfs_persistent()
	var latest: Run
	for name in SLOTS:
		var raw = read_slot(name)
		originals.append(raw)
		if raw == "":
			continue
		var parts: PackedStringArray = raw.split("\n", true, 1) if raw != null else PackedStringArray()
		if parts.size() != 2 or parts[1].sha256_text() != parts[0]:
			locked = true
			continue
		var data = JSON.parse_string(parts[1])
		if not data is Dictionary or not data.get("run") is Dictionary or not Run.whole(data.get("seq"), 1, MAX_SEQUENCE):
			locked = true
			continue
		var seq := int(data.seq)
		var restored = Run.from_snapshot(data.run)
		if not restored or seq == sequence:
			locked = true
			continue
		if seq > sequence:
			sequence = seq
			latest = restored
	return latest

func store(run: Run) -> bool:
	if locked or sequence >= MAX_SEQUENCE:
		return false
	# A second instance or a failed import must never clobber either slot.
	for i in SLOTS.size():
		if read_slot(SLOTS[i]) != originals[i]:
			locked = true
			return false
	var payload := JSON.stringify({"seq": sequence + 1, "run": run.snapshot()}, "", true, true)
	var record := payload.sha256_text() + "\n" + payload
	var directory := DirAccess.open(folder)
	if not directory or directory.dir_exists(TEMP):
		return false
	if directory.file_exists(TEMP) and directory.remove(TEMP) != OK:
		return false
	var file := FileAccess.open(folder.path_join(TEMP), FileAccess.WRITE)
	if not file:
		return false
	file.store_string(record)
	file.flush()
	var error := file.get_error()
	file.close()
	if error != OK or read_slot(TEMP) != record:
		return false
	var index := sequence % SLOTS.size()
	if directory.rename(TEMP, SLOTS[index]) != OK:
		return false
	originals[index] = record
	sequence += 1
	return true
