extends RefCounted

# One attack owns the entire arena at a time. Its warning, collision and
# recovery all use the same locked positions, even when the hero dodges.
enum { REST, WARN, ACTIVE }
enum { CHARGE, STAMP, SWEEP, ERUPT, RING }
const INK = Color("19142e")
const HOT = Color("ff525c")
const GOLD = Color("ffe477")
const MINT = Color("63ffcc")
const ICE = Color("8debff")
const ASH = Color("843450")
const ORANGE = Color("ff8735")
const LEAF = Color("94e34f")

var stage: int
var arena: Rect2
var state := REST
var move := CHARGE
var phase := 1
var timer := 0.6
var duration := 0.6
var turn := 0
var _special_parity := 1
var origin: Vector2
var end: Vector2
var gap: float
var vertical := false
var marks: Array[Vector2] = []
var spent := false
var failed := false
var radius: float
var front: float

func _init(bounds: Rect2, level: int):
	stage = level
	arena = bounds

func exposed() -> bool:
	return state == REST and turn > 0 and not failed

func enter(next: int, seconds: float):
	state = next
	duration = seconds
	timer = seconds

# Always ask for a step, even if the hero parked inside the previous gap.
# From either extreme the new lane is within 60 px.
func lane_offset(side: float) -> float:
	var distance := absf(side)
	var target := 48.0 if distance < 18 else distance - 50
	return target if side >= 0 else -target

func warn(body, hero: Vector2):
	var center := arena.get_center()
	origin = body.pos
	spent = false
	failed = false
	marks.clear()
	# Start the new pattern on the next warning, leaving the current attack intact.
	if phase == 1 and body.hp * 2 <= body.max_hp:
		phase = 2
		_special_parity = turn % 2
	var special := turn % 2 == _special_parity
	enter(WARN, 1.15 if phase == 1 else 0.95)
	match stage:
		3:
			if phase == 2 and special:
				move = STAMP
				# Lock the shockwave under the archer, even at the wall.
				marks.append(hero)
				radius = 38
			else:
				move = CHARGE
				radius = 18 if phase == 1 else 22
				var dir := origin.direction_to(hero)
				if not dir:
					dir = Vector2.RIGHT
				# Ray to the first wall, leaving room for the hooves.
				var walls := arena.grow(-11)
				var corner := walls.get_center() + walls.size * dir.sign() / 2
				var dx := (corner.x - origin.x) / dir.x if dir.x else INF
				var dy := (corner.y - origin.y) / dir.y if dir.y else INF
				end = origin + dir * minf(dx, dy)
		6:
			move = SWEEP
			vertical = phase == 2 and special
			var axis := Vector2.DOWN if vertical else Vector2.RIGHT
			var half := arena.size.dot(axis) * 0.5
			# Sweep from both ends of each axis in the second phase.
			var reverse := special if phase == 1 else (turn / 2) % 2 == 1
			origin = center + axis * (half if reverse else -half)
			end = center * 2 - origin
			var side := hero.x - center.x if vertical else hero.y - center.y
			gap = (center.x if vertical else center.y) + lane_offset(side)
			radius = 20 if phase == 1 else 16
		9:
			if not special:
				move = ERUPT
				vertical = false
				radius = 29 if phase == 1 else 35
				marks.append(hero)
				var axis := Vector2.RIGHT if phase == 1 else Vector2.DOWN
				for sign_side in [-1, 1]:
					var p: Vector2 = hero + axis * 68 * sign_side
					if arena.has_point(p):
						marks.append(p)
			else:
				move = RING
				# A broad break on both sides of the wave. Even from a
				# corner, the nearer lane is within a short walk.
				vertical = phase == 2
				var lane := center.x if vertical else center.y
				gap = lane + lane_offset((hero.x if vertical else hero.y) - lane)
				radius = 22 if phase == 1 else 18
				front = 0
	turn += 1

func advance(body, hero: Vector2, delta: float) -> bool:
	timer -= delta
	if state == REST:
		# Return from the wall without contact damage before stamping again.
		if stage == 3 and timer < 0.55:
			body.pos = body.pos.move_toward(arena.get_center(), 300 * delta)
		if timer <= 0:
			warn(body, hero)
		return false
	if state == WARN:
		if timer > 0:
			return false
		match move:
			CHARGE: enter(ACTIVE, origin.distance_to(end) / (290 if phase == 1 else 350))
			SWEEP: enter(ACTIVE, origin.distance_to(end) / (135 if phase == 1 else 165))
			RING: enter(ACTIVE, 1.15 if phase == 1 else 0.95)
			_: enter(ACTIVE, 0.18)
	var progress := 1.0 - maxf(timer, 0) / duration
	var hit := false
	match move:
		CHARGE:
			body.pos = origin.lerp(end, progress)
			hit = body.pos.distance_to(hero) <= radius
		STAMP, ERUPT:
			for mark in marks:
				if mark.distance_to(hero) <= radius:
					hit = true
		SWEEP:
			var p := origin.lerp(end, progress)
			front = p.y if vertical else p.x
			var along := hero.y if vertical else hero.x
			var across := hero.x if vertical else hero.y
			hit = absf(along - front) <= 7 and absf(across - gap) > radius
		RING:
			front = progress * arena.size.length() / 2
			hit = absf(hero.distance_to(origin) - front) <= 7 and absf((hero.x if vertical else hero.y) - gap) > radius
	if timer <= 0:
		enter(REST, 2.0 if move == CHARGE else 1.65)
	if hit and not spent:
		spent = true
		return true
	return false

func stroke(c, a: Vector2, b: Vector2, color: Color, width := 2):
	c.draw_line(a.round(), b.round(), INK, width + 2)
	c.draw_line(a.round(), b.round(), color, width)

func circle(c, p: Vector2, r: float, color: Color):
	c.draw_arc(p, r, 0, TAU, 48, INK, 4)
	c.draw_arc(p, r, 0, TAU, 48, color, 2)

func chevron(c, p: Vector2, dir: Vector2, color: Color):
	for side in [-1, 1]:
		stroke(c, p - dir * 4 + dir.orthogonal() * side * 4, p, color)

func draw_attack(c, offset: Vector2):
	var p := origin + offset
	var wind := state == WARN
	var pulse := GOLD if wind and int(timer * 8) % 2 else HOT
	match move:
		CHARGE:
			var dir := origin.direction_to(end)
			var side := dir.orthogonal() * radius
			c.draw_line(p, end + offset, Color(HOT, 0.26), radius * 2)
			for sign_side in [-1, 1]:
				stroke(c, p + side * sign_side, end + offset + side * sign_side, pulse)
			for i in range(24, int(origin.distance_to(end)), 19):
				chevron(c, p + dir * i, dir, GOLD)
		ERUPT, STAMP:
			for mark in marks:
				var at := mark + offset
				c.draw_circle(at, radius, Color(HOT, 0.26 if wind else 0.8))
				circle(c, at, radius, pulse)
				if wind:
					circle(c, at, maxf(1, radius * timer / duration), GOLD)
				else:
					for x in [-12, 0, 12]:
						stroke(c, at + Vector2(x, 8), at + Vector2(x, -18 + absi(x)), GOLD, 5)
		SWEEP, RING:
			var axis := Vector2.DOWN if vertical else Vector2.RIGHT
			var side := Vector2.RIGHT if vertical else Vector2.DOWN
			var center := arena.get_center()
			var lane := center + side * (gap - center.dot(side)) + offset
			var span := axis * arena.size.dot(axis) / 2
			for sign_side in [-1, 1]:
				var edge: Vector2 = lane + side * radius * sign_side
				stroke(c, edge - span, edge + span, MINT, 1)
				for i in [-64, 0, 64]:
					chevron(c, edge + axis * i - side * sign_side * 8, -side * sign_side, MINT)
			if move == SWEEP:
				var dir := origin.direction_to(end)
				var at := p if wind else p + axis * (front - origin.dot(axis))
				for sign_side in [-1, 1]:
					var edge: Vector2 = at + side * (gap - origin.dot(side) + sign_side * radius)
					var wall: Vector2 = at + side * sign_side * arena.size.dot(side) / 2
					stroke(c, edge, wall, pulse, 11)
					stroke(c, edge, wall, ICE, 4)
					for i in range(5, int(edge.distance_to(wall)), 15):
						chevron(c, edge + side * i * sign_side + dir * 10, dir, GOLD)
				if wind:
					for i in range(20, int(span.length() * 2), 28):
						chevron(c, p + dir * i, dir, pulse)
			else:
				var r := 16 + 32 * fmod((duration - timer) * 2, 1) if wind else front
				for i in 64:
					var a := Vector2.from_angle(i * TAU / 64) * r
					var b := Vector2.from_angle((i + 1) * TAU / 64) * r
					if absf((origin + a).dot(side) - gap) > radius:
						stroke(c, p + a, p + b, pulse, 3 if wind else 9)

func box(c, at: Vector2, x: int, y: int, w: int, h: int, color: Color):
	c.draw_rect(Rect2(at + Vector2(x, y), Vector2(w, h)), color)

func draw(c, offset: Vector2, body, clock: float):
	if state != REST:
		draw_attack(c, offset)
	var p: Vector2 = body.pos.round() + offset
	box(c, p, -13, 7, 26, 4, INK)
	var flare := HOT if phase == 2 else GOLD
	var fill := Color.WHITE if body.flash > 0 else [LEAF, ICE, ORANGE][stage / 3 - 1] as Color
	var crouch := state == WARN and int(timer * 7) % 2 == 0
	if crouch:
		p.y += 2
	if exposed():
		for i in 3:
			var star := p + Vector2.from_angle(clock * 4 + TAU * i / 3) * Vector2(16, 5) - Vector2(0, 20)
			box(c, star.round(), -2, -1, 5, 2, GOLD)
			box(c, star.round(), -1, -2, 2, 5, Color.WHITE)
	for side in [-1, 1]:
		match stage:
			3:
				# Forked, leaf-tipped antlers and cloven hooves.
				var root := p + Vector2(6 * side, -7)
				var fork := p + Vector2(18 * side, -15)
				stroke(c, root, fork, GOLD, 4)
				stroke(c, fork, fork + Vector2(3 * side, -10), GOLD, 3)
				stroke(c, fork - Vector2(7 * side, -4), fork + Vector2(-7 * side, -8), GOLD, 3)
				stroke(c, fork, fork + Vector2(8 * side, -3), flare, 3)
				box(c, p, side * 21 - 3, -27, 6, 4, fill)
				box(c, p, side * 7 - 3, 4, 6, 7, INK)
				box(c, p, side * 7 - 2, 5, 4, 4, GOLD)
			6:
				# Floating pauldrons and a three-spired ice crown.
				box(c, p, side * 14 - 5, -6, 10, 14, INK)
				box(c, p, side * 14 - 4, -5, 8, 8, fill)
				box(c, p, side * 14 - 3, 4, 6, 3, Color("537ad9"))
				stroke(c, p + Vector2(side * 7, -9), p + Vector2(side * 11, -21), fill, 5)
				stroke(c, p + Vector2(side * 7, -9), p + Vector2(0, -25), fill, 5)
			9:
				# Articulated bat wings with hot ribs and a swept horn.
				var joint := p + Vector2(21 * side, -18 + round(sin(clock * 5) * 4))
				for i in 3:
					var tip := p + Vector2(side * (14 + i * 8), 9 - i * 5)
					stroke(c, joint, tip, ASH, 8)
					stroke(c, joint, tip, ORANGE, 1)
				stroke(c, p + Vector2(side * 6, -2), joint, fill, 4)
				stroke(c, p + Vector2(side * 5, -6), p + Vector2(side * 9, -18), GOLD, 4)
	box(c, p, -11, -10, 22, 18, INK)
	box(c, p, -9, -9, 18, 14, fill)
	box(c, p, -7, -5, 14, 6, INK)
	for side in [-1, 1]:
		box(c, p, side * 4 - 1, -4, 3, 3, flare)
	match stage:
		3:
			box(c, p, -5, 1, 10, 6, GOLD)
			box(c, p, -3, 2, 6, 3, INK)
		6:
			box(c, p, -10, -12, 20, 4, fill)
			box(c, p, -2, -13, 4, 5, flare)
			box(c, p, -6, 2, 12, 4, Color("537ad9"))
		9:
			box(c, p, -7, 1, 14, 8, ASH)
			for x in [-5, 3]:
				box(c, p, x, 2, 2, 4, Color.WHITE)
			box(c, p, -2, 4, 4, 4, flare)
	if not exposed():
		# Segmented metal guard. A hit lights all four plates, a miss
		# shatters the guard and reveals the circling stun stars instead.
		for i in 4:
			var a := PI * 0.5 * i + 0.12
			c.draw_arc(p, 18, a, a + 1.32, 10, INK, 5)
			c.draw_arc(p, 18, a, a + 1.32, 10, Color.WHITE if body.block_flash > 0 else Color("94a7c7"), 3)
	if body.ticks:
		box(c, p, 11, -12, 6, 6, INK)
		box(c, p, 12, -11, 4, 4, ORANGE)
