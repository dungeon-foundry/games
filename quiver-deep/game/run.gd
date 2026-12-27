extends RefCounted

const Dungeon = preload("res://dungeon.gd")
const RANGE = 160
const DODGE_TIME = 0.16
const DODGE_COOLDOWN = 0.75
const VIEW = Vector2(160, 120)
enum { SLIME, WOLF, KNIGHT, ARCHER, SUMMONER }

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
	var block_flash := 0.0
	var wait: float
	var windup := 0.0
	var dash := 0.0
	var aim := Vector2.ZERO
	var pursuing := false
	var summoned := false
	var summons := 0

	func _init(p, type, delay, tier := 1):
		pos = p
		kind = type
		wait = delay
		max_hp = [8, 12, 16, 10, 14][kind] + 2 * (tier - 1)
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
var pending_shot := false
var dodge_dir: Vector2
var dodge_time := 0.0
var cooldown := 0.0
var shots: Array[Shot] = []
var enemies: Array[Enemy] = []
var health := 5
var immune := 0.0
var reload := 0.0
var clock := 0.0
var depth: int
var tier: int

func _init(layout_seed: int, floor_number := 1):
	depth = floor_number
	tier = mini(3, (depth + 1) / 2)
	map = Dungeon.new(layout_seed)
	hero = map.pixel(map.entrance)
	# Teach one new foe alone in the open meadow before mixing it into patrols.
	var kinds := mini(depth, SUMMONER + 1)
	enemies.append(Enemy.new(hero + Vector2(128, 0), (depth - 1) % kinds, 0.7, tier))
	for attempt in 240:
		var cell := Vector2i(map.rng.randi_range(1, Dungeon.SIZE.x - 2), map.rng.randi_range(1, Dungeon.SIZE.y - 2))
		var p := map.pixel(cell)
		if p.distance_to(hero) < 360 or not map.clear_disk(cell, 2):
			continue
		if enemies.any(func(e): return e.pos.distance_squared_to(p) < 64 * 64):
			continue
		enemies.append(Enemy.new(p, enemies.size() % kinds, 0.7, tier))
		if enemies.size() == 36:
			break

func next_floor(layout_seed: int):
	var next = get_script().new(layout_seed, depth + 1)
	next.bow = bow
	next.facing = facing
	if chest == TAKEN:
		next.chest = SKIP
	return next

func open_chest(previous: Vector2):
	if hero.distance_squared_to(map.chest) >= 196 or previous.distance_squared_to(map.chest) < 196:
		return
	chest = TAKEN
	cancel_actions()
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

func cancel_actions():
	pending_shot = false
	dodge_time = 0

func target() -> Enemy:
	var best := INF
	var nearest: Enemy
	for e in enemies:
		var diff := e.pos - hero
		var distance := diff.length_squared()
		if e.hp <= 0 or distance >= best or distance > RANGE * RANGE:
			continue
		if absf(diff.x) < VIEW.x and absf(diff.y) < VIEW.y and map.clear_ray(hero, e.pos):
			best = distance
			nearest = e
	return nearest

func aim_at(mark: Enemy) -> Vector2:
	return hero.direction_to(mark.pos) if mark and mark.pos != hero else facing

func hurt():
	if immune <= 0:
		immune = 1.1
		health -= 1

func update_enemy(e: Enemy, delta: float):
	e.flash -= delta
	e.block_flash -= delta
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
	var visible := absf(e.pos.x - hero.x) < 150 and absf(e.pos.y - hero.y) < 96
	var clear := map.clear_ray(e.pos, hero)
	if e.dash > 0:
		# Wolf charge and shield advance both commit to a fixed bearing.
		var speed := 240 if e.kind == WOLF else 44
		e.pos = map.slide(e.pos, e.aim * speed * minf(delta, e.dash))
		e.dash -= delta
		if e.dash <= 0:
			e.wait = 1.2
	elif e.windup > 0:
		if not visible or not clear:
			e.windup = 0
			return
		e.windup -= delta
		if e.windup <= 0:
			match e.kind:
				WOLF: e.dash = 0.42
				ARCHER:
					shots.append(Shot.new(e.pos, e.aim, null))
					e.wait = 1.35
				SUMMONER:
					summon(e)
					e.wait = 2.5
	elif clear:
		e.pursuing = true
		var dir := e.pos.direction_to(hero)
		var ranged := e.kind == ARCHER or (e.kind == SUMMONER and e.summons < 2)
		if visible and e.kind == KNIGHT and e.wait <= 0:
			e.aim = dir
			e.dash = 1.7
		elif visible and e.wait <= 0 and ((e.kind == WOLF and dist < 92) or (ranged and dist < 145)):
			e.windup = 0.9 if e.kind == SUMMONER else 0.65
			e.aim = dir
		elif not visible or not ranged or dist > 115:
			var speed: int = [43, 68, 26, 36, 32][e.kind]
			e.pos = map.slide(e.pos, dir * speed * delta)
	if e.pos.distance_squared_to(hero) < 121 and map.clear_ray(e.pos, hero):
		hurt()

func summon(e: Enemy):
	for side in [1, -1]:
		var p: Vector2 = e.pos + e.aim.orthogonal() * side * 24
		if map.walkable(p) and map.clear_ray(e.pos, p) and p.distance_to(hero) >= 24:
			var minion := Enemy.new(p, SLIME, 0, tier)
			minion.summoned = true
			enemies.append(minion)
			e.summons += 1
			break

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
		if e.kind == KNIGHT and e.dash > 0 and e.aim.dot(-s.velocity.normalized()) > 0.5:
			e.block_flash = 0.12
			return false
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

func tick(delta: float, move: Vector2, fire: bool, dodge := false):
	# Keep each arrow step under the hit radius even on a slow frame.
	var steps := maxi(1, ceili(delta * 40))
	for i in steps:
		step(delta / steps, move, fire and i == 0, dodge and i == 0)
		if health <= 0 or offers:
			break

func step(delta: float, move: Vector2, fire: bool, dodge: bool):
	var previous := hero
	clock += delta
	immune -= delta
	reload -= delta
	cooldown -= delta
	moving = move != Vector2.ZERO
	if moving:
		facing = move.normalized()
	if dodge and cooldown <= 0:
		dodge_dir = facing
		dodge_time = DODGE_TIME
		cooldown = DODGE_COOLDOWN
		immune = maxf(immune, 0.24)
	# Buffer one tap during reload. Acquire from the same position as the ring.
	if fire:
		pending_shot = true
	if pending_shot and reload <= 0:
		shots.append(Shot.new(hero, aim_at(target()), bow))
		reload = bow.interval()
		pending_shot = false
	if dodge_time > 0:
		hero = map.slide(hero, dodge_dir * 300 * minf(delta, dodge_time))
		dodge_time -= delta
	else:
		hero = map.slide(hero, move * 100 * delta)
	for i in enemies.size():
		update_enemy(enemies[i], delta)
	for i in range(shots.size() - 1, -1, -1):
		if not update_shot(shots[i], delta):
			shots.remove_at(i)
	# Check entry before this step’s kills reveal a new chest.
	if health > 0 and chest == READY:
		open_chest(previous)
	for i in range(enemies.size() - 1, -1, -1):
		if enemies[i].hp <= 0:
			if chest == HIDDEN and not enemies[i].summoned:
				chest = READY
			enemies.remove_at(i)
