extends Node2D

const Run = preload("res://run.gd")
const Art = preload("res://art.gd")
const Save = preload("res://save.gd")
const CENTER = Run.VIEW
const GOLD = Color("ffe477")
const MINT = Color("63ffcc")
const RED = Color("ff5462")
var art := Art.new()
var saves := Save.new()
var unsaved := false
var quit_anyway := false
var waiting_for_release := false
var run: Run
var paused := false
var camera: Vector2

var choice := 0
var menu_held := false
var retry_ready := false
var quiet_time := 0.0
var preview := 0.0
var taps := {}
var fire_key_down := false

func _ready():
	preload("res://controls.gd").setup()
	var restored := saves.restore()
	unsaved = saves.locked
	start(restored if restored else Run.new(randi()))
	if not restored and not unsaved:
		checkpoint()

func checkpoint() -> bool:
	unsaved = not saves.store(run)
	return not unsaved

func start(next: Run):
	run = next
	art.bake(run.map, run.stage)
	retry_ready = false
	quiet_time = 0
	preview = 0
	waiting_for_release = Input.get_vector("west", "east", "north", "south").length() > 0.25
	paused = false
	camera = CENTER - run.hero.round()
	queue_redraw()

func menu(axis: float, accept: bool):
	if absf(axis) < 0.25:
		menu_held = false
	elif not menu_held and absf(axis) > 0.45:
		if choice < 0:
			choice = 0 if axis < 0 else 1
		else:
			choice = posmod(choice + int(signf(axis)), 2 if paused else 3)
		menu_held = true
		quit_anyway = false
		if run.offers:
			preview = 0.0
		queue_redraw()
		return
	if accept and choice >= 0:
		if run.offers:
			run.equip(choice)
			checkpoint()
		elif choice == 0:
			paused = false
		elif unsaved and not quit_anyway and not checkpoint():
			quit_anyway = true
		else:
			get_tree().quit()
		queue_redraw()

# FRT can deliver both edges between updates. The web pad uses action_press
# directly, so it only appears in the frame snapshot.
func _input(event):
	if event is InputEventJoypadMotion or event is InputEventMouseMotion:
		return
	if event is InputEventKey and event.is_action("fire"):
		if event.pressed and fire_key_down:
			return
		fire_key_down = event.pressed
	for action in ["fire", "back", "pause", "west", "east", "north", "south"]:
		if event.is_action_pressed(action):
			taps[action] = true

func _process(delta):
	var back := taps.has("back") or Input.is_action_just_pressed("back")
	var accept := taps.has("fire") or Input.is_action_just_pressed("fire") or Input.is_action_just_pressed("confirm")
	var pause := taps.has("pause") or Input.is_action_just_pressed("pause")
	var move := Input.get_vector("west", "east", "north", "south")
	if not move:
		move = Vector2(int(taps.has("east")) - int(taps.has("west")),
			int(taps.has("south")) - int(taps.has("north"))).normalized()
	taps.clear()
	if run.offers:
		preview += delta
		menu(move.x, accept)
		queue_redraw()
		return
	if pause or (back and paused):
		run.cancel_actions()
		paused = not paused
		quit_anyway = false
		menu_held = move.length() > 0.25
		choice = 0
		queue_redraw()
		return
	if paused:
		menu(move.y, accept)
		return
	if run.health <= 0 or run.won:
		preview += delta
		# Let the last volley finish before offering a fresh campaign.
		if not retry_ready:
			if accept or Input.is_action_pressed("fire") or Input.is_action_pressed("confirm"):
				quiet_time = 0
			else:
				quiet_time += delta
				retry_ready = not run.won or quiet_time >= 0.6
		elif accept:
			if run.won:
				start(run.next_floor(randi()))
				checkpoint()
			else:
				start(Run.from_snapshot(run.snapshot()))
		queue_redraw()
		return
	if run.clock == 0:
		if waiting_for_release:
			waiting_for_release = move.length() > 0.25
			return
		if not move and not accept and not back:
			return
	# An arch that opens underfoot must leave the new chest within reach.
	var gate := run.map.pixel(run.map.exit)
	var can_enter := run.exit_open and run.hero.distance_to(gate) >= 12
	run.tick(minf(delta, 0.05), move, accept, back)
	if run.health <= 0 or run.won:
		run.cancel_actions()
		retry_ready = not run.won and not Input.is_action_pressed("fire") and not Input.is_action_pressed("confirm")
		quiet_time = 0
		preview = 0
		if run.won:
			checkpoint()
	elif run.offers:
		choice = -1
		preview = 0
		menu_held = absf(move.x) > 0.25
	elif can_enter and run.hero.distance_to(gate) < 12:
		start(run.next_floor(randi()))
		checkpoint()
	camera = CENTER - run.hero.round()
	queue_redraw()

func sprite(texture: Texture2D, p: Vector2, tint := Color.WHITE):
	draw_texture(texture, p - (texture.get_size() / 2).floor(), tint)

func line(a: Vector2, b: Vector2, color: Color, width := 1):
	draw_line(a.round(), b.round(), color, width)

func arrow(p: Vector2, dir: Vector2, tail := MINT):
	var side := dir.orthogonal()
	line(p - dir * 7, p + dir * 4, Art.INK, 3)
	line(p - dir * 7, p + dir * 4, GOLD)
	for sign_x in [-1, 1]:
		line(p + dir * 5, p + side * 2 * sign_x + dir, Color.WHITE, 2)
		line(p - dir * 4, p - dir * 7 + side * 2 * sign_x, tail)

func draw_hero(mark: Run.Enemy):
	var p := CENTER
	if run.dodge_time > 0:
		for step in [2, 1]:
			var ghost: Vector2 = (p - run.dodge_dir * step * 13).round()
			sprite(art.hood, ghost, Color(0.5, 1, 0.9, 0.65 / step))
			sprite(art.spark, ghost + run.dodge_dir.orthogonal() * (9 if step == 1 else -9))
		for i in [-1, 0, 1]:
			var start: Vector2 = p + run.dodge_dir.orthogonal() * i * 5
			line(start, start - run.dodge_dir * (36 - absi(i) * 8), MINT, 2)
	draw_rect(Rect2(p + Vector2(-8, 6), Vector2(16, 4)), Art.INK)
	if run.moving:
		var foot := -3 if int(run.clock * 12) % 2 else 2
		draw_rect(Rect2(p + Vector2(foot, 8), Vector2(3, 2)), Color("bb8c65"))
	var dir := run.aim_at(mark)
	if dir.x < 0:
		draw_set_transform(p + Vector2.RIGHT, 0, Vector2(-1, 1))
		sprite(art.hood, Vector2.ZERO)
		draw_set_transform(Vector2.ZERO)
	else:
		sprite(art.hood, p)
	if run.dodge_time > 0 or (run.immune > 0 and int(run.clock * 12) % 2):
		draw_arc(CENTER, 12, 0, TAU, 16, Color.WHITE)
	var side := dir.orthogonal()
	var bow := p + dir * 12
	for n in [-1, 1]:
		var tip: Vector2 = bow + side * 7 * n - dir * 4
		line(tip, p + dir * 4, Color("ead7a6"))
		line(tip, bow + dir, Art.INK, 4)
		line(tip, bow + dir, Color("ffa735"), 2)
		line(tip, tip + dir, GOLD, 2)
		line(tip, tip + dir * 3 + side * n * 2, Art.HUES[run.bow.kind], 2)
	if run.reload < 0.14:
		arrow(bow, dir)
	else:
		for n in [-1, 1]:
			line(bow + dir * 5, bow + dir * 2 + side * n * 2, GOLD, 2)

func draw_target(p: Vector2):
	var radius := 24 if run.boss else 14
	draw_arc(p, radius, 0, TAU, 40, Art.INK, 4)
	draw_arc(p, radius, 0, TAU, 40, Color.WHITE, 2)
	for dir in [Vector2.LEFT, Vector2.RIGHT, Vector2.DOWN]:
		line(p + dir * radius, p + dir * (radius + 5), Art.INK, 5)
		line(p + dir * radius, p + dir * (radius + 5), GOLD, 2)

func draw_enemy(e: Run.Enemy):
	var p := camera + e.pos.round()
	draw_rect(Rect2(p + Vector2(-6, 5), Vector2(12, 3)), Art.INK)
	if e.windup > 0:
		if e.kind == Run.SUMMONER:
			for side in [-1, 1]:
				sprite(art.spark, p + Vector2.from_angle(run.clock * 5) * 21 * side)
		else:
			var reach := 101 if e.kind == Run.WOLF else 158
			var end := p + e.aim * reach
			line(p, end, Art.INK, 3)
			line(p, end, RED)
			for i in range(24, reach, 12):
				line(p + e.aim * i, p + e.aim * (i + 4), GOLD, 2)
		draw_rect(Rect2(p + Vector2(-3, -34), Vector2(6, 12)), Art.INK)
		draw_rect(Rect2(p + Vector2(-1, -33), Vector2(2, 6)), GOLD)
		draw_rect(Rect2(p + Vector2(-1, -25), Vector2(2, 2)), GOLD)
	var bar := p + Vector2(-7, -21)
	draw_rect(Rect2(bar, Vector2(14, 4)), Art.INK)
	draw_rect(Rect2(bar + Vector2.ONE, Vector2(12, 2)), Color("632448"))
	draw_rect(Rect2(bar + Vector2.ONE, Vector2(ceili(12.0 * e.hp / e.max_hp), 2)), Color("ff8680"))
	var tint := Color(2, 2, 2) if e.flash > 0 else Color.WHITE
	if e.kind == Run.WOLF and e.windup > 0:
		draw_texture_rect(art.wolf, Rect2(p + Vector2(-10, -3), Vector2(21, 10)), false, tint)
	else:
		sprite(art.foes[e.kind], p, tint)
	if e.kind == Run.KNIGHT and e.dash > 0:
		var angle := e.aim.angle()
		draw_arc(p, 10, angle - PI / 3, angle + PI / 3, 10, Art.INK, 6)
		draw_arc(p, 10, angle - PI / 3, angle + PI / 3, 10, GOLD, 3)
		var hub := p + e.aim * 10
		draw_circle(hub, 3, Art.INK)
		draw_circle(hub, 1, GOLD)
		if e.block_flash > 0:
			sprite(art.spark, hub)
	if e.frost > 0 or e.ticks:
		sprite(art.effects[Run.FROST if e.frost > 0 else Run.EMBER], p + Vector2(10, -9))

func _draw():
	if not run:
		return
	draw_texture(art.ground, camera)
	var view := Rect2(-camera - Vector2(16, 16), CENTER * 2 + Vector2(32, 32))
	for flag in art.flags:
		if view.has_point(flag):
			sprite(art.banner, flag + camera)
	for torch in art.torches:
		if view.has_point(torch):
			var flick := int(run.clock * 9 + torch.x / 16) % 3
			sprite(art.flame, camera + torch - Vector2(0, flick % 2))
			draw_rect(Rect2(camera + torch - Vector2(flick, 7 + flick * 2), Vector2.ONE), GOLD)
	if not run.won:
		draw_gate(run.map.pixel(run.map.exit) + camera)
	if run.chest == Run.READY:
		var chest := run.map.chest
		sprite(art.chest, chest + camera)
		sprite(art.spark, chest + camera + Vector2(0, -13 + round(sin(run.clock * 5) * 2)))
	var mark := run.target()
	for e in run.enemies:
		if e != run.boss and view.has_point(e.pos):
			draw_enemy(e)
	if mark:
		draw_target(camera + mark.pos.round())
	run.draw_boss(self, camera)
	draw_hero(mark)
	for shot in run.shots:
		var p := shot.pos.round() + camera
		if shot.hostile:
			draw_circle(p, 5, Art.INK)
			draw_circle(p, 4, RED)
			arrow(p, shot.velocity.normalized(), RED)
		else:
			var dir := shot.velocity.normalized()
			line(p - dir * 12, p - dir * 6, Art.HUES[shot.bow.kind], 2)
			arrow(p, dir)
	draw_hud(mark)

func draw_gate(gate: Vector2):
	if not run.exit_open:
		sprite(art.portal, gate, Color("676181"))
		sprite(art.lock, gate + Vector2.DOWN * 2)
		return
	draw_circle(gate, 17 + 2 * sin(run.clock * 4), Color(0.12, 1, 0.78, 0.15))
	sprite(art.portal, gate)
	for i in 6:
		var height := fmod(run.clock * 16 + i * 5, 30)
		draw_rect(Rect2(gate + Vector2((i * 13) % 23 - 11, 3 - floor(height)), Vector2(1, 2)), MINT)
	if not Rect2(12, 28, 296, 196).has_point(gate):
		var dir := CENTER.direction_to(gate)
		var extent := 1.0 / maxf(absf(dir.x) / 145, absf(dir.y) / 84)
		var pin := (CENTER + dir * (extent + 2 * sin(run.clock * 5))).round()
		draw_circle(pin, 9, Art.INK)
		arrow(pin, dir)
	elif gate.distance_to(CENTER) > 30:
		arrow(gate - Vector2(0, 20 + round(sin(run.clock * 5) * 2)), Vector2.DOWN)

func label(x: int, y: int, text: String, color := Color.WHITE, size := 12):
	draw_string(ThemeDB.fallback_font, Vector2(x, y), text, HORIZONTAL_ALIGNMENT_LEFT, -1, size, color)

func panel(rect: Rect2):
	draw_rect(Rect2(0, 0, 320, 240), Color(0.02, 0.01, 0.09, 0.63))
	draw_rect(rect.grow(2), Color("797291"))
	draw_rect(rect, Art.INK)

func button_hint(x: int, y: int, text: String, east: bool):
	for offset in [Vector2.LEFT, Vector2.UP, Vector2.RIGHT, Vector2.DOWN]:
		var active: bool = offset == (Vector2.RIGHT if east else Vector2.DOWN)
		draw_circle(Vector2(x, y) + offset * 5, 3 if active else 2, GOLD if active else Color("787395"))
	label(x + 11, y + 4, text, GOLD)

# Nine stops, with a crest at each region's boss. Repeat this path at victory.
func draw_path(origin: Vector2, spacing: int):
	line(origin, origin + Vector2.RIGHT * 8 * spacing, Color("554968"), 2)
	for i in 9:
		var p := origin + Vector2.RIGHT * i * spacing
		var active := i + 1 == run.stage and not run.won
		var cleared := i + 1 < run.stage or run.won or (active and run.exit_open)
		draw_circle(p, 5, Art.INK)
		if cleared:
			sprite(art.star if i % 3 == 2 else art.check, p)
		elif i % 3 == 2:
			sprite(art.crests[i / 3], p, Color.WHITE if active else Color("aba4ba"))
		else:
			draw_rect(Rect2(p - Vector2(2, 2), Vector2(5, 5)), GOLD if active else Color("706580"))

	if not run.won:
		var current := origin + Vector2.RIGHT * (run.stage - 1) * spacing
		draw_rect(Rect2(current - Vector2(6, 6), Vector2(12, 12)), GOLD, false, 1)

func draw_map(mark: Run.Enemy):
	var corner := Vector2(272, 6)
	if mark and Rect2(250, -20, 90, 84).has_point(camera + mark.pos):
		corner.y = 200
	draw_rect(Rect2(corner - Vector2(2, 2), Vector2(46, 38)), Art.INK)
	draw_texture(art.chart, corner)
	if not run.exit_open:
		for e in run.enemies:
			if not e.summoned:
				draw_rect(Rect2(corner + (e.pos / 32).floor(), Vector2(2, 2)), RED)
	var gate := corner + (Vector2(run.map.exit) / 2).floor()
	draw_rect(Rect2(gate - Vector2.ONE, Vector2(3, 3)), MINT if run.exit_open else Art.INK)
	if run.chest == Run.READY:
		draw_rect(Rect2(corner + (run.map.chest / 32).floor() - Vector2.ONE, Vector2(3, 3)), Color("ff9c40"))
	draw_rect(Rect2(corner + (run.hero / 32).floor() - Vector2.ONE, Vector2(3, 3)), GOLD)

func draw_goal():
	if run.exit_open:
		draw_rect(Rect2(5, 24, 68 if run.chest == Run.READY else 51, 24), Art.INK)
		sprite(art.check, Vector2(13, 36))
		arrow(Vector2(28, 36), run.hero.direction_to(run.map.pixel(run.map.exit)))
		sprite(art.portal, Vector2(44, 36))
		if run.chest == Run.READY:
			sprite(art.chest, Vector2(61, 36))
		return
	var columns := mini(run.goal, 7)
	draw_rect(Rect2(5, 24, 49 + columns * 8, 21), Art.INK)
	draw_circle(Vector2(13, 34), 6, RED)
	draw_circle(Vector2(13, 34), 4, Art.INK)
	draw_circle(Vector2(13, 34), 2, Color.WHITE)
	label(22, 38, "%02d" % run.remaining)
	for i in run.goal:
		var p := Vector2(43 + i % 7 * 8, 34 if run.goal <= 7 else 30 + i / 7 * 8)
		if i < run.goal - run.remaining:
			line(p - Vector2(3, 0), p + Vector2(-1, 2), MINT, 2)
			line(p + Vector2(-1, 2), p + Vector2(3, -2), MINT, 2)
		else:
			draw_rect(Rect2(p - Vector2(2, 2), Vector2(5, 5)), Color("b36077"))
	sprite(art.lock, Vector2(45 + columns * 8, 34))

func draw_hud(mark: Run.Enemy):
	draw_rect(Rect2(5, 4, 108, 17), Art.INK)
	for i in 5:
		sprite(art.heart, Vector2(12 + i * 12, 12), Color.WHITE if i < run.health else Color("444464"))
	sprite(art.effects[run.bow.kind], Vector2(76, 12))
	for i in run.bow.tier:
		sprite(art.star, Vector2(87 + i * 10, 12))
	draw_rect(Rect2(116, 4, 46, 17), Art.INK)
	button_hint(125, 12, "B", false)
	if run.cooldown <= 0:
		sprite(art.speed, Vector2(152, 12))
	else:
		draw_rect(Rect2(146, 10, 13, 5), Color("514678"))
		draw_rect(Rect2(146, 10, floor(13 * (1 - run.cooldown / Run.DODGE_COOLDOWN)), 5), MINT)
	draw_rect(Rect2(165, 4, 102, 17), Art.INK)
	draw_path(Vector2(172, 12), 11)
	if run.boss:
		draw_rect(Rect2(270, 4, 45, 17), Art.INK)
		sprite(art.crests[art.region], Vector2(280, 12))
		label(290, 16, "%02d" % run.stage, GOLD)
		draw_rect(Rect2(73, 220, 174, 15), Art.INK)
		sprite(art.crests[art.region], Vector2(83, 227))
		draw_rect(Rect2(93, 224, 148, 7), Color("562441"))
		draw_rect(Rect2(93, 224, ceili(148.0 * run.boss.hp / run.boss.max_hp), 7), RED)
		draw_rect(Rect2(166, 223, 2, 9), Art.INK)
	elif not run.won:
		if not run.map.arena.has_area():
			draw_map(mark)
		draw_goal()
	if unsaved:
		draw_rect(Rect2(5, 51, 15, 15), Art.INK)
		sprite(art.disk, Vector2(12, 58))
		line(Vector2(6, 64), Vector2(18, 52), RED, 3)
	if run.offers:
		draw_cards()
	elif paused:
		draw_pause()
	elif run.won or run.health <= 0:
		draw_result()
	elif run.clock == 0:
		draw_intro(mark)

func draw_intro(mark: Run.Enemy):
	var y := 198 if run.boss else 216
	draw_rect(Rect2(18, y - 15, 284, 30), Art.INK)
	sprite(art.crests[art.region], Vector2(30, y))
	label(40, y + 4, "%s  %d" % [Art.REGIONS[art.region], run.stage], GOLD)
	button_hint(137, y, "A", true)
	arrow(Vector2(171, y), Vector2.RIGHT)
	if run.boss:
		icon(art.crests[art.region], 194, y, 2)
	elif mark:
		sprite(art.foes[mark.kind], Vector2(194, y))
	button_hint(221, y, "B", false)
	sprite(art.speed, Vector2(250, y))
	arrow(Vector2(268, y), Vector2.RIGHT)
	sprite(art.star if run.stage == 9 else art.portal, Vector2(288, y))

func draw_pause():
	panel(Rect2(75, 43, 170, 144))
	sprite(art.crests[art.region], Vector2(93, 62))
	label(107, 67, "%s  %d" % [Art.REGIONS[art.region], run.stage], GOLD, 15)
	for i in 2:
		var y := 90 + i * 26
		if choice == i:
			draw_rect(Rect2(83, y - 10, 154, 23), Color("363752"))
			arrow(Vector2(95, y + 1), Vector2.RIGHT)
		sprite(art.menu_icons[i], Vector2(111, y + 1))
		label(122, y + 5, ["Resume", "Quit anyway" if quit_anyway else "Quit"][i], MINT if i == choice else Color.WHITE)
	button_hint(99, 144, "A Pick", true)
	button_hint(169, 144, "B Back", false)
	sprite(art.disk, Vector2(95, 169))
	if unsaved:
		line(Vector2(89, 175), Vector2(101, 163), RED, 3)
		label(108, 173, "Save off" if saves.locked else "Save failed", RED)
	else:
		sprite(art.check, Vector2(112, 169))
		label(123, 173, "Stage saved", MINT)

func draw_result():
	var y := 173 if run.won else 140
	if run.won:
		panel(Rect2(44, 37, 232, 161))
		for i in 36:
			var x := 10 + (i * 73) % 300
			var h := fmod(preview * (22 + i % 5 * 6) + i * 47, 240)
			draw_rect(Rect2(x, floor(h), 2 + i % 2, 4), [GOLD, MINT, RED][i % 3])
		draw_path(Vector2(72, 60), 22)
		for i in 3:
			icon(art.crests[i], 100 + i * 60, 94, 3)
		icon(art.hood, 160, 128 - roundi(absf(sin(preview * 5)) * 6), 2)
		for side in [-1, 1]:
			icon(art.star, 160 + side * 42, 128, 2)
			sprite(art.spark, Vector2(160 + side * 60, 119 + round(sin(preview * 6) * 4)))
	else:
		panel(Rect2(77, 74, 166, 92))
		draw_path(Vector2(96, 93), 16)
		sprite(art.crests[art.region], Vector2(102, 115))
		label(115, 119, "%s  %d" % [Art.REGIONS[art.region], run.stage], GOLD)
		sprite(art.bows[run.bow.kind], Vector2(213, 115))
	sprite(art.retry, Vector2(102, y))
	if retry_ready:
		button_hint(124, y, "A Play again" if run.won else "A Retry", true)
		if run.won:
			sprite(art.crests[0], Vector2(224, y))
	else:
		for i in 3:
			sprite(art.spark, Vector2(144 + i * 16, y + round(sin(preview * 7 + i) * 2)))

func icon(texture: Texture2D, x: int, y: int, scale: int):
	var size := texture.get_size() * scale
	draw_texture_rect(texture, Rect2(Vector2(x, y) - (size / 2).floor(), size), false)

func pips(texture: Texture2D, x: int, y: int, count: int):
	for i in count:
		icon(texture, x + (2 * i - count + 1) * 11, y, 2)

func draw_cards():
	panel(Rect2(7, 7, 306, 226))
	sprite(art.chest, Vector2(23, 19))
	for i in 3:
		var bow = run.offers[i]
		var x := 62 + i * 98
		var rect := Rect2(x - 44, 35, 88, 142)
		var selected := choice == i
		draw_rect(rect.grow(3 if selected else 1), GOLD if selected else Color("716484"))
		draw_rect(rect, Color("373055") if selected else Color("211d3c"))
		if selected:
			for row in 6:
				draw_rect(Rect2(x - 6 + row, 21 + row, 13 - row * 2, 1), GOLD)
		if i == 0:
			icon(art.check, x - 29, 47, 2)
		icon(art.bows[bow.kind], x, 70, 3)
		for j in bow.tier:
			sprite(art.star, Vector2(x + 35, 44 + j * 11))
		draw_rect(Rect2(x - 36, 100, 72, 1), Color("716484"))
		pips(art.power, x, 113, bow.power)
		pips(art.speed, x, 137, bow.rate)
		pips(art.effects[bow.kind], x, 161, bow.strength)
	if choice >= 0:
		draw_demo(run.offers[choice])
		button_hint(191, 222, "A", true)
		sprite(art.check, Vector2(222, 222))
		arrow(Vector2(92, 222), Vector2.LEFT)
		arrow(Vector2(115, 222), Vector2.RIGHT)
	else:
		arrow(Vector2(144, 202), Vector2.LEFT)
		arrow(Vector2(176, 202), Vector2.RIGHT)

func draw_demo(bow: Run.Bow):
	# Illustrate one impact without running a second combat simulation.
	var t := fmod(preview, 2.5)
	var n := 1
	if bow.kind == Run.NEEDLE:
		n += bow.strength
	elif bow.kind == Run.ECHO:
		n = bow.strength
	sprite(art.hood, Vector2(48, 199))
	sprite(art.bows[bow.kind], Vector2(63, 199))
	var x := 70 + t * 160
	var dir := Vector2.RIGHT
	if bow.kind == Run.ECHO and t >= 1.25:
		x = 270 - (t - 1.25) * 160
		dir = Vector2.LEFT
	for i in n:
		var p := Vector2(142 + i * 35, 200)
		var since := t - (p.x - 70) / 160
		if bow.kind == Run.FROST:
			p.x -= floor(16 * (t - 0.6 * clampf(since, 0, bow.strength * 0.6)))
			p.x += 7
		icon(art.dummy, int(p.x), int(p.y), 2)
		if since >= 0:
			if bow.kind == Run.FROST and since < bow.strength * 0.6:
				sprite(art.effects[bow.kind], p + Vector2(17, -6))
			elif bow.kind == Run.EMBER and since < 1.2:
				for j in bow.strength:
					sprite(art.effects[bow.kind], p + Vector2(17 + j * 10, -4 - int(since * 10) % 4))
			elif absf(x - p.x) < 12 and (bow.kind != Run.ECHO or i == 0 or dir == Vector2.LEFT):
				icon(art.spark, int(p.x), 196, 3)
	if x <= 142 + (n - 1) * 35 or bow.kind == Run.ECHO:
		arrow(Vector2(x, 198), dir)
