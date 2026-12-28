extends Node2D

const Run = preload("res://run.gd")
const INK := Color("141e28")
const SEA := Color("2e5056")
const PAPER := Color("fff7da")
const GOLD := Color("ffd653")
const MINT := Color("58f7da")
const RED := Color("ff6953")
const Enemy = preload("res://trial.gd")
const DANGER := Color("ea2654")
@onready var game = get_parent()

func panel(x, y, w, h, color := INK):
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(5)
	style.border_color = Color("ffffff28")
	style.set_border_width_all(2)
	draw_style_box(style, Rect2(x,y,w,h))

func label(p: Vector2, text: String, size := 19, color := PAPER):
	draw_string(ThemeDB.fallback_font,p,text,HORIZONTAL_ALIGNMENT_LEFT,-1,size,color)

func poly(p: Vector2, points: Array, color: Color, outline := false):
	var shape := PackedVector2Array()
	for i in range(0,points.size(),2):
		shape.append(p+Vector2(points[i],points[i+1]))
	if outline:
		shape.append(shape[0])
		draw_polyline(shape,INK,5,true)
		shape.resize(shape.size()-1)
	draw_colored_polygon(shape,color)

func arrow(p: Vector2, dir: Vector2, color: Color):
	var side := dir.orthogonal()
	draw_line(p-dir*9,p+dir*6,color,4)
	draw_colored_polygon(PackedVector2Array([p+dir*11,p+side*8,p-side*8]),color)

func sparkle(p: Vector2, size: float):
	if size < 1.5:
		return
	for i in [1.32,1.0,0.54]:
		var radius: float = size*i
		var shape := PackedVector2Array()
		for j in 8:
			shape.append(p + Vector2.from_angle(PI*j/4)*radius*(0.34 if j%2 else 1.0))
		draw_colored_polygon(shape, INK if i>1 else (GOLD if i==1 else Color.WHITE))

func lock(p: Vector2, ready: bool):
	draw_arc(p+Vector2(7 if ready else 0,-4),7,PI,TAU,12,INK,9,true)
	draw_arc(p+Vector2(7 if ready else 0,-4),7,PI,TAU,12,PAPER,4,true)
	draw_rect(Rect2(p-Vector2(13,5),Vector2(26,21)),INK)
	draw_rect(Rect2(p-Vector2(10,2),Vector2(20,15)),MINT if ready else GOLD)
	draw_rect(Rect2(p-Vector2(2,-2),Vector2(4,7)),INK)

func box_icon(p: Vector2):
	draw_rect(Rect2(p-Vector2(15,12),Vector2(30,24)),GOLD)
	draw_rect(Rect2(p-Vector2(12,9),Vector2(24,18)),Color("cb5036"))
	draw_line(p-Vector2(14,2),p+Vector2(14,-2),GOLD,3)
	draw_rect(Rect2(p-Vector2(4,4),Vector2(8,9)),PAPER)

func buttons(p: Vector2, letter := "A"):
	for v in [Vector2.LEFT, Vector2.UP, Vector2.RIGHT, Vector2.DOWN]:
		draw_circle(p+v*14,5,Color("748fa4"))
	var offset := Vector2.RIGHT if letter=="A" else (Vector2.DOWN if letter=="B" else Vector2.UP)
	var center := p + offset*14
	draw_circle(center,14,GOLD if letter=="A" else (MINT if letter=="B" else Color("98cfff")))
	label(center+Vector2(-7,7),letter,19,INK)

func sword(p: Vector2):
	poly(p,[-6,1,7,-13,15,-15,13,-6,0,6],PAPER)
	poly(p,[-3,3,15,-15,13,-6,0,6],Color("72c8f7"))
	draw_line(p+Vector2(-5,5),p+Vector2(-13,13),GOLD,6)
	draw_line(p+Vector2(-12,-2),p+Vector2(2,12),GOLD,5)

func heart(p: Vector2, full: bool):
	poly(p,[-12,-7,-7,-12,-3,-12,0,-8,3,-12,7,-12,12,-7,12,0,0,12,-12,0],PAPER if full else Color("61839a"))
	if full:
		poly(p,[-10,-6,-6,-10,0,-5,6,-10,10,-6,10,0,0,9,-10,0],Color("ff425f"))
		draw_rect(Rect2(p-Vector2(7,6),Vector2(4,4)),PAPER)

func bolt(p: Vector2, dir: Vector2, color: Color):
	var side := dir.orthogonal()
	for w in [7,3]:
		var c := INK if w==7 else color
		draw_line(p-dir*12,p+dir*11,c,w)
		for s in [-1,1]:
			draw_line(p-dir*7,p-dir*13+side*s*4,c,w)
			draw_line(p+dir*5+side*s*5,p+dir*13,c,w)

func replay(p: Vector2):
	draw_arc(p,11,-PI*0.4,PI*1.24,28,MINT,5,true)
	poly(p,[-15,-9,-3,-12,-6,0],MINT)

func weapon(p: Vector2, role: int):
	if role == Run.WARRIOR:
		sword(p)
	elif role == Run.ARCHER:
		draw_line(p-Vector2(12,12),p+Vector2(12,12),PAPER,2)
		draw_arc(p,17,-PI*0.75,PI*0.25,18,GOLD,4,true)
		bolt(p,Vector2(1,-1).normalized(),MINT)
	else:
		draw_line(p+Vector2(-13,15),p+Vector2(6,-6),GOLD,5)
		poly(p,[1,-12,14,-15,11,-2,3,0],MINT)
		sparkle(p+Vector2(-10,-8),7)

func ring(pos: Vector2, radius: float, color: Color, width: float):
	var points := PackedVector2Array()
	for i in 41:
		points.append(game.project(pos+Vector2.from_angle(i*TAU/40)*radius))
	draw_polyline(points,color,width,true)

# Leave a gap for the explorer where a line crosses the sprite.
func lane(start: Vector2, end: Vector2, progress: float):
	var hero: Vector2 = game.project(game.run.pos,0.8)
	var near := Geometry2D.get_closest_point_to_segment(hero,start,end)
	var dir := start.direction_to(end)
	var sections := [start,end]
	if near.distance_to(hero)<30:
		sections = []
		if start.distance_to(near)>29:
			sections.append_array([start,near-dir*29])
		if near.distance_to(end)>22:
			sections.append_array([near+dir*29,end])
	for i in range(0,sections.size(),2):
		var a: Vector2 = sections[i]
		var b: Vector2 = sections[i+1]
		draw_line(a,b,INK,7)
		draw_line(a,b,RED,4)
		var fill := Geometry2D.get_closest_point_to_segment(start.lerp(end,progress),a,b)
		draw_line(a,fill,PAPER,2)

func danger(foe: Enemy):
	var center: Vector2 = game.project(foe.pos)
	var progress := 1.0-foe.timer/foe.warning
	if foe.kind == Enemy.CRAB or (foe.kind == Enemy.KING and foe.slam):
		var radius: float = Enemy.REACH[foe.kind]
		ring(foe.pos,radius,INK,9)
		ring(foe.pos,radius,RED,6)
		ring(foe.pos,radius*progress,PAPER,3)
	else:
		var width := Enemy.CHARGE_RADIUS if foe.kind!=Enemy.SQUID else Run.SQUID_HIT_RADIUS
		var distance := Enemy.CHARGE_DISTANCE if foe.kind!=Enemy.SQUID else 7.75
		for side in [-1,1]:
			var start: Vector2 = game.project(foe.pos+foe.aim.orthogonal()*side*width)
			var end: Vector2 = start + game.project(foe.pos+foe.aim*distance)-center
			lane(start,end,progress)
		if foe.kind != Enemy.SQUID:
			for i in 4:
				var p: Vector2 = game.project(foe.pos+foe.aim*(1.9*i+1.4+progress))
				if p.distance_to(game.project(game.run.pos,0.8)) < 40:
					continue
				var dir := center.direction_to(p)
				var side := dir.orthogonal()*12
				var shape := PackedVector2Array([p-side-dir*10,p,p+side-dir*10])
				draw_polyline(shape,INK,9)
				draw_polyline(shape,RED,5)

func sweep(run: Run):
	var t := 1-run.swing/Run.SWING
	var edge := PackedVector2Array()
	var inner := PackedVector2Array()
	for i in 24:
		var dir := run.slash.rotated(-1.85+3.7*(t*0.52+i*0.48/23))
		edge.append(game.project(run.pos+dir*2.08,0.65))
		inner.append(game.project(run.pos+dir*1.72,0.65))
	draw_polyline(edge,INK,10,true)
	draw_polyline(edge,GOLD,7,true)
	draw_polyline(edge,PAPER,3,true)
	draw_polyline(inner,GOLD,3,true)
	sparkle(edge[-1],10)

func magic_bolt(shot, p: Vector2):
	var travel: float = Run.BOLT_RANGE-shot.life*Run.BOLT_SPEED
	var tail: Vector2 = game.project(shot.pos-shot.velocity.normalized()*minf(1.05,travel),0.9)
	var dir := tail.direction_to(p)
	var side := dir.orthogonal()
	draw_line(tail,p,Color("5842bb"),11)
	draw_line(tail,p,MINT,5)
	for sign in [-1,1]:
		var mote: Vector2 = p.lerp(tail,0.72)+side*sign*8
		draw_line(mote,mote-dir*5,MINT,3)
	draw_circle(p,16,Color("62eff44e"))
	draw_circle(p,10,Color("403185"))
	draw_circle(p,8,MINT)
	poly(p,[-11,0,-3,-3,0,-11,3,-3,11,0,3,3,0,11,-3,3],Color.WHITE)

func splash(run: Run):
	var t := 1-run.blast_time/Run.BLAST_TIME
	var radius := Run.SPLASH*(1-(1-t)*(1-t))
	ring(run.blast,radius,Color("49368d"),7-5*t)
	ring(run.blast,radius,MINT,4-3*t)
	for i in 8:
		var ray := Vector2.from_angle(i*PI/4)
		var p: Vector2 = game.project(run.blast+ray*radius,0.65*sin(t*PI))
		var size := 6*sin(t*PI)
		if size>1:
			poly(p,[-size,0,0,-size*1.6,size,0,0,size*1.6],PAPER if i%2 else MINT)

func world():
	var run: Run = game.run
	var time: float = game.clock
	var lid: Vector2 = game.project(Run.CHEST,1.0)
	var ready := run.can_open_chest()
	if run.stage == Run.BOSS and not ready:
		lid.x += 43
		if lid.y>=60 or run.enemies.is_empty():
			lid.y = maxf(lid.y,84)
			lock(lid-Vector2(0,4+sin(time*3)*3),run.enemies.is_empty())
	var hero: Vector2 = game.project(run.pos,0.8)
	var field_min := Vector2(22,82)
	var field_max := Vector2(618,390)
	if run.stage < Run.BOSS and run.enemies.is_empty():
		var way := run.gate()
		if run.pos.y < way.y+2.5:
			way.y -= 4
		var goal: Vector2 = game.project(way)
		var heading := hero.direction_to(goal)
		var pointer := hero+heading*71
		arrow(pointer+Vector2(0,3),heading,INK)
		arrow(pointer,heading,GOLD)
		if pointer.distance_to(goal)>38 and goal==goal.clamp(field_min,field_max):
			arrow(goal+Vector2(0,3),Vector2.UP,INK)
			arrow(goal,Vector2.UP,GOLD)
	if run.stage == Run.BOSS and run.enemies.is_empty():
		if run.celebration>0:
			var t := 1-run.celebration/1.25
			var key: Vector2 = game.project(run.burst,0.8).lerp(lid,t)-Vector2(0,60*sin(t*PI))
			for color in [INK,GOLD]:
				var w := 10 if color==INK else 6
				draw_arc(key-Vector2(14,0),9,0,TAU,24,color,w,true)
				draw_line(key-Vector2(5,0),key+Vector2(22,0),color,w)
				for x in [10,19]:
					draw_line(key+Vector2(x,0),key+Vector2(x,10),color,w)
		if ready:
			panel(lid.x-34,lid.y-74,68,46)
			buttons(lid-Vector2(7,51))
		else:
			sparkle(lid+Vector2(25,6),9)
			sparkle(lid+Vector2(-25,7),8)
			var dir := hero.direction_to(game.project(Run.CHEST))
			arrow(hero+dir*64,dir,INK)
			arrow(hero+dir*61,dir,GOLD)
	if run.roll>0:
		for i in 3:
			var p: Vector2 = game.project(run.pos-run.facing*(0.6+i*0.39),0.45)
			var tail: Vector2 = game.project(run.pos-run.facing*(1.1+i*0.39),0.45)
			draw_line(tail,p,MINT,8-i*2)
	for shot in run.shots:
		if shot.magic:
			magic_bolt(shot,game.project(shot.pos,0.9))
			continue
		var p: Vector2 = game.project(shot.pos,0.67)
		var dir := p.direction_to(game.project(shot.pos+shot.velocity,0.67))
		if shot.friendly:
			bolt(p,dir,GOLD)
		else:
			draw_line(p-dir*21,p,DANGER,10)
			draw_circle(p,13,INK)
			draw_circle(p,10,DANGER)
			draw_circle(p,5,PAPER)
	if run.blast_time>0:
		splash(run)
	for foe in run.enemies:
		var p: Vector2 = game.project(foe.pos,[1.55,2.0,3.54,2.2][foe.kind])
		var body: Vector2 = game.project(foe.pos,0.8)
		var edge := body.clamp(field_min,field_max)
		if foe.mode == Enemy.WINDUP:
			danger(foe)
			var alert := p-Vector2(0,21)
			if alert.y < 76 or (run.stage==Run.BOSS and alert.distance_to(lid)<84) or alert.distance_to(hero)<51:
				alert = game.project(foe.pos,1.3)+Vector2(62 if p.x<540 else -62,0)
			alert = alert.clamp(field_min,field_max)
			poly(alert,[-15,12,0,-15,15,12],DANGER,true)
			label(alert+Vector2(-3,9),"!",19,PAPER)
		elif edge != body:
			var dir := hero.direction_to(body)
			arrow(edge+Vector2(0,3),dir,INK)
			arrow(edge,dir,RED)
		if foe.kind != Enemy.KING and p.y>=68 and p.distance_to(hero)>43 and edge==body:
			draw_rect(Rect2(p-Vector2(21,5),Vector2(42,10)),INK)
			draw_rect(Rect2(p-Vector2(18,2),Vector2(36.0*foe.hp/Enemy.HEALTH[foe.kind],4)),RED)
		if foe.block>0:
			var guard: Vector2 = game.project(foe.pos,1.0)+body.direction_to(hero)*26
			poly(guard,[-13,-11,13,-11,11,5,0,15,-11,5],PAPER,true)
			poly(guard,[0,-7,9,-7,8,3,0,11],Color("72c8f7"))
		if foe.flash > 0:
			var hit: Vector2 = game.project(foe.pos,0.86)
			sparkle(hit,foe.flash*103)
			for i in 5:
				var ray := Vector2.from_angle(i*TAU/5+0.3)
				var spark: Vector2 = hit+ray*(35-foe.flash*120)
				draw_line(spark,spark+ray*foe.flash*82,GOLD,4)
	if run.swing>0:
		sweep(run)
	if run.burst_time > 0:
		var origin: Vector2 = game.project(run.burst,0.8)
		for i in 8:
			sparkle(origin+Vector2.from_angle(i*PI/4)*(58-run.burst_time*115),run.burst_time*26)
	if run.hurt_time>0 and int(run.hurt_time*10)%2==0:
		ring(run.pos,0.8,PAPER,4)
	if run.hurt_time>0.83:
		draw_rect(Rect2(0,0,640,480),RED,false,12)

func play():
	var run: Run = game.run
	panel(12,12,174,48)
	for i in Run.HEARTS:
		heart(Vector2(37+31*i,36),i<run.hp)
	panel(518,12,110,48)
	for x in [536,545]:
		draw_line(Vector2(x,26),Vector2(x,46),GOLD,5)
	label(Vector2(562,43),"Start")
	panel(201,12,238,48)
	if run.stage == Run.BOSS and not run.enemies.is_empty():
		var king: Enemy = run.enemies[0]
		if king.guarded():
			poly(Vector2(227,35),[-12,-11,12,-11,10,5,0,14,-10,5],PAPER)
			label(Vector2(248,42),"Guard",16)
		else:
			sparkle(Vector2(227,35),16)
			label(Vector2(248,42),"Strike!",16,GOLD)
		draw_rect(Rect2(307,29,116,12),SEA)
		draw_rect(Rect2(307,29,116.0*king.hp/Enemy.HEALTH[2],12),RED)
	else:
		label(Vector2(220,43),str(run.stage+1)+"/7",18,GOLD)
		label(Vector2(264,43),Run.PLACES[run.stage],18)
	panel(55,412,530,58)
	var pad := Vector2(90,441)
	for v in [Vector2.LEFT,Vector2.UP,Vector2.RIGHT,Vector2.DOWN]:
		draw_line(pad,pad+v*16,PAPER,11)
	draw_circle(pad,5,SEA)
	label(Vector2(115,447),"Move",17)
	buttons(Vector2(211,441))
	if run.stage == Run.BOSS and run.enemies.is_empty():
		box_icon(Vector2(271,441))
		label(Vector2(300,447),"Open",17)
	else:
		weapon(Vector2(271,441),run.role)
		label(Vector2(300,447),Run.ATTACKS[run.role],17)
	buttons(Vector2(407,436),"B")
	for i in 2:
		var p := Vector2(448+12*i,439)
		draw_polyline(PackedVector2Array([p-Vector2(6,9),p+Vector2(4,0),p+Vector2(-6,9)]),MINT if run.cooldown==0 else SEA,5)
	draw_line(Vector2(440,457),Vector2(470-30*run.cooldown/Run.COOLDOWN,457),MINT,4)
	label(Vector2(484,447),"Dodge",17)

func classes():
	draw_rect(Rect2(0,0,640,480),Color("0c151dc9"))
	label(Vector2(225,91),"Cairn Key",39,GOLD)
	box_icon(Vector2(450,77))
	label(Vector2(240,130),"Choose a hero",22)
	for i in 3:
		var x := 140+i*180
		var selected: bool = game.run.role == i
		panel(x-79,159,158,168,SEA if selected else INK)
		if selected:
			draw_rect(Rect2(x-79,159,158,168),GOLD,false,4)
			poly(Vector2(x,171),[-10,-6,10,-6,0,4],GOLD)
		draw_set_transform(Vector2(x,214),0,Vector2.ONE*1.65)
		weapon(Vector2.ZERO,i)
		draw_set_transform(Vector2.ZERO)
		draw_string(ThemeDB.fallback_font,Vector2(x-78,274),Run.NAMES[i],HORIZONTAL_ALIGNMENT_CENTER,156,22,PAPER)
		draw_string(ThemeDB.fallback_font,Vector2(x-78,305),["Sword","Fast bow","Splash"][i],HORIZONTAL_ALIGNMENT_CENTER,156,18,MINT)
	arrow(Vector2(32,242),Vector2.LEFT,GOLD)
	arrow(Vector2(608,242),Vector2.RIGHT,GOLD)
	panel(141,356,358,63)
	arrow(Vector2(172,388),Vector2.LEFT,PAPER)
	arrow(Vector2(201,388),Vector2.RIGHT,PAPER)
	label(Vector2(227,395),"Choose")
	buttons(Vector2(351,388))
	label(Vector2(398,395),"Start")

func menu():
	draw_rect(Rect2(0,0,640,480),Color("0a163575"))
	panel(166,84,308,302)
	label(Vector2(251,136),"Cairn Key",30,GOLD)
	for i in 2:
		var y := 189+i*69
		var selected: bool = game.choice == i
		panel(188,y-29,264,58,SEA if selected else INK)
		if selected:
			arrow(Vector2(210,y),Vector2.RIGHT,GOLD)
		var p := Vector2(250,y)
		if i == 0:
			poly(p,[-8,-14,14,0,-8,14],MINT)
		else:
			draw_rect(Rect2(p-Vector2(13,16),Vector2(21,32)),PAPER,3)
			arrow(p+Vector2(9,0),Vector2.RIGHT,RED)
		label(Vector2(284,y+7),["Resume","Exit"][i],21)
	buttons(Vector2(219,334))
	label(Vector2(259,341),"OK",17)
	buttons(Vector2(336,329),"B")
	label(Vector2(371,341),"Back",17)

func result(won: bool):
	panel(192,300,256,164)
	label(Vector2(259,335),"Victory!" if won else "Try again",26,GOLD)
	if won:
		var center := Vector2(320,377)
		draw_arc(center-Vector2(33,8),17,0,TAU,32,GOLD,9,true)
		draw_line(center-Vector2(17,8),center+Vector2(45,-8),GOLD,10)
		for x in [25,41]:
			draw_line(center+Vector2(x,-8),center+Vector2(x,8),GOLD,9)
		for i in 12:
			sparkle(Vector2(320,382)+Vector2.from_angle(i*TAU/12)*Vector2(157,84),7+3*sin(game.clock*5+i))
	else:
		for i in Run.HEARTS:
			heart(Vector2(252+34*i,372),true)
	if game.result_delay <= 0:
		buttons(Vector2(244,424))
		replay(Vector2(301,424))
		label(Vector2(328,431),"Again" if won else "Retry")

func _draw():
	if game.paused:
		menu()
	elif game.choosing:
		classes()
	elif game.run.won or game.run.hp==0:
		result(game.run.won)
	else:
		world()
		play()
