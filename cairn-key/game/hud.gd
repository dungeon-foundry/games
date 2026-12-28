extends Node2D

const Run = preload("res://run.gd")
const INK := Color("16243e")
const SEA := Color("25516a")
const PAPER := Color("fff7da")
const GOLD := Color("ffd653")
const MINT := Color("58f7da")
const RED := Color("ff6953")
const SLOT := Vector2(38,36)
@onready var game = get_parent()

func panel(x, y, w, h, color := INK):
	var style := StyleBoxFlat.new()
	style.bg_color = color
	style.set_corner_radius_all(14)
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

func gem(p: Vector2, full := true):
	poly(p,[-13,-4,-7,-12,7,-12,13,-4,0,13],PAPER if full else Color("83abc0"),true)
	poly(p,[-10,-4,-6,-10,6,-10,10,-4,0,9],MINT if full else SEA)
	if full:
		poly(p,[-10,-4,10,-4,0,10],Color("00a5c1"))
		poly(p,[-5,-4,5,-4,0,10],MINT)
		poly(p,[-6,-4,0,-10,5,-4],Color.WHITE)

func sparkle(p: Vector2, size: float):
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

func buttons(p: Vector2, a := true):
	for v in [Vector2.LEFT, Vector2.UP, Vector2.RIGHT, Vector2.DOWN]:
		var q: Vector2 = p+v*15
		draw_circle(q,6,Color("658299"))
	var center := p + (Vector2.RIGHT if a else Vector2.DOWN)*15
	draw_circle(center,14,GOLD if a else MINT)
	label(center+Vector2(-7,7),"A" if a else "B",19,INK)

func spade(p: Vector2):
	draw_line(p+Vector2(-7,8),p+Vector2(9,-10),GOLD,5)
	draw_line(p+Vector2(4,-14),p+Vector2(14,-5),GOLD,5)
	poly(p,[-14,13,-14,4,-8,-3,2,7,-4,13],PAPER)
	poly(p,[-14,13,-3,3,2,7,-4,13],Color("8abdd0"))

func replay(p: Vector2):
	draw_arc(p,11,-PI*0.4,PI*1.24,28,MINT,5,true)
	poly(p,[-15,-9,-3,-12,-6,0],MINT)

func warning(p: Vector2):
	draw_rect(Rect2(p-Vector2(12,12),Vector2(24,24)),PAPER)
	draw_rect(Rect2(p-Vector2(7,12),Vector2(14,9)),INK)
	draw_rect(Rect2(p-Vector2(7,-3),Vector2(14,9)),INK)
	draw_line(p+Vector2(-15,15),p+Vector2(15,-15),INK,9)
	draw_line(p+Vector2(-15,15),p+Vector2(15,-15),RED,5)

func world():
	var run = game.run
	var time: float = game.clock
	var aim: Vector2 = game.camera.unproject_position(game.cursor.position)
	for i in Run.SPOTS.size():
		if run.found(i):
			continue
		var cell = Run.SPOTS[i]
		var point: Vector2 = game.camera.unproject_position(game.surface(cell))
		for s in [-1,1]:
			var v := Vector2(9,s*5)
			draw_line(point-v,point+v,Color("904027"),5)
		var star := point-Vector2(0,26+sin(time*4+i)*4)
		var feet: Vector2 = game.camera.unproject_position(game.hero.position)
		if absf(star.x-feet.x) < 33 and star.y > feet.y-78 and star.y < feet.y+18:
			star = point+Vector2(0,24+sin(time*4+i)*3)
		sparkle(star,12+sin(time*5+i)*2)
		sparkle(star+Vector2(14,-10),5)
	var lid: Vector2 = game.camera.unproject_position(game.chest.position+Vector3.UP*1.65)
	if not run.won:
		lock(lid-Vector2(0,5+sin(time*3)*3),run.gems==7)
		if run.gems == 7:
			sparkle(lid+Vector2(25,6),8)
			sparkle(lid+Vector2(-25,10),7)
		if game.cursor.visible:
			for s in [-1,1]:
				var side := aim+Vector2(37*s,0)
				poly(side,[-5*s,0,3*s,-6,3*s,6],GOLD,true)
	# Keep track of the explorer even when walking behind a tree.
	if not run.won:
		var top: Vector2 = game.camera.unproject_position(game.hero.position+Vector3.UP*1.97)
		poly(top,[-6,-6,6,-6,0,0],PAPER,true)
	if game.effect <= 0 or run.won:
		return
	var origin: Vector2 = game.action_pos
	if game.pickup:
		var t: float = 1.0-game.effect/0.7
		var dest := SLOT+Vector2(34*(run.count()-1),0)
		gem(origin.lerp(dest,t*t)-Vector2(0,72*sin(t*PI)))
	elif game.target == Run.CHEST:
		for i in 3:
			gem(lid+Vector2((i-1)*32,-38),i<run.count())
	else:
		var t: float = 1.0-game.effect/0.35
		for i in 6:
			var p := origin+Vector2.from_angle(i*TAU/6)*30*t-Vector2(0,sin(t*PI)*23)
			draw_circle(p,5*(1-t),Color("ad603f"))

func play():
	var run = game.run
	panel(12,12,166,48)
	for i in 3:
		gem(SLOT+Vector2(34*i,0),i<run.count())
	arrow(Vector2(130,36),Vector2.RIGHT,PAPER)
	box_icon(Vector2(156,36))
	panel(518,12,110,48)
	for x in [536,545]:
		draw_line(Vector2(x,26),Vector2(x,46),GOLD,5)
	label(Vector2(562,43),"Start")
	panel(193,410,254,60)
	var pad := Vector2(227,440)
	for v in [Vector2.LEFT,Vector2.UP,Vector2.RIGHT,Vector2.DOWN]:
		draw_line(pad,pad+v*17,PAPER,12)
	draw_circle(pad,5,SEA)
	label(Vector2(255,447),"Move",17)
	buttons(Vector2(334,440))
	if game.target == Run.CHEST:
		box_icon(Vector2(389,440))
		lock(Vector2(424,438),run.gems == 7)
	elif game.cursor.visible:
		spade(Vector2(389,440))
		arrow(Vector2(423,440),Vector2.UP if run.cuts.has(game.target) else Vector2.DOWN,MINT)
	else:
		spade(Vector2(389,440))
		draw_line(Vector2(375,454),Vector2(403,426),RED,5)

func menu():
	draw_rect(Rect2(0,0,640,480),Color("0a163575"))
	panel(166,60,308,360)
	if not game.quit_anyway:
		label(Vector2(251,106),"Cairn Key",30,GOLD)
	for i in 3:
		var y := 155+i*69
		var selected: bool = game.choice == i
		panel(188,y-29,264,58,SEA if selected else INK)
		if selected:
			arrow(Vector2(210,y),Vector2.RIGHT,GOLD)
		var p := Vector2(250,y)
		match i:
			0:
				poly(p,[-8,-14,14,0,-8,14],MINT)
			1:
				for x in 3:
					draw_line(p+Vector2(x*10-10,12),p+Vector2(x*10-10,3-x*9),MINT,6)
			2:
				draw_rect(Rect2(p-Vector2(13,16),Vector2(21,32)),PAPER,3)
				arrow(p+Vector2(9,0),Vector2.RIGHT,RED)
		label(Vector2(284,y+7),["Resume","Speed trial","Exit anyway" if game.quit_anyway else "Save & exit"][i],21)
	if game.quit_anyway:
		warning(Vector2(319,91))
	buttons(Vector2(219,371))
	label(Vector2(259,378),"OK",17)
	buttons(Vector2(336,366),false)
	label(Vector2(371,378),"Back",17)

func victory():
	var center := Vector2(320,335)
	panel(192,247,256,172)
	for i in 3:
		gem(center+Vector2((i-1)*40,-60))
	draw_arc(center-Vector2(33,8),17,0,TAU,32,GOLD,9,true)
	draw_line(center-Vector2(17,8),center+Vector2(45,-8),GOLD,10)
	for x in [25,41]:
		draw_line(center+Vector2(x,-8),center+Vector2(x,8),GOLD,9)
	for i in 12:
		var v := Vector2.from_angle(i*TAU/12)
		sparkle(center+v*Vector2(157,111),7+3*sin(game.clock*5+i))
	if game.effect <= 0:
		buttons(Vector2(244,386))
		replay(Vector2(301,386))
		label(Vector2(328,393),"Again")

func _draw():
	if not game.status.is_empty():
		var lines: PackedStringArray = game.status.strip_edges().split("\n")
		panel(12,12,365,24+lines.size()*26)
		for i in lines.size():
			label(Vector2(29,43+i*26),lines[i],18)
		buttons(Vector2(590,416),false)
	elif game.paused:
		menu()
	else:
		world()
		if game.run.won:
			victory()
		else:
			play()
	if game.unsaved:
		panel(580,70,48,48)
		warning(Vector2(604,94))
