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
	check(is_equal_approx(run.reload, [0.44, 0.32, 0.25][bow.rate - 1]), "speed pips")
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
	check(foe.hp == 94, "one hit coming back")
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

# Fire through the actual reload, travel, echo and burn code against
# one stationary target for twelve seconds. Do not count unspent ticks.
func sustained(bow: Run.Bow) -> float:
	var run := Run.new(7)
	run.bow = bow
	var foe := Run.Enemy.new(run.hero + Vector2.RIGHT * 48, Run.ARCHER, 60)
	foe.hp = 10000
	run.enemies.assign([foe])
	for frame in 720:
		run.tick(1.0 / 60, Vector2.ZERO, frame % 12 == 0)
	return (10000 - foe.hp) / 12.0

func progression():
	for stage in [1, 2, 4, 5, 7, 8]:
		var run := Run.new(7, stage)
		for e in run.enemies:
			var hp: int = [16, 24, 32, 20, 28][e.kind] + 4 * ((stage - 1) / 3)
			check(e.hp == hp and e.max_hp == hp, "enemy health")
			run.impact(Run.Shot.new(run.hero, Vector2.RIGHT, run.bow), e)
			check(e.hp == hp - 4 and e.hp > 0 and not e.ticks, "one starter hit")
	var previous := sustained(Run.Bow.new())
	for stage in Run.REWARDS:
		var low := INF
		var high := 0.0
		var row := Run.REWARDS.find(stage)
		var hp := Run.Enemy.new(Vector2.ZERO, Run.KNIGHT, 0, [1, 2, 2, 3, 3][row]).hp
		for kind in 4:
			for style in 2:
				var item := Run.reward_bow(stage, kind, style)
				var stats := [item.power, item.rate, item.strength]
				check(stats.min() >= 1 and stats.max() <= (3 if stage >= 5 else 2), "no early top roll")
				check(item.tier == [1, 2, 2, 3, 3][Run.REWARDS.find(stage)], "tier milestones")
				var dps := sustained(item)
				check(dps >= [12, 18, 22, 30, 36][row], "minimum sustained damage")
				check(hp / dps <= [2.7, 2.0, 1.65, 1.34, 1.12][row], "armoured health budget")
				if kind in [Run.EMBER, Run.ECHO]:
					check(dps > previous, "damage alternative beats all previous rolls")
				low = minf(low, dps)
				high = maxf(high, dps)
				exercise(item)
		print("Chest ", stage, " sustained DPS %.1f to %.1f" % [low, high])
		check(high < low * 1.55, "competitive ordinary and repeat damage")
		check(high <= [18, 24, 33, 41, 52][row], "DPS including burn is capped")
		previous = high

func rewards():
	for seed_number in 32:
		var gear := Run.Bow.new()
		for stage in Run.REWARDS:
			var run := Run.new(seed_number, stage)
			run.bow = gear
			for i in run.goal - 1:
				run.enemies[0].hp = 0
				run.tick(0.01, Vector2.ZERO, false)
			var dir := Vector2.RIGHT
			run.hero = run.map.chest - dir * (15 if seed_number % 2 else 0)
			check(run.chest == Run.HIDDEN, "unearned")
			run.enemies[0].hp = 0
			run.tick(1.0 / 60, dir, false)
			check(not run.offers and run.chest == Run.READY, "no surprise on unlock")
			run.tick(0.32, dir, false)
			run.tick(0.24, -dir, false)
			check(run.offers.size() == 3 and run.offers[2] == gear, "walk to current plus two")
			if not run.offers:
				return
			var kinds := {}
			for item in run.offers:
				kinds[item.kind] = true
			check(kinds.size() == 3, "unique effects")
			var a := run.offers[0]
			var b := run.offers[1]
			check(a.kind in [Run.FROST, Run.NEEDLE] and b.kind in [Run.ECHO, Run.EMBER], "utility and repeat damage")
			check((a.impact() - b.impact()) * (a.interval() - b.interval()) > 0, "heavy vs fast")
			var choice: int = (seed_number + stage) % 3
			gear = run.offers[choice]
			run.equip(choice)
			check(run.bow == gear and not run.offers and run.chest == Run.TAKEN, "single use")
			var retry = Run.from_snapshot(JSON.parse_string(JSON.stringify(run.snapshot())))
			check(retry and retry.bow.stats() == gear.stats() and retry.chest == Run.TAKEN, "kept or changed on retry")

func pairings():
	for stage in Run.REWARDS:
		var run := Run.new(11, stage)
		run.chest = Run.READY
		run.hero = run.map.chest
		for current in (1 if stage == 1 else 4):
			run.bow = Run.Bow.new(current)
			var seen := {}
			for roll in 64:
				run.open_chest(run.map.pixel(run.map.entrance))
				var a := run.offers[0]
				var b := run.offers[1]
				check(current != a.kind and current != b.kind and run.offers[2] == run.bow, "always two alternatives")
				seen[Vector3i(a.kind, b.kind, a.power)] = true
				run.offers.clear()
			check(seen.size() == 4, "both other effects, each heavy and fast")

func fire_kill():
	var run := Run.new(7, 3)
	run.bow = Run.reward_bow(1, Run.EMBER, 0)
	var stag := run.boss
	run.tick(1.9, Vector2.ZERO, false)
	run.tick(0.5, Vector2.UP, false, true)
	check(run.encounter.exposed(), "charge dodged")
	stag.hp = run.bow.impact() + 2
	run.tick(1.55, Vector2.ZERO, true)
	check(not run.boss and run.chest == Run.READY and not run.exit_open, "lethal burn clears the boss")
	var retry = Run.from_snapshot(run.snapshot())
	check(retry and retry.boss.hp == retry.boss.max_hp and retry.bow.kind == Run.EMBER, "retry keeps fire, resets boss")

func _init():
	progression()
	rewards()
	pairings()
	fire_kill()
	echo()
	print("Bows ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
