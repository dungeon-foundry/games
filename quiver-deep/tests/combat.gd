extends SceneTree

const Run = preload("res://run.gd")
var failed := false

func check(ok, what):
	if not ok:
		failed = true
		printerr("FAIL ", what)

func aiming():
	var run := Run.new(7)
	run.hero = Vector2(128, 128)
	run.map.tiles.fill(1)
	var near := Run.Enemy.new(run.hero, Run.BAT, 1)
	var far := Run.Enemy.new(run.hero, Run.SLIME, 1)
	run.enemies.assign([near])
	for angle in [-15.01, -15.0, 15.0, 15.01, 180.0]:
		var dir := Vector2.from_angle(deg_to_rad(angle))
		near.pos = run.hero + dir * 48
		var expected := dir if absf(angle) <= 15 else Vector2.RIGHT
		check(run.target().is_equal_approx(expected), "angle %s" % angle)
	near.pos = run.hero + Vector2(20, 6)
	far.pos = run.hero + Vector2(60, -8)
	run.enemies.append(far)
	check(run.target().y < 0, "nearer outside ignored")
	near.pos = run.hero + Vector2(20, 5)
	far.pos = run.hero + Vector2(60, 0)
	check(run.target().y > 0, "distance beats alignment")
	far.pos = run.hero + Vector2(20, -5)
	check(run.target().y > 0, "stable tie")
	near.hp = 0
	check(run.target().y < 0, "dead ignored")
	run.tick(0.01, Vector2.ZERO, true)
	var shot := run.shots[0]
	var launch := shot.velocity
	check(launch.y < 0 and run.facing == Vector2.RIGHT, "assist preserves facing")
	# A different foe enters the cone before the next arrow.
	run.enemies.assign([Run.Enemy.new(run.hero + Vector2(90, 12), Run.MAGE, 1)])
	var start := run.hero
	for i in 15:
		run.tick(1.0 / 60, Vector2.LEFT, true)
	check(run.hero.x < start.x and run.facing == Vector2.RIGHT, "backpedal")
	check(run.shots.size() == 2 and run.shots.back().velocity.y > 0, "reacquire each shot")
	check(shot.velocity == launch, "no homing")
	run.enemies.clear()
	run.tick(0.01, Vector2.DOWN, true)
	check(run.hero.y > start.y and run.facing == Vector2.RIGHT, "strafe")
	run.tick(0.01, Vector2.ZERO, true)
	run.tick(0.01, Vector2.ZERO, false)
	check(run.facing == Vector2.RIGHT, "stop and release without flipping")
	run.tick(0.01, Vector2.UP, false)
	check(run.facing == Vector2.UP, "release to turn")
	var diagonal := Vector2(1, -1).normalized()
	run.tick(0.01, diagonal, true)
	check(run.facing.is_equal_approx(diagonal), "move and press together during reload")
	for i in 15:
		run.tick(1.0 / 60, Vector2.LEFT, true)
	check(run.shots.back().velocity.is_equal_approx(diagonal * 240), "held diagonal")
	run.tick(0.01, Vector2.LEFT, false)
	check(run.facing == Vector2.LEFT, "release while moving")
	for i in 15:
		run.tick(1.0 / 60, Vector2.ZERO, false)
	var count := run.shots.size()
	run.tick(0.01, Vector2.ZERO, true)
	run.tick(0.01, Vector2.RIGHT, false)
	check(run.shots.size() == count + 1 and run.shots.back().velocity == Vector2.LEFT * 240, "idle tap")
	check(run.facing == Vector2.RIGHT, "turn immediately after tap")
	run.tick(0.01, Vector2(0.3, 0.8), false)
	check(run.facing.is_equal_approx(Vector2(0.3, 0.8).normalized()), "analog heading")
	run.facing = diagonal
	far.pos = run.hero + diagonal.rotated(deg_to_rad(-14)) * 55
	run.enemies.append(far)
	check(run.target().is_equal_approx(run.hero.direction_to(far.pos)), "diagonal cone")
	far.pos = run.hero + Vector2(140, -125)
	check(run.target() == diagonal, "offscreen")
	run.facing = Vector2.DOWN
	var bat := Run.Enemy.new(run.hero + Vector2(20, 115), Run.BAT, 1)
	far.pos = run.hero + Vector2(-30, 114)
	run.enemies.append(bat)
	check(run.target().is_equal_approx(run.hero.direction_to(bat.pos)), "visible edge bat")

func kiting():
	var run := Run.new(7)
	var start := run.hero
	# Retreat across a real clearing under sustained fire.
	run.hero.x += 44
	var bat := Run.Enemy.new(start + Vector2(158, 0), Run.BAT, 0)
	bat.hp = 100
	run.bow = Run.Bow.new(Run.NEEDLE)
	run.enemies.assign([bat])
	run.tick(1.0 / 60, Vector2.RIGHT, true)
	for i in 120:
		run.tick(1.0 / 60, Vector2.LEFT, true)
	check(run.hero.x < start.x - 153 and run.facing == Vector2.RIGHT, "200 px retreat under fire")
	check(bat.pos.x < start.x and bat.hp <= 76 and run.health == 5, "sustained pursuit and hits")
	var mage := Run.Enemy.new(start + Vector2(65, 0), Run.MAGE, 0)
	run.enemies.assign([mage])
	run.shots.clear()
	run.update_enemy(mage, 0.02)
	check(mage.pursuing and not mage.windup, "aggro across screen without attacking")
	mage.pos.x = start.x + 145
	run.update_enemy(mage, 0.02)
	check(mage.pos.x < start.x + 145 and not mage.windup, "pursuit beyond aggro range")
	run.hero = start
	run.update_enemy(mage, 0.02)
	check(mage.windup > 0, "visible windup")
	run.hero.x -= 20
	run.update_enemy(mage, 0.5)
	check(mage.windup == 0 and not run.shots, "cancel offscreen release")
	var orb := Run.Shot.new(mage.pos, Vector2.RIGHT, null)
	check(not run.update_shot(orb, 0.01), "orb leaves view")
	var arrow := Run.Shot.new(run.hero, Vector2.RIGHT, run.bow)
	for i in 45:
		run.update_shot(arrow, 1.0 / 60)
	check(mage.hp < mage.max_hp, "arrow reaches beyond viewport")

func _init():
	aiming()
	kiting()
	var run := Run.new(7)
	var map := run.map
	check(map.tiles == Run.new(7).map.tiles, "repeated seed")
	map.tiles.fill(0)
	map.carve(Vector2i(5, 5), Vector2i(4, 4))
	map.tiles[5 * map.SIZE.x + 6] = 0
	run.hero = map.pixel(Vector2i(5, 5))
	var hidden := Run.Enemy.new(run.hero + Vector2(32, 4), Run.BAT, 1)
	var close := Run.Enemy.new(run.hero + Vector2(0, 40), Run.SLIME, 1)
	var far := Run.Enemy.new(run.hero + Vector2(-60, 0), Run.MAGE, 1)
	run.enemies.assign([hidden, far, close])
	check(run.target() == Vector2.RIGHT, "wall blocks in-cone assist")
	check(not map.clear_ray(run.hero, hidden.pos), "wall")
	check(not map.clear_ray(run.hero, run.hero + Vector2(32, 32)), "corner")
	check(not map.clear_ray(hidden.pos, run.hero), "reverse")
	check(not run.update_shot(Run.Shot.new(run.hero, Vector2.RIGHT, run.bow), 0.13), "arrow blocked")
	check(hidden.hp == 8, "no damage through wall")
	check(not run.update_shot(Run.Shot.new(hidden.pos, Vector2.LEFT, null), 0.38), "orb blocked")
	check(run.health == 5, "safe behind wall")
	for i in 15:
		run.tick(1.0 / 60, Vector2.RIGHT, true)
	check(run.hero.x > 88 and run.hero.x < 92, "slide stops")
	var graze := Vector2(90, 77)
	for i in 12:
		graze = map.slide(graze, Vector2.RIGHT * 1.5)
		check(map.walkable(graze), "grazing slide stays on land")
	check(graze.x > 100, "slide around lip")
	check(close.hp == 16 and run.facing == Vector2.RIGHT, "no sideways shot")
	check(hidden.pos == Vector2(120, 92), "occluded enemy idle")
	var duel := Run.new(8)
	var mage := Run.Enemy.new(duel.hero + Vector2(40, 0), Run.MAGE, 0)
	duel.enemies.assign([mage])
	duel.tick(0.01, Vector2.ZERO, false)
	check(mage.windup > 0 and duel.shots.is_empty(), "tell")
	for i in 32:
		duel.tick(1.0 / 60, Vector2.ZERO, false)
	check(duel.shots.size() == 1, "mage fires")
	print("Combat ", "FAIL" if failed else "PASS")
	quit(1 if failed else 0)
