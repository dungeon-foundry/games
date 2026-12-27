extends SceneTree

const Run = preload("res://run.gd")
var failed := false

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func dummy(p):
	var e := Run.Enemy.new(p, Run.SLIME, 99)
	e.hp = 100
	return e

func exercise(bow):
	var run := Run.new(7)
	run.map.tiles.fill(1)
	run.hero = Vector2(220, 220)
	run.enemies.clear()
	run.bow = bow
	run.tick(0.01, Vector2.ZERO, true)
	check(is_equal_approx(run.reload, [0.44, 0.32, 0.22][bow.rate - 1]), "speed pips")
	var s := run.shots.front() as Run.Shot
	run.bow = Run.Bow.new()
	check(s.bow == bow, "arrows keep launch stats")
	var damage: int = [4, 6, 8][bow.power - 1] + 2 * (bow.tier - 1)
	var n: int = bow.strength
	for i in 5:
		run.enemies.append(dummy(run.hero + Vector2(24 + 19 * i, 0)))
	var first = run.enemies[0]
	var alive := true
	for i in 160:
		alive = run.update_shot(s, 0.01)
		if not alive:
			break
	check(not alive, "finite arrow")
	if bow.kind == Run.ECHO:
		for i in 5:
			var hits := int(i == 0) + int(i >= 5 - n)
			check(run.enemies[i].hp == 100 - hits * damage, "one outbound, limited return")
		return
	for i in 5:
		var hit: bool = i == 0 or (bow.kind == Run.NEEDLE and i <= n)
		check(run.enemies[i].hp == 100 - int(hit) * damage, "impact and pierce count")
	if bow.kind == Run.FROST:
		check(is_equal_approx(first.frost, n * 0.6), "snowflakes")
		var x = first.pos.x
		run.update_enemy(first, 0.1)
		check(is_equal_approx(x - first.pos.x, 1.72), "slow without freezing")
		var remaining = first.frost
		run.impact(s, first)
		check(first.frost == remaining, "no refresh")
		run.update_enemy(first, 2)
		run.impact(s, first)
		check(first.frost == 0, "no second slow")
	if bow.kind == Run.EMBER:
		run.update_enemy(first, 0.3)
		run.impact(s, first)
		run.update_enemy(first, 0.11)
		check(first.hp == 100 - 2 * damage - n, "refresh keeps next tick")
		run.impact(s, first)
		for i in 4:
			run.update_enemy(first, 0.4)
		check(first.hp == 100 - 3 * damage - 4 * n and first.ticks == 0, "three ticks, no stacking")

func echo():
	var run := Run.new(3)
	run.map.tiles.fill(1)
	run.hero = Vector2(200, 200)
	var s := Run.Shot.new(run.hero, Vector2.RIGHT, Run.Bow.new(Run.ECHO))
	var foe = dummy(run.hero + Vector2(52, 0))
	run.enemies.assign([foe])
	for i in 81:
		run.update_shot(s, 0.01)
	check(foe.hp == 96 and s.returning, "one hit going out")
	for i in 85:
		if not run.update_shot(s, 0.01):
			break
	check(foe.hp == 92, "one hit coming back")
	s = Run.Shot.new(run.hero, Vector2.RIGHT, Run.Bow.new(Run.ECHO))
	run.hero.y += 48
	run.map.tiles[12 * run.map.SIZE.x + 17] = 0
	for i in 40:
		run.update_shot(s, 0.01)
		if s.returning:
			break
	check(s.returning and s.pos.x < 272 and s.velocity.normalized().is_equal_approx(s.pos.direction_to(run.hero)), "wall turn toward sidestep")
	var bearing := s.velocity
	run.hero.x += 50
	check(run.update_shot(s, 0.01) and s.velocity == bearing, "no homing")
	run.map.tiles[13 * run.map.SIZE.x + 16] = 0
	for i in 12:
		if not run.update_shot(s, 0.01):
			return
	check(false, "wall stops return")

func progression():
	for floor_number in [1, 2, 3, 4, 5, 50]:
		var run := Run.new(7, floor_number)
		var tier := 1 if floor_number < 3 else (2 if floor_number < 5 else 3)
		check(run.tier == tier, "tier cap")
		var heavy := Run.Bow.new(Run.FROST, 3, 1, tier)
		for e in run.enemies:
			var hp: int = [8, 12, 16, 10, 14][e.kind] + 2 * (tier - 1)
			check(e.hp == hp and e.max_hp == hp, "enemy health")
			var shot := Run.Shot.new(run.hero, Vector2.RIGHT, run.bow)
			run.impact(shot, e)
			check(e.hp == hp - 4 and e.hp > 0 and not e.ticks, "one starter hit")
			e.hp = hp
			run.impact(Run.Shot.new(run.hero, Vector2.RIGHT, heavy), e)
			check((e.hp == 0) == (e.kind == Run.SLIME), "only light enemies fall to heavy impact")

func reward(run):
	var start: Vector2 = run.hero
	var side: Vector2 = start.direction_to(run.map.chest)
	check(run.chest == Run.HIDDEN, "unearned")
	for i in 360:
		run.tick(1.0 / 60, Vector2.ZERO, i % 15 == 0)
		if run.chest == Run.READY:
			break
	check(run.chest == Run.READY and not run.offers, "first kill unlocks")
	for i in 100:
		run.tick(1.0 / 60, side, false)
		if run.offers:
			break
	check(run.offers.size() == 3 and run.offers[0] == run.bow, "optional walk to chest")
	var heavy := false
	var kinds := {}
	for item in run.offers:
		kinds[item.kind] = true
		check(item.strength in [1, 2, 3] and item.power + item.rate + item.strength == 6, "bounded stats")
		if item != run.bow:
			check(item.tier == run.tier, "offered tier")
			heavy = heavy or item.power == 3
	check(heavy and kinds.size() == 3, "heavy option and unique silhouettes")

func _init():
	progression()
	var seen := {}
	for seed_number in 256:
		var run := Run.new(seed_number)
		for i in 3:
			reward(run)
			var cards = run.offers.duplicate()
			for item in cards:
				seen[Vector3i(item.kind, item.power, item.rate)] = item
			var pick := (seed_number + i) % 3
			run.equip(pick)
			run.enemies[0].hp = 0
			run.tick(0.01, Vector2.ZERO, false)
			check(run.bow == cards[pick] and not run.offers and run.chest == Run.TAKEN, "single use")
			run = run.next_floor(seed_number + 1)
			run.enemies[0].hp = 0
			run.tick(0.01, Vector2.ZERO, false)
			check(run.chest == Run.SKIP and run.bow == cards[pick], "quiet floor after choice")
			run = run.next_floor(seed_number + 2)
	for distance in [0, 15]:
		var bypass := Run.new(4)
		var dir := bypass.hero.direction_to(bypass.map.chest)
		bypass.hero = bypass.map.chest - dir * distance
		bypass.tick(0.01, Vector2.ZERO, false)
		check(not bypass.offers and bypass.chest == Run.HIDDEN, "no early choice")
		# Reveal while standing on the chest or stepping from 15 to 13.3 px.
		var foe := bypass.enemies[0]
		foe.hp = bypass.bow.impact()
		bypass.shots.append(Run.Shot.new(foe.pos - dir * 4, dir, bypass.bow))
		bypass.tick(1.0 / 60, dir if distance else Vector2.ZERO, false)
		check(not bypass.offers and bypass.chest == Run.READY, "no surprise on unlock")
		for i in 18:
			bypass.tick(1.0 / 60, dir, false)
		check(not bypass.offers and bypass.next_floor(5).chest == Run.HIDDEN, "passing through preserves next reward")
		for i in 12:
			bypass.tick(1.0 / 60, -dir, false)
			if bypass.offers:
				break
		check(bypass.offers.size() == 3 and bypass.chest == Run.TAKEN, "re-entry opens revealed chest")
	check(seen.size() == 28, "four bows, seven stat budgets each")
	for bow in seen.values():
		exercise(bow)
	echo()
	print("768 earned chests, ", seen.size(), " builds ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
