extends Node2D

const Run = preload("res://run.gd")
const Art = preload("res://art.gd")
const CENTER = Run.VIEW
const GOLD = Color("ffe477")
const MINT = Color("63ffcc")
const RED = Color("ff5462")
var art := Art.new()
var run: Run
var paused := false
var camera: Vector2

var choice := 0
var menu_held := false
var wait_release := false
var retry_ready := false
var preview := 0.0
var saved: Run
var results := []
var started := 0
var previous := 0
var sample_start := 0
var intervals := PackedInt64Array()
var slow := 0
var accumulator := 0.0

func _ready():
	preload("res://controls.gd").setup()
	RenderingServer.frame_post_draw.connect(frame_drawn)
	start(Run.new(randi()))

func start(next: Run):
	run = next
	art.bake(run.map)
	paused = false
	camera = CENTER - run.hero.round()
	queue_redraw()

func benchmark(count: int):
	if not saved:
		saved = run
		results.clear()
	start(Run.new(713, 1, count))
	started = 0
	sample_start = 0
	accumulator = 0
	slow = 0
	intervals.clear()

# Time completed render intervals, independent of simulation steps and delta clamping.
func frame_drawn():
	if not saved or results.size() == 2 or (results.size() == 1 and run.load_count == 5):
		return
	var now := Time.get_ticks_usec()
	if not started:
		started = now
	if now - started < 3000000:
		return
	if not sample_start:
		sample_start = now
		previous = now
		return
	var elapsed := now - previous
	previous = now
	if elapsed > 33300:
		slow += 1
	intervals.append(elapsed)
	if now - sample_start >= 10000000 or intervals.size() == 65536:
		intervals.sort()
		var n := intervals.size()
		results.append([n * 1000000.0 / (now - sample_start),
			intervals[ceili(n * 0.95) - 1] / 1000.0, slow * 100.0 / n])
		queue_redraw()

func menu(axis: float, accept: bool):
	if absf(axis) < 0.25:
		menu_held = false
	elif not menu_held and absf(axis) > 0.45:
		if choice < 0:
			choice = 0 if axis < 0 else 1
			accept = false
		else:
			choice = posmod(choice + int(signf(axis)), 3)
		menu_held = true
		preview = 0.0
		queue_redraw()
	if accept and choice >= 0:
		wait_release = true
		if run.offers:
			run.equip(choice)
			return
		match choice:
			0: paused = false
			1: benchmark(5)
			2: get_tree().quit()
		queue_redraw()

func _process(delta):
	var back := Input.is_action_just_pressed("pause") or Input.is_action_just_pressed("back")
	var test := Input.is_action_just_pressed("benchmark")
	var fresh_fire := Input.is_action_just_pressed("fire")
	var pressed := fresh_fire or Input.is_action_pressed("fire")
	var confirm := Input.is_action_just_pressed("confirm")
	var space_held := confirm or Input.is_action_pressed("confirm")
	var held := pressed or space_held
	# Release and re-press can both arrive before the next rendered frame.
	if not held or (fresh_fire and not space_held) or (confirm and not pressed):
		wait_release = false
	var accept := not wait_release and (fresh_fire or confirm)
	var move := Input.get_vector("west", "east", "north", "south")
	if run.offers:
		preview += delta
		menu(move.x, accept)
		queue_redraw()
		return
	if fresh_fire or back or test:
		run.aim_locked = false
	if saved:
		if back or test or (accept and results.size() == 2):
			wait_release = true
			start(saved)
			saved = null
			return
		if results.size() == 2:
			return
		if results.size() == 1 and run.load_count == 5:
			benchmark(48)
		accumulator += minf(delta, 0.25)
		while accumulator >= 1.0 / 60:
			run.tick(1.0 / 60, Vector2.ZERO, true)
			accumulator -= 1.0 / 60
	elif test:
		benchmark(5)
		return
	elif back:
		wait_release = held
		paused = not paused
		menu_held = move.length() > 0.25
		choice = 0
		queue_redraw()
		return
	elif paused:
		menu(move.y, accept)
		return
	elif run.health <= 0:
		if absf(move.x) < 0.25:
			menu_held = false
		if not retry_ready and not menu_held and absf(move.x) > 0.45:
			retry_ready = true
			queue_redraw()
		elif retry_ready and accept:
			wait_release = true
			start(Run.new(randi()))
		return
	else:
		var fire := pressed and not wait_release
		# Let the player read the first cue before enemies move.
		if run.depth == 1 and run.clock == 0 and not move and not fire:
			return
		run.tick(minf(delta, 0.05), move, fire)
		if run.health <= 0:
			retry_ready = false
			menu_held = absf(move.x) > 0.25
			wait_release = held
		elif run.hero.distance_to(run.map.pixel(run.map.exit)) < 12:
			start(run.next_floor(randi()))
		elif run.offers:
			choice = -1
			preview = 0
			menu_held = absf(move.x) > 0.25
			wait_release = held
	camera = CENTER - run.hero.round()
	queue_redraw()

func sprite(texture: Texture2D, p: Vector2, tint := Color.WHITE):
	draw_texture(texture, p - (texture.get_size() / 2).floor(), tint)

func line(a: Vector2, b: Vector2, color: Color, width := 1):
	draw_line(a.round(), b.round(), color, width)

func arrow(p: Vector2, dir: Vector2):
	var side := dir.orthogonal()
	line(p - dir * 7, p + dir * 4, Art.INK, 3)
	line(p - dir * 7, p + dir * 4, GOLD)
	for sign_x in [-1, 1]:
		line(p + dir * 5, p + side * 2 * sign_x + dir, Color.WHITE, 2)
		line(p - dir * 4, p - dir * 7 + side * 2 * sign_x, MINT)

func draw_hero():
	var p := CENTER
	draw_rect(Rect2(p + Vector2(-8, 6), Vector2(16, 4)), Art.INK)
	if run.moving:
		var foot := -3 if int(run.clock * 12) % 2 else 2
		draw_rect(Rect2(p + Vector2(foot, 8), Vector2(3, 2)), Color("bb8c65"))
	var dir := run.facing
	if dir.x < 0:
		draw_set_transform(p + Vector2.RIGHT, 0, Vector2(-1, 1))
		sprite(art.hood, Vector2.ZERO)
		draw_set_transform(Vector2.ZERO)
	else:
		sprite(art.hood, p)
	if run.immune > 0 and int(run.clock * 12) % 2:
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
	var gate := run.map.pixel(run.map.exit) + camera
	draw_circle(gate, 17 + 2 * sin(run.clock * 4), Color(0.12, 1, 0.78, 0.15))
	sprite(art.portal, gate)
	for i in 6:
		var height := fmod(run.clock * 16 + i * 5, 30)
		draw_rect(Rect2(gate + Vector2((i * 13) % 23 - 11, 3 - floor(height)), Vector2(1, 2)), MINT)
	if run.chest == Run.READY:
		var chest := run.map.chest
		sprite(art.chest, chest + camera)
		sprite(art.spark, chest + camera + Vector2(0, -13 + round(sin(run.clock * 5) * 2)))
	for e in run.enemies:
		if not view.has_point(e.pos):
			continue
		var p := camera + e.pos.round()
		draw_rect(Rect2(p + Vector2(-6, 5), Vector2(12, 3)), Art.INK)
		if e.windup > 0:
			line(p, p + e.aim * 32, RED)
		if e.kind != Run.SLIME:
			p.y -= 3 + round(sin(run.clock * 9 + e.pos.x * 0.05) * 2)
		var bar := p + Vector2(-7, -15)
		draw_rect(Rect2(bar, Vector2(14, 4)), Art.INK)
		draw_rect(Rect2(bar + Vector2.ONE, Vector2(12, 2)), Color("632448"))
		draw_rect(Rect2(bar + Vector2.ONE, Vector2(ceili(12.0 * e.hp / e.max_hp), 2)), Color("ff8680"))
		if e.windup > 0:
			line(p + Vector2(0, -23), p + Vector2(0, -20), GOLD, 3)
			draw_rect(Rect2(p + Vector2(-1, -18), Vector2(2, 2)), GOLD)
		sprite(art.foes[e.kind], p, Color(2, 2, 2) if e.flash > 0 else Color.WHITE)
		if e.frost > 0 or e.ticks:
			sprite(art.effects[Run.FROST if e.frost > 0 else Run.EMBER], p + Vector2(10, -9))
	draw_hero()
	for shot in run.shots:
		var p := shot.pos.round() + camera
		if shot.hostile:
			draw_circle(p, 5, RED)
			draw_circle(p, 3, GOLD)
			draw_circle(p, 1, Color.WHITE)
		else:
			var dir := shot.velocity.normalized()
			line(p - dir * 12, p - dir * 6, Art.HUES[shot.bow.kind], 2)
			arrow(p, dir)
	draw_rect(Rect2(5, 5, 63, 15), Art.INK)
	for i in 5:
		sprite(art.heart, Vector2(12 + i * 12, 12), Color.WHITE if i < run.health else Color("444464"))
	sprite(art.effects[run.bow.kind], Vector2(76, 12))
	for i in run.bow.tier:
		sprite(art.star, Vector2(87 + i * 10, 12))
	draw_hud()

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

func draw_hud():
	var corner := Vector2(272, 6)
	draw_rect(Rect2(corner - Vector2(2, 2), Vector2(46, 38)), Art.INK)
	draw_texture(art.chart, corner)
	draw_rect(Rect2(corner + (Vector2(run.map.exit) / 2).floor() - Vector2.ONE, Vector2(3, 3)), MINT)
	if run.chest == Run.READY:
		var chest := run.map.chest
		draw_rect(Rect2(corner + (chest / 32).floor() - Vector2.ONE, Vector2(2, 2)), Color("ff9c40"))
	draw_rect(Rect2(corner + (run.hero / 32).floor() - Vector2.ONE, Vector2(3, 3)), GOLD)
	if saved:
		if results.size() == 2:
			panel(Rect2(19, 51, 282, 138))
			label(32, 74, "BENCHMARK", GOLD, 15)
			label(32, 95, "Foes      FPS        P95 ms      >33.3 ms", MINT)
			for i in 2:
				var y := 115 + i * 18
				label(32, y, str([5, 48][i]))
				label(82, y, "%.1f" % results[i][0])
				label(144, y, "%.2f" % results[i][1])
				label(222, y, "%.1f%%" % results[i][2])
			button_hint(40, 168, "B Back", false)
		else:
			draw_rect(Rect2(0, 216, 320, 24), Art.INK)
			var phase := "Sample" if sample_start else "Warm up"
			label(8, 232, "%s    %d foes    %s" % ["Normal" if run.load_count == 5 else "Stress", run.load_count, phase], MINT)
			button_hint(258, 228, "B Back", false)
			if started:
				draw_rect(Rect2(0, 216, minf(320, (Time.get_ticks_usec() - started) * 320.0 / 13000000), 2), GOLD)
	elif run.offers:
		draw_cards()
	elif paused:
		panel(Rect2(83, 46, 154, 148))
		label(100, 70, "PAUSE     %02d" % run.depth, GOLD, 15)
		for i in 3:
			var y := 91 + i * 26
			if choice == i:
				draw_rect(Rect2(91, y - 10, 138, 23), Color("363752"))
				arrow(Vector2(102, y + 1), Vector2.RIGHT)
			sprite(art.menu_icons[i], Vector2(118, y + 1))
			label(129, y + 5, ["Resume", "Benchmark", "Quit"][i], MINT if i == choice else Color.WHITE)
		button_hint(101, 178, "A Pick", true)
		button_hint(170, 178, "B Back", false)
	elif run.health <= 0:
		panel(Rect2(89, 84, 142, 72))
		label(108, 111, "DEPTH   %02d" % run.depth, GOLD, 15)
		sprite(art.retry, Vector2(118, 134))
		if retry_ready:
			button_hint(141, 134, "A Retry", true)
		else:
			arrow(Vector2(155, 134), Vector2.LEFT)
			arrow(Vector2(182, 134), Vector2.RIGHT)
	elif run.clock == 0 and run.depth == 1:
		draw_rect(Rect2(93, 202, 134, 30), Art.INK)
		button_hint(105, 217, "A Hold", true)
		arrow(Vector2(170, 217), Vector2.RIGHT)
		sprite(art.portal, Vector2(207, 217))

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
