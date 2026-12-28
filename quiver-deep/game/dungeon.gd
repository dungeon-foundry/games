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
var explored := {}
var last_cell := Vector2i(-1, -1)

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
	# Vary the size of the whole island as well as individual clearings.
	var rooms: Array[Vector2i] = []
	var scale := rng.randi_range(0, 3)
	for y in [13, 34, 54]:
		for x in [15, 42, 68]:
			var p := Vector2i(x + rng.randi_range(-3, 3), y + rng.randi_range(-1, 1))
			rooms.append(p)
			var radius := rng.randi_range(5, 6) + scale
			carve(p, radius)
			for i in 3:
				var offset := Vector2.from_angle(rng.randf_range(0, TAU)) * radius * 0.7
				carve(p + Vector2i(offset.round()), radius / 2)
			if rooms.size() % 3 != 1:
				trail(rooms[-2], p)
			if rooms.size() > 3:
				trail(rooms[-4], p)

	var start := rng.randi_range(0, 7)
	if start >= 4:
		start += 1
	entrance = rooms[start]
	exit = rooms[8 - start]
	carve(entrance, 11)
	carve(exit, 8)
	chest = pixel(entrance + Vector2i.DOWN * 5 if stage == 1 else exit + Vector2i.RIGHT * 6)
	# Put landmarks in the water inside the loops, clear of the walking lanes.
	for y in [23, 44]:
		for x in [28, 55]:
			var p := Vector2i(x, y)
			if not open(p) and not open(p + Vector2i.UP):
				ruins.append(p)

func carve(center: Vector2i, radius: int):
	for y in range(-radius, radius + 1):
		var span := floori(sqrt(radius * radius - y * y))
		var index := (center.y + y) * SIZE.x + center.x
		for x in range(-span, span + 1):
			tiles[index + x] = 1

func trail(a: Vector2, b: Vector2):
	var side := a.direction_to(b).orthogonal()
	var bend := side * rng.randf_range(-10, 10)
	var c := a.lerp(b, 0.33) + bend
	var d := a.lerp(b, 0.67) + side * rng.randf_range(-10, 10)
	var steps := ceili(a.distance_to(b))
	for i in steps:
		var p := a.bezier_interpolate(c, d, b, float(i) / steps)
		carve(Vector2i(p.round()), 3)

func explore(hero: Vector2):
	var cell := Vector2i(hero / CELL)
	if cell == last_cell:
		return
	last_cell = cell
	for y in range(maxi(0, cell.y - 5), mini(SIZE.y, cell.y + 6)):
		for x in range(maxi(0, cell.x - 8), mini(SIZE.x, cell.x + 9)):
			var p := Vector2i(x, y)
			if not explored.has(p) and clear_ray(hero, pixel(p), true):
				explored[p] = open(p)

func discovered(p: Vector2) -> bool:
	return explored.has(Vector2i(p / CELL))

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
func clear_ray(a: Vector2, b: Vector2, see_wall := false) -> bool:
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
			return see_wall and cell == end
	return true
