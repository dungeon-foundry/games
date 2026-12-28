extends RefCounted

const Dungeon = preload("res://dungeon.gd")
const Encounter = preload("res://boss.gd")
const RANGE = 160
const MAX_HEALTH = 3
const DODGE_TIME = 0.16
const DODGE_COOLDOWN = 0.75
const VIEW = Vector2(160, 120)
enum { SLIME, WOLF, KNIGHT, ARCHER, SUMMONER, STAG, WARDEN, DRAGON }
const INTRO = [SLIME, WOLF, STAG, KNIGHT, ARCHER, WARDEN, SUMMONER, WOLF, DRAGON]
const GOALS = [3, 5, 1, 7, 9, 1, 11, 14, 1]
const REWARDS = [1, 3, 5, 6, 8]
const VERSION = 1

enum { FROST, NEEDLE, ECHO, EMBER }

# Power, speed, effect. Every chest pairs a harder hit with a faster bow.
const BUILDS = [
	[Vector3i(2,1,1), Vector3i(1,2,1)],
	[Vector3i(2,1,2), Vector3i(1,2,2)],
	[Vector3i(2,2,2), Vector3i(1,3,2)],
	[Vector3i(2,2,2), Vector3i(1,3,2)],
	[Vector3i(3,2,3), Vector3i(2,3,3)],
]
# Version 1 checkpoints may contain the original chest rolls.
const LEGACY_BUILDS = [
	[Vector3i(2,1,1), Vector3i(1,2,2), Vector3i(2,1,1), Vector3i(1,2,1)],
	[Vector3i(2,1,2), Vector3i(1,2,1), Vector3i(2,1,1), Vector3i(1,2,1)],
	[Vector3i(2,2,1), Vector3i(1,2,2), Vector3i(2,1,2), Vector3i(1,2,2)],
	[Vector3i(2,2,1), Vector3i(1,2,2), Vector3i(2,1,2), Vector3i(1,2,1)],
	[Vector3i(3,2,1), Vector3i(1,3,2), Vector3i(3,1,3), Vector3i(1,3,1)],
]

class Bow:
	var kind: int
	var power: int
	var rate: int
	var strength: int
	var tier: int

	func _init(type := FROST, damage := 1, speed := 2, rank := 1, effect := 1):
		tier = rank
		kind = type
		power = damage
		rate = speed
		strength = effect

	func stats() -> Array:
		return [kind, power, rate, strength, tier]

	func interval() -> float:
		return [0.44, 0.32, 0.25][rate - 1]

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
		max_hp = [16, 24, 32, 20, 28, 168, 300, 552][kind]
		if kind < STAG:
			max_hp += 4 * (tier - 1)
		hp = max_hp

class Shot:
	var pos: Vector2
	var velocity: Vector2
	var hostile: bool
	var life := 1.5
	var bow: Bow
	var hit := []
	var returning := false
	var outbound: Enemy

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
var health := MAX_HEALTH
var immune := 0.0
var reload := 0.0
var clock := 0.0
var stage: int
var depth: int:
	get: return stage
var tier: int
var goal: int
var remaining: int
var crystals: Array[Vector2] = []
var crystal_goal: int
var exit_open: bool:
	get: return remaining == 0 and crystals.is_empty() and chest in [TAKEN, SKIP] and not won
var won := false
var boss: Enemy
var encounter: Encounter

func _init(layout_seed: int, floor_number := 1):
	stage = clampi(floor_number, 1, 9)
	tier = (stage + 2) / 3
	goal = GOALS[stage - 1]
	remaining = goal
	chest = HIDDEN if stage in REWARDS else SKIP
	map = Dungeon.new(layout_seed, stage)
	hero = map.pixel(map.entrance)
	map.explore(hero)
	# Reserve the original sites so fewer pickups never reshuffle seeded patrols.
	var span := sqrt(map.tiles.count(1))
	var landmarks := crystal_sites(ceili(span / 5.0))
	crystals = landmarks.slice(0, ceili(span / 7.3))
	crystal_goal = crystals.size()
	var first: int = INTRO[stage - 1]
	if first >= STAG:
		boss = Enemy.new(map.arena.get_center(), first, 0)
		encounter = Encounter.new(map.arena, stage)
		enemies.append(boss)
		return
	# Teach one foe alone before mixing it into patrols.
	var kinds := SUMMONER + 1 if stage == 8 else first + 1
	enemies.append(Enemy.new(hero + Vector2(128, 0), first, 0.7, tier))
	# Use random sites first. On sparse rolls finish the patrols with a
	# complete scan, so even the last hunt has spare targets on the map.
	for attempt in 240 + Dungeon.SIZE.x * Dungeon.SIZE.y:
		var cell: Vector2i
		if attempt < 240:
			cell = Vector2i(map.rng.randi_range(1, Dungeon.SIZE.x - 2), map.rng.randi_range(1, Dungeon.SIZE.y - 2))
		elif enemies.size() >= goal + 4:
			break
		else:
			cell = Vector2i((attempt - 240) % Dungeon.SIZE.x, (attempt - 240) / Dungeon.SIZE.x)
		var p := map.pixel(cell)
		if p.distance_to(hero) < 288 or not map.clear_disk(cell, 2):
			continue
		if p in landmarks or enemies.any(func(e): return e.pos.distance_squared_to(p) < 64 * 64):
			continue
		enemies.append(Enemy.new(p, enemies.size() % kinds, 0.7, tier))
		if enemies.size() == 36:
			break

func crystal_sites(count: int) -> Array[Vector2]:
	# Start with one visible example, then spread the rest across clear ground.
	var picks: Array[Vector2] = []
	var arena := map.arena.has_area()
	picks.append(hero + Vector2(16, -48) if arena else hero + Vector2(-96, -32))
	var sites: Array[Vector2] = []
	var spacing := 1 if arena else 3
	var clearance := 48 if arena else 96
	for y in range(1, Dungeon.SIZE.y, spacing):
		for x in range(1, Dungeon.SIZE.x, spacing):
			var cell := Vector2i(x, y)
			if not map.open(cell) or not map.clear_disk(cell, 2):
				continue
			var p := map.pixel(cell)
			if p.distance_to(map.pixel(map.exit)) < clearance or p.distance_to(map.chest) < clearance:
				continue
			if arena and p.distance_to(map.arena.get_center()) < 48:
				continue
			sites.append(p)
	while picks.size() < count:
		var best := -1.0
		var next: Vector2
		for p in sites:
			var distance := p.distance_squared_to(hero)
			for crystal in picks:
				distance = minf(distance, p.distance_squared_to(crystal))
			if distance > best:
				best = distance
				next = p
		picks.append(next)
	return picks

func next_floor(layout_seed: int):
	if won:
		return get_script().new(layout_seed)
	if not exit_open or health <= 0:
		return self
	var next = get_script().new(layout_seed, stage + 1)
	next.bow = bow
	next.facing = facing
	return next

func snapshot() -> Dictionary:
	return {
		"version": VERSION, "seed": map.rng.seed, "stage": stage,
		"won": won, "taken": chest == TAKEN,
		"bow": bow.stats(),
	}

static func whole(value, low: int, high: int) -> bool:
	return (value is int or value is float) and value >= low and value <= high and value == int(value)

static func from_snapshot(data: Dictionary):
	if not whole(data.get("version"), VERSION, VERSION) or not whole(data.get("stage"), 1, 9):
		return null
	if not whole(data.get("seed"), -2147483648, 4294967295):
		return null
	if not data.get("won") is bool or not data.get("taken") is bool:
		return null
	var level := int(data.stage)
	if (data.won and level != 9) or (data.taken and level not in REWARDS):
		return null
	var stats = data.get("bow")
	if not stats is Array or stats.size() != 5 or not whole(stats[0], FROST, EMBER):
		return null
	for i in range(1, 5):
		if not whole(stats[i], 1, 3):
			return null
	stats = stats.map(func(n): return int(n))
	# Accept only builds obtainable by this checkpoint, including a kept bow.
	var weapon := Bow.new()
	for reward in REWARDS:
		if reward > level or (reward == level and not data.taken):
			break
		for style in 2:
			var candidate := reward_bow(reward, stats[0], style)
			if candidate.stats() == stats:
				weapon = candidate
			var old: Vector3i = LEGACY_BUILDS[REWARDS.find(reward)][style + (2 if stats[0] in [ECHO, EMBER] else 0)]
			if stats.slice(1) == [old.x, old.y, old.z, candidate.tier]:
				weapon = Bow.new(stats[0], old.x, old.y, candidate.tier, old.z)
	if weapon.stats() != stats:
		return null
	var restored = load("res://run.gd").new(int(data.seed), level)
	restored.bow = weapon
	if data.taken:
		restored.chest = TAKEN
	if data.won:
		restored.finish()
	return restored

func finish():
	won = true
	crystals.clear()
	remaining = 0
	boss = null
	encounter = null
	enemies.clear()
	shots.clear()
	cancel_actions()

static func reward_bow(level: int, kind: int, style: int) -> Bow:
	var row := REWARDS.find(level)
	var stats: Vector3i = BUILDS[row][style]
	return Bow.new(kind, stats.x, stats.y, [1, 2, 2, 3, 3][row], stats.z)

func open_chest(previous: Vector2):
	if chest != READY or offers or hero.distance_squared_to(map.chest) >= 196 or previous.distance_squared_to(map.chest) < 196:
		return
	cancel_actions()
	# Pair control or piercing with repeat damage. The latter beats even
	# the previous chest's best single-target roll at sustained fire.
	var heavy := map.rng.randi_range(0, 1)
	for kinds in [[FROST, NEEDLE], [ECHO, EMBER]]:
		kinds.erase(bow.kind)
		var kind = kinds[map.rng.randi_range(0, kinds.size() - 1)]
		offers.append(reward_bow(stage, kind, int(offers.size() != heavy)))
	offers.append(bow)

func draw_boss(canvas, offset: Vector2):
	if boss:
		encounter.draw(canvas, offset, boss, clock)

func equip(index: int):
	chest = TAKEN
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

func hurt() -> bool:
	if immune > 0:
		return false
	immune = 1.1
	health -= 1
	return true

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
	if e == boss:
		if encounter.advance(e, hero, delta):
			encounter.failed = hurt()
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
	if e == boss and not encounter.exposed():
		e.block_flash = 0.12
		return
	e.flash = 0.12
	var damage := s.bow.impact()
	if s.returning and e == s.outbound:
		damage = ceili(damage / 3.0)
	e.hp -= damage
	match s.bow.kind:
		FROST:
			if not e.chilled:
				e.chilled = true
				if e == boss:
					encounter.timer += 0.6 * s.bow.strength
				else:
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
		if e.hp <= 0 or e.pos.distance_squared_to(next) >= (196 if e == boss else 81) or e in s.hit or not map.clear_ray(next, e.pos):
			continue
		if e.kind == KNIGHT and e.dash > 0 and e.aim.dot(-s.velocity.normalized()) > 0.5:
			e.block_flash = 0.12
			return false
		impact(s, e)
		s.hit.append(e)
		if echo and not s.returning:
			s.outbound = e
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
		if won or health <= 0 or offers:
			break
		step(delta / steps, move, fire and i == 0, dodge and i == 0)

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
		hero = map.slide(hero, dodge_dir * 345 * minf(delta, dodge_time))
		dodge_time -= delta
	else:
		hero = map.slide(hero, move * 100 * delta)
	map.explore(hero)
	for i in range(crystals.size() - 1, -1, -1):
		if hero.distance_squared_to(crystals[i]) < 196:
			crystals.remove_at(i)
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
			if not enemies[i].summoned and remaining > 0:
				remaining -= 1
				if remaining == 0 and chest == HIDDEN:
					chest = READY
			if enemies[i] == boss:
				boss = null
				encounter = null
			enemies.remove_at(i)
	if stage == 9 and health > 0 and exit_open:
		finish()
