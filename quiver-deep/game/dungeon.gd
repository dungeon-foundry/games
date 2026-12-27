extends RefCounted

const CELL = 16
const SIZE = Vector2i(84, 68)
const DIRS = [Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT, Vector2i.UP]

var tiles := PackedByteArray()
var entrance: Vector2i
var ruins: Array[Vector2i] = []
var rng := RandomNumberGenerator.new()
var chest: Vector2
var exit: Vector2i
var arena: Rect2

func _init(layout_seed: int, stage := 1):
	rng.seed = layout_seed
	tiles.resize(SIZE.x * SIZE.y)
	var center := SIZE / 2
	if stage % 3 == 0:
		# Flat walls give a charging stag a reliable stopping point. Keep the
		# central caster in range even from the far corners of the arena.
		var half := Vector2i(6, 6) if stage == 6 else Vector2i(7, 5)
		arena = Rect2(Vector2((center - half) * CELL), Vector2((half * 2 + Vector2i.ONE) * CELL))
		for y in range(-half.y, half.y + 1):
			for x in range(-half.x, half.x + 1):
				if stage == 9 and absi(x) + absi(y) > 10:
					continue
				tiles[(center.y + y) * SIZE.x + center.x + x] = 1
		entrance = center + Vector2i.LEFT * 5
		exit = center + Vector2i.RIGHT * (half.x - 1)
		chest = pixel(exit + Vector2i.DOWN * 3)
		return
	var radii := Vector2(center - Vector2i(2, 2))
	var phase := rng.randf_range(0, TAU)
	var bend := rng.randf_range(0, TAU)
	var heading := Vector2.from_angle(rng.randf_range(0, TAU))
	entrance = center - Vector2i((heading * radii * 0.45).round())
	exit = center + Vector2i((heading.rotated(rng.randf_range(-0.45, 0.45)) * radii * 0.59).round())
	# Put the optional detour across the trail in the open starting meadow.
	var trail := exit - entrance
	var side := Vector2i.UP if absi(trail.x) > absi(trail.y) else Vector2i.RIGHT
	chest = pixel(entrance + side * (10 if rng.randi() % 2 else -10))

	if stage > 1:
		chest = pixel(exit + side * 3)

	# Slow curves give the coast bays and headlands without single-tile noise.
	for y in SIZE.y:
		for x in SIZE.x:
			var tile := Vector2i(x, y)
			var v := Vector2(tile - center) / radii
			var a := v.angle()
			var shore := 0.84 + 0.08 * sin(3 * a + phase) + 0.055 * cos(5 * a + bend) + 0.035 * sin(8 * a - phase)
			if v.length() <= shore or (tile - entrance).length() <= 12 or (tile - exit).length() <= 5:
				tiles[y * SIZE.x + x] = 1

	# Leave a continuous lane around each ruin, including on the cliff side.
	for attempt in 320:
		var p := Vector2i(rng.randi_range(9, SIZE.x - 10), rng.randi_range(9, SIZE.y - 10))
		var reach := rng.randi_range(3, 5)
		if (p - entrance).length() < reach + 12 or (p - exit).length() < reach + 6:
			continue
		if not clear_disk(p, reach + 5):
			continue
		ruins.append(p)
		var axis := Vector2.from_angle(rng.randf_range(0, TAU))
		for y in range(-reach, reach + 1):
			for x in range(-reach, reach + 1):
				var offset := Vector2(x, y)
				var along := offset.dot(axis)
				var across := offset.cross(axis)
				var curve := 0.05 * along * along
				# A broad, rounded foot and a narrower, curving tip.
				if Vector2(along / reach, (across - curve) / (2.1 + along * 0.16)).length_squared() <= 1:
					tiles[(p.y + y) * SIZE.x + p.x + x] = 0
		if ruins.size() == 12:
			break

func clear_disk(p: Vector2i, radius: int) -> bool:
	for y in range(-radius, radius + 1):
		for x in range(-radius, radius + 1):
			if x * x + y * y <= radius * radius and not open(p + Vector2i(x, y)):
				return false
	return true

func open(p: Vector2i) -> bool:
	return p.x >= 0 and p.y >= 0 and p.x < SIZE.x and p.y < SIZE.y and tiles[p.y * SIZE.x + p.x] == 1

func pixel(p: Vector2i) -> Vector2:
	return Vector2(p * CELL) + Vector2.ONE * (CELL / 2)

func walkable(p: Vector2) -> bool:
	for offset in [Vector2(-5, -5), Vector2(5, -5), Vector2(-5, 5), Vector2(5, 5)]:
		if not open(Vector2i(((p + offset) / CELL).floor())):
			return false
	return true

func slide(p: Vector2, motion: Vector2) -> Vector2:
	var start := p
	if motion.x and walkable(p + Vector2(motion.x, 0)):
		p.x += motion.x
	if motion.y and walkable(p + Vector2(0, motion.y)):
		p.y += motion.y
	# A cardinal input grazing a corner should slide past the last few pixels.
	if p == start and motion != Vector2.ZERO and (motion.x == 0 or motion.y == 0):
		var side := motion.orthogonal().normalized()
		for sign_side in [-1, 1]:
			var offset: Vector2 = side * sign_side
			if walkable(p + motion + offset * 5):
				var step := p + offset * minf(motion.length(), 5)
				if walkable(step):
					return step
	return p

# Visit each tile crossed by an aim ray, even a sliver near a corner.
func clear_ray(a: Vector2, b: Vector2) -> bool:
	var cell := Vector2i((a / CELL).floor())
	var end := Vector2i((b / CELL).floor())
	var step := (b - a).sign()
	var edge := (Vector2(cell) + Vector2(maxf(step.x, 0), maxf(step.y, 0))) * CELL
	var t := Vector2(INF, INF)
	var dt := Vector2(INF, INF)
	if a.x != b.x:
		t.x = (edge.x - a.x) / (b.x - a.x)
		dt.x = CELL / absf(b.x - a.x)
	if a.y != b.y:
		t.y = (edge.y - a.y) / (b.y - a.y)
		dt.y = CELL / absf(b.y - a.y)
	while cell != end:
		if cell.x != end.x and cell.y != end.y and is_equal_approx(t.x, t.y):
			if not open(cell + Vector2i(int(step.x), 0)) or not open(cell + Vector2i(0, int(step.y))):
				return false
		if cell.y == end.y or (cell.x != end.x and t.x < t.y):
			cell.x += int(step.x)
			t.x += dt.x
		else:
			cell.y += int(step.y)
			t.y += dt.y
		if not open(cell):
			return false
	return true
