extends RefCounted

const Dungeon = preload("res://dungeon.gd")
const ASSIST = deg_to_rad(15.0)
const VIEW = Vector2(160, 120)
enum { SLIME, BAT, MAGE }

enum { FROST, NEEDLE, ECHO, EMBER }

class Bow:
	var kind: int
	var power: int
	var rate: int
	var strength: int
	var tier: int

	func _init(type := FROST, damage := 1, speed := 3, rank := 1):
		tier = rank
		kind = type
		power = damage
		rate = speed
		strength = 6 - power - rate

	func interval() -> float:
		return [0.44, 0.32, 0.22][rate - 1]

	func impact() -> int:
		return 2 * (power + tier)

class Enemy:
	var pos: Vector2
	var kind: int
	var hp: int
	var max_hp: int
	var chilled := false
	var frost := 0.0
	var burn := 0
	var ticks := 0
	var pulse := 0.0
	var flash := 0.0
	var wait: float
	var windup := 0.0
	var dash := 0.0
	var aim := Vector2.ZERO
	var pursuing := false

	func _init(p, type, delay, tier := 1):
		pos = p
		kind = type
		wait = delay
		max_hp = [16, 8, 12][kind] + 2 * (tier - 1)
		hp = max_hp

class Shot:
	var pos: Vector2
	var velocity: Vector2
	var hostile: bool
	var life := 1.5
	var bow: Bow
	var hit := []
	var returning := false

	func _init(p, dir, weapon: Bow):
		bow = weapon
		hostile = bow == null
		pos = p
		velocity = dir * (105 if hostile else 240)

enum { HIDDEN, READY, TAKEN, SKIP }
var chest := HIDDEN
var bow := Bow.new()
var offers: Array[Bow] = []
var map: Dungeon
var hero: Vector2
var facing := Vector2.RIGHT
var moving := false
var aim_locked := false
var shots: Array[Shot] = []
var enemies: Array[Enemy] = []
var health := 5
var immune := 0.0
var reload := 0.0
var clock := 0.0
var depth: int
var tier: int
var load_count: int
var origin: Vector2

func _init(layout_seed: int, floor_number := 1, workload := 0):
	depth = floor_number
	tier = mini(3, (depth + 1) / 2)
	map = Dungeon.new(layout_seed)
	hero = map.pixel(map.entrance)
	load_count = workload
	if workload:
		chest = SKIP
		map.ruins.clear()
		var middle := Dungeon.SIZE / 2
		map.carve(middle, Vector2i(12, 9))
		origin = map.pixel(middle)
		hero = origin
		for i in workload:
			spawn(i)
		return
	enemies.append(Enemy.new(hero + Vector2(128, 0), BAT, 0.7, tier))
	enemies.append(Enemy.new(hero + Vector2(-112, 72), SLIME, 0.4, tier))
	for attempt in 240:
		var cell := Vector2i(map.rng.randi_range(1, Dungeon.SIZE.x - 2), map.rng.randi_range(1, Dungeon.SIZE.y - 2))
		var p := map.pixel(cell)
		if p.distance_to(hero) < 225 or not map.clear_disk(cell, 2):
			continue
		if enemies.any(func(e): return e.pos.distance_squared_to(p) < 64 * 64):
			continue
		enemies.append(Enemy.new(p, enemies.size() % 3, 0.7, tier))
		if enemies.size() == 36:
			break

func next_floor(layout_seed: int):
	var next = get_script().new(layout_seed, depth + 1)
	next.bow = bow
	if chest == TAKEN:
		next.chest = SKIP
	return next

func open_chest(previous: Vector2):
	if hero.distance_squared_to(map.chest) >= 196 or previous.distance_squared_to(map.chest) < 196:
		return
	chest = TAKEN
	aim_locked = false
	offers.append(bow)
	var kinds := [FROST, NEEDLE, ECHO, EMBER]
	kinds.erase(bow.kind)
	var heavy := map.rng.randi_range(0, 1)
	for i in 2:
		var kind = kinds.pop_at(map.rng.randi_range(0, kinds.size() - 1))
		# Six pips total. Improving any stat costs another.
		var power := 3 if i == heavy else map.rng.randi_range(1, 2)
		var rate := map.rng.randi_range(maxi(1, 3 - power), mini(3, 5 - power))
		offers.append(Bow.new(kind, power, rate, tier))

func equip(index: int):
	bow = offers[index]
	offers.clear()

func spawn(i: int):
	var angle := TAU * i / load_count + clock
	var offset := Vector2.from_angle(angle) * Vector2(112, 80)
	enemies.append(Enemy.new(origin + offset, i % 3, map.rng.randf_range(0.1, 1.0)))

func target() -> Vector2:
	var best := INF
	var dir := facing
	for e in enemies:
		var diff := e.pos - hero
		if e.hp <= 0 or absf(diff.x) > VIEW.x or absf(diff.y) > VIEW.y:
			continue
		var distance := diff.length_squared()
		# Keep spawn order on ties. Allow for float rounding at the cone edge.
		if distance == 0 or distance >= best or absf(facing.angle_to(diff)) > ASSIST + 0.000001:
			continue
		if map.clear_ray(hero, e.pos):
			best = distance
			dir = diff.normalized()
	return dir

func hurt():
	if immune <= 0:
		immune = 1.1
		if not load_count:
			health -= 1

func update_enemy(e: Enemy, delta: float):
	e.flash -= delta
	if e.ticks:
		e.pulse -= delta
		if e.pulse <= 0:
			e.hp -= e.burn
			e.ticks -= 1
			e.pulse += 0.4
			e.flash = 0.08
			if e.hp <= 0:
				return
	if e.frost > 0:
		e.frost = maxf(0, e.frost - delta)
		delta *= 0.4
	e.wait -= delta
	var dist := e.pos.distance_to(hero)
	if dist > (336 if e.pursuing else 240):
		e.pursuing = false
		return
	# Keep the entire warning in view before committing an attack.
	var visible := absf(e.pos.x - hero.x) < 150 and absf(e.pos.y - hero.y) < 101
	if e.dash > 0:
		e.pos = map.slide(e.pos, e.aim * 158 * delta)
		e.dash -= delta
	elif e.windup > 0:
		if not visible or not map.clear_ray(e.pos, hero):
			e.windup = 0
			return
		e.windup -= delta
		if e.windup <= 0:
			if e.kind == MAGE:
				shots.append(Shot.new(e.pos, e.aim, null))
			else:
				e.dash = 0.34
			e.wait = 1.35
	elif map.clear_ray(e.pos, hero):
		e.pursuing = true
		var dir := e.pos.direction_to(hero)
		if visible and e.wait <= 0 and dist < [62, 70, 145][e.kind]:
			e.windup = 0.46
			e.aim = dir
		elif not visible or e.kind != MAGE or dist > 115:
			var speed: int = [43, 82, 36][e.kind]
			e.pos = map.slide(e.pos, dir * speed * delta)
	if e.pos.distance_squared_to(hero) < 121 and map.clear_ray(e.pos, hero):
		hurt()

func impact(s: Shot, e: Enemy):
	e.flash = 0.12
	e.hp -= s.bow.impact()
	match s.bow.kind:
		FROST:
			if not e.chilled:
				e.chilled = true
				e.frost = 0.6 * s.bow.strength
		EMBER:
			if not e.ticks:
				e.pulse = 0.4
			e.burn = s.bow.strength
			e.ticks = 3

func update_shot(s: Shot, delta: float) -> bool:
	s.life -= delta
	if s.life <= 0:
		return false
	var next := s.pos + s.velocity * delta
	var clear := map.clear_ray(s.pos, next)
	var echo := not s.hostile and s.bow.kind == ECHO
	if echo and not s.returning and (not clear or s.life <= 0.7):
		# Take one bearing at the turn. The return is a second straight shot.
		s.returning = true
		s.hit.clear()
		s.life = s.pos.distance_to(hero) / 240
		s.velocity = s.pos.direction_to(hero) * 240
		return s.velocity != Vector2.ZERO
	if not clear:
		return false
	s.pos = next
	if s.hostile:
		if absf(next.x - hero.x) > VIEW.x or absf(next.y - hero.y) > VIEW.y:
			return false
		if hero.distance_squared_to(next) < 64 and map.clear_ray(next, hero):
			hurt()
			return false
		return true
	if echo and not s.returning and s.hit:
		return true
	for e in enemies:
		if e.hp <= 0 or e.pos.distance_squared_to(next) >= 81 or e in s.hit or not map.clear_ray(next, e.pos):
			continue
		impact(s, e)
		s.hit.append(e)
		if echo and not s.returning:
			# One outbound hit. Keep flying to the turn.
			break
		var limit := 1
		if s.bow.kind == NEEDLE:
			limit += s.bow.strength
		elif echo:
			limit = s.bow.strength
		if s.hit.size() >= limit:
			return false
	return true

func tick(delta: float, move: Vector2, fire: bool):
	var previous := hero
	clock += delta
	immune -= delta
	reload -= delta
	if load_count:
		var next := origin + Vector2(sin(clock * 1.6) * 55, sin(clock * 3.2) * 32)
		move = next - hero
		hero = next
	else:
		hero = map.slide(hero, move * 100 * delta)
	moving = move != Vector2.ZERO
	if moving and (not fire or not aim_locked):
		facing = move.normalized()
	# The benchmark follows its scripted path while firing.
	aim_locked = fire and not load_count
	if fire and reload <= 0:
		var aim := target()
		shots.append(Shot.new(hero, aim, bow))
		reload = bow.interval()
		if load_count == 48:
			for angle in [-1.4, -0.7, 0.7, 1.4]:
				shots.append(Shot.new(hero, aim.rotated(angle), bow))
			reload = 0.08
	for e in enemies:
		update_enemy(e, delta)
	for i in range(shots.size() - 1, -1, -1):
		if not update_shot(shots[i], delta):
			shots.remove_at(i)
	# Check entry before this step’s kills reveal a new chest.
	if health > 0 and chest == READY:
		open_chest(previous)
	for i in range(enemies.size() - 1, -1, -1):
		if enemies[i].hp <= 0:
			enemies.remove_at(i)
			if load_count:
				spawn(map.rng.randi_range(0, load_count - 1))
			elif chest == HIDDEN:
				chest = READY
