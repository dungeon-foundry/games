extends SceneTree

const Run = preload("res://run.gd")
const Fight = Run.Encounter
const STEP = 1.0 / 60
var failed := false

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func retry(run: Run) -> Run:
	var data = JSON.parse_string(JSON.stringify(run.snapshot()))
	var restored = Run.from_snapshot(data)
	check(restored != null, "JSON round trip %s" % str(data))
	if restored:
		check(restored.snapshot() == run.snapshot(), "same stage, gear and chest")
		check(restored.health == 3 and not restored.shots and restored.clock == 0, "fresh encounter")
		check(restored.map.tiles == run.map.tiles and restored.hero == run.map.pixel(run.map.entrance), "same layout")
	return restored

func collect(run: Run):
	while run.crystals:
		check(not run.won and not run.exit_open, "locked through the last crystal")
		var count := run.crystals.size()
		run.hero = run.crystals[0]
		run.tick(STEP, Vector2.ZERO, false)
		check(run.crystals.size() == count - 1, "one crystal at a time")
		if run.crystals.size() == count:
			return

func checkpoints():
	var run := Run.new(4294967295)
	for stage in range(1, 10):
		check(run.stage == stage and not run.exit_open and run.health == 3, "stage start")
		check(run.next_floor(0) == run, "cannot bypass objective")
		check(run.goal == [3, 5, 1, 7, 9, 1, 11, 14, 1][stage - 1], "escalating objectives")
		run.tick(0.1, Vector2.UP, true, true)
		run.health = 0
		run = retry(run)
		if not run:
			return
		for i in run.goal:
			run.enemies[0].hp = 0
			run.tick(STEP, Vector2.ZERO, false)
			check(run.remaining == run.goal - i - 1, "one pip per kill")
		check(not run.won and not run.exit_open and not run.boss and run.next_floor(0) == run, "missing crystals")
		collect(run)
		if stage == 9:
			break
		if stage in [1, 3, 5, 6, 8]:
			check(run.chest == Run.READY and not run.exit_open and run.next_floor(0) == run, "chest required")
			run.hero = run.map.chest + Vector2.LEFT * 15
			run.tick(STEP, Vector2.RIGHT, false)
			check(run.offers.size() == 3 and not run.snapshot().taken and not run.exit_open, "pending choice survives interruption")
			check(run.next_floor(0) == run, "pending choice blocks progression")
			if not run.offers:
				return
			run.equip(1)
			var again := retry(run)
			if not again:
				return
			check(again.chest == Run.TAKEN and again.remaining == again.goal, "claimed on retry")
			for i in again.goal:
				again.enemies[0].hp = 0
				again.tick(STEP, Vector2.ZERO, false)
			collect(again)
			check(again.chest == Run.TAKEN and again.exit_open, "cannot farm re-clears")
			run = again
		else:
			check(run.chest == Run.SKIP, "no extra chest")
		check(run.exit_open, "gate opens once everything is done")
		var gear := run.bow
		run.health = 1
		run = run.next_floor(stage + 70)
		check(run.bow == gear, "carry bow")
	check(run.won and not run.exit_open and not run.enemies and not run.shots, "dragon ends campaign")
	run = retry(run)
	if not run:
		return
	run.tick(1, Vector2.LEFT, true, true)
	check(run.won and not run.boss and not run.shots and run.clock == 0, "reopen celebration")
	run = run.next_floor(99)
	check(not run.won and run.stage == 1 and run.health == 3 and run.bow.kind == Run.FROST and run.chest == Run.HIDDEN, "fresh replay")

func crystals_first():
	for stage in range(1, 10):
		var run := Run.new(17, stage)
		collect(run)
		check(not run.won and not run.exit_open and run.remaining == run.goal, "crystals alone never skip combat")
		if stage == 9:
			run.boss.hp = 0
			run.tick(STEP, Vector2.ZERO, false)
			check(run.won, "dragon last also wins")

func corrupt():
	var valid := Run.new(42, 2).snapshot()
	for field in valid:
		var data := valid.duplicate()
		data.erase(field)
		check(not Run.from_snapshot(data), "missing " + field)
	for pair in [["version", 2], ["stage", 10], ["stage", 1.1], ["stage", 0], ["seed", INF],
			["seed", "1"], ["won", true], ["taken", true], ["won", 0], ["bow", {}],
			["bow", [0]], ["bow", [3, 3, 1, 3, 3]], ["bow", [1, 2, 1, 1, 1.1]]]:
		var data := valid.duplicate()
		data[pair[0]] = pair[1]
		check(not Run.from_snapshot(data), "reject %s" % str(pair))

func phase_change():
	for stage in [3, 6, 9]:
		for prior in [1, 2]:
			var run := Run.new(7, stage)
			var fight := run.encounter
			for i in prior:
				fight.warn(run.boss, run.hero)
			check(fight.phase == 1, "first phase before half health")
			run.boss.hp = run.boss.max_hp / 2
			for special in [true, false, true]:
				fight.warn(run.boss, run.hero)
				var signature := fight.move == Fight.STAMP or fight.vertical or fight.move == Fight.RING
				check(fight.phase == 2 and signature == special, "phase two cadence after %d turns on stage %d" % [prior, stage])

func arena(stage: int, second: bool, turn: int, action: String, step: float):
	var run := Run.new(123, stage)
	var fight := run.encounter
	var boss := run.boss
	check(run.enemies.size() == 1 and run.target() == boss, "solo ring")
	if second:
		boss.hp = boss.max_hp / 2
		fight.phase = 2
	fight.turn = turn
	if stage == 3 and turn == 1:
		run.hero = boss.pos
	if stage == 6 and turn == 1:
		run.hero = boss.pos + Vector2.UP * 30
	while fight.state == Fight.REST:
		run.tick(step, Vector2.ZERO, false)
	check(fight.timer >= 0.9, "generous warning")
	var locked := fight.end
	var dodged := false
	var walked := false
	for i in 300:
		var move := Vector2.ZERO
		var dodge := false
		if action == "walk":
			match fight.move:
				Fight.CHARGE: move = Vector2.DOWN
				Fight.STAMP: move = Vector2.RIGHT
				Fight.ERUPT: move = Vector2.RIGHT if second else Vector2.DOWN
				Fight.SWEEP, Fight.RING:
					var lane := run.hero.x if fight.vertical else run.hero.y
					if absf(lane - fight.gap) > 4:
						move = (Vector2.RIGHT if fight.vertical else Vector2.DOWN) * signf(fight.gap - lane)
			walked = walked or move != Vector2.ZERO
		elif action == "dodge" and not dodged:
			match fight.move:
				Fight.CHARGE:
					dodge = fight.state == Fight.ACTIVE and boss.pos.distance_to(run.hero) < 52
					move = Vector2.RIGHT
				Fight.STAMP, Fight.ERUPT:
					dodge = fight.timer < 0.08
					move = Vector2.RIGHT
				Fight.SWEEP:
					var along := run.hero.y if fight.vertical else run.hero.x
					dodge = fight.state == Fight.ACTIVE and absf(along - fight.front) < 28
					move = fight.end.direction_to(fight.origin)
				Fight.RING:
					dodge = fight.state == Fight.ACTIVE and boss.pos.distance_to(run.hero) - fight.front < 35
					move = run.hero.direction_to(boss.pos)
			if not dodge:
				move = Vector2.ZERO
			dodged = dodge
		run.tick(step, move, false, dodge)
		check(fight.end == locked and run.map.walkable(run.hero), "locked and on land")
		if fight.state == Fight.REST:
			break
	var context := str([stage, second, turn, action, step])
	check(fight.exposed() == (action != "idle") and fight.timer > 0.9, "recovery " + context)
	check(run.health == (2 if action == "idle" else 3), "single hit or escape " + context)
	check(action != "dodge" or dodged, "actual dodge " + context)
	check(action != "walk" or walked, "walking escape " + context)
	if fight.move == Fight.CHARGE:
		check(boss.pos.is_equal_approx(locked) and not run.map.walkable(locked + Vector2.LEFT * 16), "wall impact")
	var hp := boss.hp
	run.impact(Run.Shot.new(run.hero, Vector2.RIGHT, run.bow), boss)
	check(hp - boss.hp == (0 if action == "idle" else 4), "guard breaks only after escape")

# Hold still and tap five times a second, then try three taps per second
# and one cardinal move per warning after a quarter-second reaction delay.
func play(stage: int, weapon: Run.Bow, evade: bool, dash := false):
	var run := Run.new(11, stage)
	run.bow = weapon
	var fight := run.encounter
	check(run.boss.hp == [168, 300, 552][stage / 3 - 1], "triple boss health")
	var move := Vector2.ZERO
	var path := 0
	var saw_second := false
	for i in 60 * 125:
		if evade and fight.state == Fight.WARN and path != fight.turn and fight.duration - fight.timer >= 0.25:
			path = fight.turn
			var from_center := run.hero - run.map.arena.get_center()
			match fight.move:
				Fight.SWEEP, Fight.RING:
					var here := run.hero.x if fight.vertical else run.hero.y
					move = (Vector2.RIGHT if fight.vertical else Vector2.DOWN) * signf(fight.gap - here)
				Fight.CHARGE:
					if absf(from_center.x) > absf(from_center.y):
						move = Vector2.UP if from_center.y > 0 else Vector2.DOWN
					else:
						move = Vector2.LEFT if from_center.x > 0 else Vector2.RIGHT
				Fight.STAMP:
					move = Vector2.LEFT if from_center.x >= 0 else Vector2.RIGHT
				Fight.ERUPT:
					if fight.phase == 1:
						move = Vector2.UP if from_center.y > 0 else Vector2.DOWN
					else:
						move = Vector2.LEFT if from_center.x > 0 else Vector2.RIGHT
		if fight.state != Fight.WARN or fight.duration - fight.timer >= 0.75:
			move = Vector2.ZERO
		if fight.state == Fight.WARN and fight.phase == 2:
			saw_second = true
		var dodge := dash and move != Vector2.ZERO
		run.tick(STEP, move, i % (20 if evade else 12) == 0, dodge)
		if dodge:
			move = Vector2.ZERO
		if not run.boss or run.health == 0:
			break
	var context := str([stage, weapon.stats(), evade, run.clock, run.health])
	if evade:
		check(not run.boss and run.health > 0 and saw_second, "moving player wins after two phases " + context)
		check(run.clock >= 8 and run.clock < 110, "boss pacing " + context)
		if weapon.stats() == Run.Bow.new().stats():
			check(run.health == 3, "starter clears both phases without damage " + context)
			check(fight.turn >= 3 * [3, 5, 9][stage / 3 - 1], "starter cycles vs baseline")
			print("Starter ", "dash" if dash else "walk", " ", stage, " in ", fight.turn, " attacks, %.2fs, " % run.clock, run.health, " hearts")
	else:
		check(run.health == 0 and run.boss and run.boss.hp == run.boss.max_hp, "parked rapid fire loses " + context)

func boss_pacing():
	for stage in [3, 6, 9]:
		play(stage, Run.Bow.new(), false)
		play(stage, Run.Bow.new(), true)
		play(stage, Run.Bow.new(), true, true)
		for level in Run.REWARDS:
			if level >= stage:
				break
			for kind in 4:
				for style in 2:
					var weapon := Run.reward_bow(level, kind, style)
					if weapon.stats() == Run.Bow.new().stats():
						continue
					play(stage, weapon, false)
					if level == stage - 1 or stage == 3:
						play(stage, weapon, true)

func _init():
	checkpoints()
	crystals_first()
	phase_change()
	boss_pacing()
	corrupt()
	for step in [STEP, 0.05]:
		for action in ["idle", "dodge", "walk"]:
			for stage in [3, 6, 9]:
				for second in [false, true]:
					arena(stage, second, 0, action, step)
					if stage != 3 or second:
						arena(stage, second, 1, action, step)
					if stage == 6 and second:
						arena(stage, second, 2, action, step)
						arena(stage, second, 3, action, step)
	print("Campaign ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
