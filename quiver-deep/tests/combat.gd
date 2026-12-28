extends SceneTree

const Run = preload("res://run.gd")
const STEP = 1.0 / 60
var failed := false

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func aiming():
	var run := Run.new(7)
	var near := run.enemies[0]
	var far := run.enemies[1]
	run.enemies.assign([near, far])
	for i in 16:
		var dir := Vector2.from_angle(TAU * i / 16)
		near.pos = run.hero + dir * 48
		far.pos = run.hero - dir * 64
		run.facing = -dir
		check(run.target() == near, "all bearings")
	near.pos = run.hero + Vector2(128, 96)
	far.pos = run.hero + Vector2(0, -121)
	check(run.target() == near, "range inclusive, offscreen ignored")
	near.pos.x += 1
	check(not run.target(), "visible but beyond range")
	near.pos = run.hero + Vector2(64, 10)
	far.pos = run.hero + Vector2(-64, 10)
	check(run.target() == near, "stable tie")
	near.hp = 0
	check(run.target() == far, "ignore dead foe")
	var start := run.hero
	var aim := start.direction_to(far.pos)
	run.tick(STEP, Vector2.RIGHT, true)
	var shot := run.shots[0]
	check(shot.velocity.is_equal_approx(aim * 240) and run.hero.x > start.x, "retreat and shoot behind")
	far.pos = run.hero + Vector2(0, -80)
	for i in 21:
		run.tick(STEP, Vector2.DOWN, i == 2)
	check(run.shots.size() == 2 and run.shots.back().velocity.y < 0, "queued tap reacquires")
	check(shot.velocity.is_equal_approx(aim * 240), "no homing")
	run.enemies.clear()
	for i in 21:
		run.tick(STEP, Vector2.LEFT, i == 20)
	check(run.shots.back().velocity == Vector2.LEFT * 240, "fallback to free movement")

func point_blank():
	var run := Run.new(7)
	var slime := run.enemies[0]
	slime.pos = run.hero
	run.tick(0.05, Vector2.ZERO, true)
	check(slime.hp == 12, "overlapping target at 20 fps")

func cover():
	var run := Run.new(7)
	var map := run.map
	check(map.tiles == Run.new(7).map.tiles, "repeated seed")
	map.tiles.fill(1)
	map.tiles[5 * map.SIZE.x + 6] = 0
	run.hero = map.pixel(Vector2i(5, 5))
	var hidden := Run.Enemy.new(run.hero + Vector2(32, 4), Run.ARCHER, 0)
	var close := Run.Enemy.new(run.hero + Vector2(0, 40), Run.SLIME, 1)
	run.enemies.assign([hidden, close])
	check(run.target() == close, "skip nearer through wall")
	check(not map.clear_ray(run.hero, hidden.pos), "wall")
	check(not map.clear_ray(run.hero, run.hero + Vector2(32, 32)), "corner")
	check(not map.clear_ray(hidden.pos, run.hero), "reverse")
	check(not run.update_shot(Run.Shot.new(run.hero, Vector2.RIGHT, run.bow), 0.13), "arrow blocked")
	check(hidden.hp == hidden.max_hp, "no damage through wall")
	check(not run.update_shot(Run.Shot.new(hidden.pos, Vector2.LEFT, null), 0.38), "orb blocked")
	for i in 15:
		run.tick(STEP, Vector2.RIGHT, false, i == 0)
	check(run.health == Run.MAX_HEALTH and run.hero.x < 92 and map.walkable(run.hero), "dodge stops at wall")
	check(hidden.pos == Vector2(120, 92) and not hidden.windup, "occluded enemy idle")
	var graze := Vector2(90, 77)
	for i in 12:
		graze = map.slide(graze, Vector2.RIGHT * 1.5)
		check(map.walkable(graze), "grazing slide stays on land")
	check(graze.x > 100, "slide around lip")

func dodge():
	var run := Run.new(7)
	var start := run.hero
	var slime := run.enemies[0]
	slime.pos = start + Vector2.RIGHT * 25
	run.shots.append(Run.Shot.new(start + Vector2.RIGHT * 13, Vector2.LEFT, null))
	for i in 12:
		run.tick(STEP, Vector2.RIGHT if i == 0 else Vector2.ZERO, false, i == 0)
		if i == 0:
			check(is_equal_approx(run.dodge_time + STEP, 0.16) and run.cooldown == 0.75 and run.immune == 0.24, "dash timing")
	check(run.health == Run.MAX_HEALTH and not run.shots and run.hero.x > slime.pos.x, "protected through contact and projectile")
	run.tick(STEP, Vector2.ZERO, false, true)
	check(is_equal_approx(run.hero.x - start.x, 55.2), "cooldown")
	for i in 6:
		run.tick(STEP, Vector2.ZERO, false)
	slime.pos = run.hero
	run.tick(STEP, Vector2.ZERO, false)
	check(run.health == Run.MAX_HEALTH - 1, "protection expires")
	run.hero = run.map.chest + Vector2.LEFT * 16
	run.chest = Run.READY
	run.reload = 0.2
	run.cooldown = 0
	run.tick(STEP, Vector2.RIGHT, true, true)
	check(run.offers and not run.pending_shot and run.dodge_time <= 0, "chest cancels both actions")
	run.equip(0)
	run.remaining = 0
	run.crystals.clear()
	run.facing = Vector2.LEFT
	var next = run.next_floor(8)
	start = next.hero
	next.tick(STEP, Vector2.ZERO, false, true)
	check(next.hero.x < start.x, "resting dodge follows last heading across floors")

func dash_distance():
	for delta in [STEP, 0.05, 0.2]:
		for dir in [Vector2.RIGHT, Vector2.ONE.normalized()]:
			var run := Run.new(7)
			var start := run.hero
			run.facing = dir
			for i in ceili(0.2 / delta):
				run.tick(delta, Vector2.ZERO, false, i == 0)
			check(run.hero.distance_to(start + dir * 55.2) < 0.001, "open floor dash")
			# One tile of wall with open ground on the far side, even on a slow frame.
			run = Run.new(7)
			run.facing = dir
			for y in range(-5, 6):
				var wall := run.map.entrance + Vector2i(1, y)
				run.map.tiles[wall.y * run.map.SIZE.x + wall.x] = 0
			check(run.map.walkable(start + dir * 55.2), "unobstructed landing beyond wall")
			for i in ceili(0.2 / delta):
				run.tick(delta, Vector2.ZERO, false, i == 0)
				check(run.hero.x < start.x + 8 and run.map.walkable(run.hero), "no dash through wall")

func introductions(seed_number: int):
	for kind in 5:
		var run := Run.new(seed_number, [1, 2, 4, 5, 7][kind])
		var e := run.enemies[0]
		check(e.kind == kind and run.target() == e, "one new target at entrance")
		var kinds := {}
		for foe in run.enemies:
			kinds[foe.kind] = true
			if foe != e:
				check(foe.pos.distance_to(run.hero) > 240 and foe.kind <= kind, "isolated, no early encounters")
		check(kinds.size() == kind + 1, "mix all known foes")
		for i in 30:
			run.tick(STEP, Vector2.ZERO, false)
		check(run.health == Run.MAX_HEALTH and not e.windup and not run.shots, "safe opening")
		match kind:
			Run.SLIME:
				check(e.pos.x < run.hero.x + 110 and not e.dash, "pursuit")
			Run.WOLF:
				for i in 12:
					run.tick(STEP, Vector2.ZERO, false)
				var at := e.pos
				check(e.windup > 0 and not e.dash, "crouch")
				for i in 32:
					run.tick(STEP, Vector2.UP if i < 15 else Vector2.ZERO, false)
				check(e.pos == at, "time to sidestep")
				for i in 30:
					run.tick(STEP, Vector2.ZERO, false)
				check(e.pos.x < run.hero.x and e.pos.y == at.y and run.health == Run.MAX_HEALTH, "committed charge misses")
			Run.KNIGHT:
				for i in 16:
					run.tick(STEP, Vector2.ZERO, false)
				run.update_shot(Run.Shot.new(e.pos - Vector2.RIGHT * 4, Vector2.RIGHT, run.bow), STEP)
				check(e.hp == e.max_hp and not e.chilled, "frontal block")
				check(e.block_flash > 0 and e.flash <= 0, "block flashes only the shield")
				run.hero = e.pos + Vector2.UP * 30
				for i in 10:
					run.tick(STEP, Vector2.ZERO, i == 0)
				check(e.aim == Vector2.LEFT and e.hp == e.max_hp - 4, "flank fixed shield")
				check(e.flash > 0, "damage flashes the knight")
				for i in 145:
					run.tick(STEP, Vector2.ZERO, false)
				check(e.dash <= 0 and e.wait > 0, "shield recovers")
				run.update_shot(Run.Shot.new(e.pos - Vector2.RIGHT * 4, Vector2.RIGHT, run.bow), STEP)
				check(e.hp == e.max_hp - 8, "open even from front")
			Run.ARCHER:
				for i in 16:
					run.tick(STEP, Vector2.ZERO, false)
				check(e.windup > 0 and not run.shots, "archer warning")
				for i in 40:
					run.tick(STEP, Vector2.DOWN if i < 15 else Vector2.ZERO, false)
				check(run.shots.size() == 1 and run.shots[0].velocity == Vector2.LEFT * 105, "archer fires along tell")
				run.map.tiles[run.map.entrance.y * run.map.SIZE.x + run.map.entrance.x + 4] = 0
				for i in 35:
					run.tick(STEP, Vector2.ZERO, false)
				check(not run.shots and run.health == Run.MAX_HEALTH, "cover absorbs incoming fire")
			Run.SUMMONER:
				for i in 540:
					run.tick(STEP, Vector2.ZERO, false)
					for foe in run.enemies:
						if foe.summoned:
							check(foe.kind == Run.SLIME and foe.max_hp == 24 and foe.hp == 24 and run.map.walkable(foe.pos), "valid summon")
							foe.hp = 0
				check(e.summons == 2 and run.remaining == run.goal, "finite reinforcements, no farming")
				e.hp = 0
				run.tick(STEP, Vector2.ZERO, false)
				check(run.remaining == run.goal - 1, "summoner counts once")
	var mixed := Run.new(seed_number, 8)
	for kind in 5:
		check(mixed.enemies.any(func(e): return e.kind == kind), "mixed patrols")

func _init():
	aiming()
	point_blank()
	cover()
	dodge()
	dash_distance()
	for n in 16:
		introductions(n)
	print("Combat ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
