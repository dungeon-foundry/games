extends RefCounted

const Island = preload("res://island.gd")
const SPOTS = [Vector2i(1,1), Vector2i(-3,2), Vector2i(3,-2)]
const CHEST = Vector2i(-2,-2)
const RIGHT := Vector2(1,-1)
const DOWN := Vector2(1,1)
var pos := Vector2.ZERO
var facing := Vector2i.ONE
var cuts := {}
var gems := 0
var won := false

static func walkable(p: Vector2i) -> bool:
	return p != CHEST and Island.free_cell(p)

static func diggable(p: Vector2i) -> bool:
	return walkable(p) and Island.surface(p) > 0

func move(dir: Vector2, delta: float):
	var step := (RIGHT*dir.x + DOWN*dir.y).normalized()
	facing = Vector2i(step.round())
	step *= 3.6 * delta
	# Slide around the corners of trees and shoreline cells.
	if walkable(Vector2i((pos + step).round())):
		pos += step
	else:
		for axis in [Vector2(step.x, 0), Vector2(0, step.y)]:
			if walkable(Vector2i((pos + axis).round())):
				pos += axis

func found(index: int) -> bool:
	return (gems & (1 << index)) != 0

func count() -> int:
	return int(found(0)) + int(found(1)) + int(found(2))

func target() -> Vector2i:
	# A child can approach a glint from any side, even standing on it.
	for i in SPOTS.size():
		if not found(i) and pos.distance_to(SPOTS[i]) <= 1.55:
			return SPOTS[i]
	if pos.distance_to(CHEST) <= 1.55:
		return CHEST
	return Vector2i(pos.round()) + facing

func collect(p: Vector2i):
	var i := SPOTS.find(p)
	if i >= 0:
		gems |= 1 << i

func snapshot() -> Dictionary:
	var holes := []
	for p in cuts:
		holes.append([p.x, p.y])
	return {"version":1, "x":pos.x, "z":pos.y, "dx":facing.x, "dz":facing.y,
		"holes":holes, "gems":gems, "won":won}

static func whole(value, low: int, high: int) -> bool:
	return (value is int or value is float) and value >= low and value <= high and value == int(value)

static func from_snapshot(data: Dictionary):
	if not whole(data.get("version"), 1, 1) or not whole(data.get("gems"), 0, 7):
		return null
	if not data.get("won") is bool or (data.won and data.gems != 7):
		return null
	for key in ["x", "z"]:
		if typeof(data.get(key)) not in [TYPE_FLOAT, TYPE_INT] or not (absf(data[key]) < 8):
			return null
	if not whole(data.get("dx"), -1, 1) or not whole(data.get("dz"), -1, 1):
		return null
	var run = new()
	run.pos = Vector2(data.x, data.z)
	run.facing = Vector2i(data.dx, data.dz)
	if not walkable(Vector2i(run.pos.round())) or run.facing == Vector2i.ZERO:
		return null
	run.gems = int(data.gems)
	run.won = data.won
	if not data.get("holes") is Array:
		return null
	for pair in data.holes:
		if not pair is Array or pair.size() != 2 or not whole(pair[0], -6, 7) or not whole(pair[1], -6, 5):
			return null
		var cell := Vector2i(pair[0], pair[1])
		if not diggable(cell) or run.cuts.has(cell):
			return null
		run.cuts[cell] = true
		var index := SPOTS.find(cell)
		if index >= 0 and not run.found(index):
			return null
	return run
