extends Node3D

# Use screen-aligned coordinates for combat and rotate the voxel grid below it.
const Run = preload("res://run.gd")
const STONE := Color("92938a")
const BRASS := Color("efad54")
var paint := StandardMaterial3D.new()
var batch := SurfaceTool.new()
var faces := 0
var rotating := false

func _ready():
	paint.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	paint.vertex_color_use_as_albedo = true
	paint.vertex_color_is_srgb = true
	begin()
	quad(Vector3(-135,-0.49,-135),Vector3.RIGHT*190,Vector3.BACK*190,Color("123646"))
	finish()
	# One static batch per court, culled as the camera crosses each bridge.
	for stage in Run.ROUTE.size():
		terrain(stage)

func begin():
	faces = 0
	batch.begin(Mesh.PRIMITIVE_TRIANGLES)
	batch.set_material(paint)

func finish(parent: Node3D = self) -> MeshInstance3D:
	var part := MeshInstance3D.new()
	part.mesh = batch.commit()
	parent.add_child(part)
	return part

# Static scenery only needs the top, +X and +Z.
func quad(p: Vector3, u: Vector3, v: Vector3, color: Color):
	batch.set_color(color)
	batch.add_vertex(p)
	batch.add_vertex(p+u)
	batch.add_vertex(p+u+v)
	batch.add_vertex(p+v)
	for i in [0,1,2,0,2,3]:
		batch.add_index(faces*4+i)
	faces += 1

func box(center: Vector3, size: Vector3, c: Color, right := true, front := true):
	var p := center - size*0.5
	var x := Vector3.RIGHT*size.x
	var y := Vector3.UP*size.y
	var z := Vector3.BACK*size.z
	quad(p+y, x, z, c)
	if right:
		quad(p+x, z, y, c.darkened(0.31))
	if front:
		quad(p+z, y, x, c.darkened(0.15))
	if rotating:
		quad(p,y,z,c.darkened(0.22))
		quad(p,x,y,c.darkened(0.16))
		quad(p,z,x,c.darkened(0.4))

func ground(screen: Vector2) -> Vector3:
	var p := screen.rotated(-PI/4)
	return Vector3(p.x,1,p.y)

func pillar(p: Vector3, n: int, lit := false):
	box(p+Vector3.UP*0.055,Vector3(1.58,0.04,1.58),Color("40474a"))
	box(p+Vector3.UP*0.15,Vector3(1.34,0.3,1.34),STONE.darkened(0.27))
	for i in n:
		box(p+Vector3(0,0.5+i*0.42,0),Vector3(1,0.405,1),STONE.darkened((i%3)*0.07))
	var cap := p+Vector3.UP*(0.4+n*0.42)
	box(cap,Vector3(1.15,0.20,1.15),STONE.lightened(0.12))
	box(cap+Vector3(0.32,0.08,-0.33),Vector3(0.52,0.14,0.52),Color("64704d"))
	if lit:
		box(cap+Vector3.DOWN*0.23,Vector3(1.04,0.13,1.04),BRASS)
		box(cap+Vector3.UP*0.24,Vector3(0.8,0.29,0.8),Color("553f34"))
		box(cap+Vector3.UP*0.51,Vector3(0.55,0.36,0.55),Color("ff782e"))
		box(cap+Vector3.UP*0.81,Vector3(0.31,0.53,0.31),Color("ffde82"))

func bridge(gate: Vector2):
	# Span both jagged shorelines with a single deck in combat coordinates.
	var across := ground(Vector2.RIGHT)-ground(Vector2.ZERO)
	var along := ground(Vector2.DOWN)-ground(Vector2.ZERO)
	var corner := ground(gate-Vector2(1.95,2.52))
	quad(corner+Vector3.UP*0.02,across*3.9,along*5.04,Color("422e2d"))
	quad(corner+along*5.04,Vector3.DOWN*0.54,across*3.9,Color("664337"))
	quad(corner+across*3.9,along*5.04,Vector3.DOWN*0.54,Color("563838"))
	for i in 12:
		var p := corner+along*i*0.42+Vector3.UP*0.04
		quad(p,across*3.9,along*0.38,Color("b8784e").darkened((i*7%5)*0.043))
		for side in [0.19,3.71]:
			var stud: Vector3 = p+across*side+along*0.18
			box(stud,Vector3(0.13,0.035,0.13),BRASS)
			if i%4==1:
				box(stud,Vector3(0.31,0.64,0.31),Color("61413a"))
				box(stud+Vector3.UP*0.31,Vector3(0.34,0.09,0.34),BRASS)

func terrain(stage: int):
	begin()
	var center: Vector2 = Run.ROUTE[stage]
	var stone := Color(["818681","686f60","778989","8e7c68","777576","677183","666a75"][stage])
	var offset := ground(center).round()
	for z in range(-13,14):
		for x in range(-13,14):
			var top := offset+Vector3(x,0,z)
			var p := Vector2(top.x,top.z).rotated(PI/4)-center
			var seed_value := posmod(x*31+z*13+x*z+stage,17)
			if absf(p.x)>7.8 or absf(p.y)>5.9:
				if absf(p.x)<9 and absf(p.y)<7:
					quad(top+Vector3(-0.5,-1.48,-0.5),Vector3.RIGHT,Vector3.BACK,Color("205465"))
				if seed_value in [3,8]:
					quad(top+Vector3.DOWN*1.46,Vector3(0.68,0,-0.68),Vector3(0.09,0,0.09),Color("45717a"))
				continue
			var road := absf(p.x)<1.9 or absf(p.y)<1.3
			var tile := stone.lightened(0.13) if road else stone
			if not road and seed_value<5:
				tile = tile.blend(Color("415f3f99"))
			box(top-Vector3.UP*0.77,Vector3(1,1.46,1),Color("3c4353"))
			if absf(p.x)>7 or absf(p.y)>5.1:
				box(top-Vector3.UP*0.53,Vector3(1.01,0.58,1.01),stone.darkened(0.24))
				box(top-Vector3.UP*1.35,Vector3(1.09,0.14,1.09),Color("386875"))
				if seed_value<6:
					box(top+Vector3(0.42,-0.54,0.44),Vector3(0.32,0.98,0.34),Color("316051"))
			box(top-Vector3.UP*0.11,Vector3(0.985,0.245,0.985),tile.darkened(seed_value*0.009))
			if seed_value<3:
				box(top+Vector3(0.19,0.025,0),Vector3(0.33,0.025,0.13),tile.darkened(0.26))
			if not road and absf(p.x)>4.4 and seed_value<4:
				box(top+Vector3(0.2,0.1,0.3),Vector3(0.16,0.26,0.11),Color("95b454"))
				box(top+Vector3(0,0.14,0.32),Vector3(0.12,0.36,0.12),Color("619247"))
				if seed_value==1:
					box(top+Vector3(0,0.36,0.32),Vector3(0.18,0.15,0.18),Color("ffc863"))
			if absf(p.x)>7.1 and seed_value<7:
				box(top+Vector3.UP*0.21,Vector3(0.91,0.42,0.89),STONE.darkened(0.15))
	if stage < Run.BOSS:
		bridge(center.lerp(Run.ROUTE[stage+1],0.5))
	# Stone inlays mark the shrine, keep and royal court.
	if stage in [2,4,6]:
		var radius := 2.0 if stage == 2 else 3.2
		for i in 32:
			var dir := Vector2.from_angle(TAU*i/32)
			var p := ground(center+dir*radius)
			box(p+Vector3.UP*0.025,Vector3(0.39,0.04,0.39),BRASS if i%4==0 else stone.darkened(0.36))
			if i%8==0:
				box(ground(center+dir*(radius-0.58))+Vector3.UP*0.03,Vector3(0.33,0.05,0.33),STONE)
	for side in [-1,1]:
		var north := ground(center+Vector2(side*6.45,-5.35))
		pillar(north,[2,3,5,4,6,8,7][stage],stage in [0,2,6])
		if stage in [1,2,4]:
			for i in 3:
				var tree := ground(center+Vector2(side*7.55,i*3-3.5))
				box(tree+Vector3.UP*0.6,Vector3(0.33,1.2,0.33),Color("523b32"))
				for k in 4:
					var width := 1.65-k*0.37
					box(tree+Vector3.UP*(1.1+k*0.52),Vector3(width,0.69,width),Color("244b43").lightened(k*0.06))
		if stage in [3,4,5,6]:
			for i in 4:
				pillar(ground(center+Vector2(side*7.55,-3.6+i*2.15)),[3,1,2,1][i],i==2)
			box(north+Vector3(0,1.58,0.56),Vector3(0.63,1.55,0.12),Color("933e32"))
			box(north+Vector3(0,1.58,0.64),Vector3(0.12,1.28,0.06),BRASS)
		if stage < Run.BOSS:
			var gate: Vector2 = center.lerp(Run.ROUTE[stage+1],0.5)
			pillar(ground(gate+Vector2(side*2.53,1.46)),2 if stage!=3 else 6,true)
		else:
			pillar(ground(center+Vector2(side*2.2,-5.65)),3,true)
	finish()

func explorer(role: int) -> MeshInstance3D:
	rotating = true
	begin()
	var cloak: Color = [Color("dc402b"),Color("0ba376"),Color("8853dd")][role]
	var trim: Color = [Color("c8d6dd"),Color("82db8b"),Color("b1a2fc")][role]
	var ink := Color("19212a")
	for side in [-1,1]:
		box(Vector3(side*0.17,0.44,0),Vector3(0.26,0.34,0.32),ink)
		box(Vector3(side*0.16,1.34,0.46),Vector3(0.105,0.14,0.055),Color("fff1bd"))
		box(Vector3(side*0.4,0.8,0.03),Vector3(0.2,0.56,0.35),cloak)
		box(Vector3(side*0.43,0.77,0.23),Vector3(0.21,0.23,0.41),trim.darkened(0.26))
		box(Vector3(side*0.4,1.02,0.03),Vector3(0.28,0.22,0.45),trim)
	box(Vector3(0,0.75,0),Vector3(0.6,0.78,0.45),cloak)
	box(Vector3(0,0.68,-0.26),Vector3(0.76,0.96,0.2),cloak.darkened(0.14))
	box(Vector3(0,0.32,-0.32),Vector3(0.82,0.11,0.16),BRASS)
	box(Vector3(0,0.85,-0.37),Vector3(0.12,0.41,0.06),trim)
	box(Vector3(0,0.91,-0.37),Vector3(0.32,0.12,0.06),trim)
	box(Vector3(0,0.64,0),Vector3(0.66,0.12,0.52),BRASS)
	box(Vector3(0,1.39,0),Vector3(0.63,0.56,0.6),trim)
	box(Vector3(0,1.35,0.33),Vector3(0.68,0.31,0.24),ink)
	box(Vector3(0,1.15,0),Vector3(0.76,0.15,0.72),cloak)
	if role == Run.WARRIOR:
		box(Vector3(0,1.74,-0.06),Vector3(0.17,0.34,0.75),cloak)
		box(Vector3(0,1.55,-0.45),Vector3(0.17,0.36,0.22),cloak.darkened(0.25))
		box(Vector3(0,1.38,0.48),Vector3(0.08,0.4,0.08),trim)
		box(Vector3(-0.57,0.83,0.28),Vector3(0.51,0.74,0.2),BRASS)
		box(Vector3(-0.57,0.83,0.4),Vector3(0.4,0.59,0.09),cloak)
		box(Vector3(-0.57,0.85,0.46),Vector3(0.21,0.21,0.08),trim)
	elif role == Run.ARCHER:
		box(Vector3(0,1.55,-0.13),Vector3(0.75,0.54,0.55),cloak)
		box(Vector3(-0.26,1.79,-0.23),Vector3(0.13,0.41,0.16),BRASS)
		box(Vector3(-0.26,1.97,-0.39),Vector3(0.13,0.22,0.29),Color("fff3bf"))
		box(Vector3(0,1.83,-0.22),Vector3(0.46,0.18,0.41),cloak)
		box(Vector3(0,1.6,0.27),Vector3(0.74,0.16,0.33),cloak)
		box(Vector3(-0.42,0.97,-0.4),Vector3(0.32,0.82,0.26),Color("703a2c"))
		for i in 3:
			box(Vector3(-0.56+0.13*i,1.55+0.09*i,-0.4),Vector3(0.09,0.42,0.1),Color("fff5d8"))
	else:
		box(Vector3(0,1.62,-0.08),Vector3(1.07,0.11,0.91),cloak)
		box(Vector3(0,1.72,-0.08),Vector3(0.68,0.13,0.63),BRASS)
		for i in 3:
			box(Vector3(-i*0.09,1.83+i*0.17,-0.08),Vector3(0.59-i*0.18,0.2,0.59-i*0.18),cloak)
		box(Vector3(-0.24,2.28,0),Vector3.ONE*0.16,BRASS)
	var hero := finish()
	for side in [-1,1]:
		begin()
		box(Vector3(side*0.17,0.18,0.06),Vector3(0.27,0.36,0.44),ink)
		box(Vector3(side*0.17,0.28,0.06),Vector3(0.29,0.09,0.46),trim)
		finish(hero)
	# Weapon vertices are relative to the grip.
	begin()
	box(Vector3.ZERO,Vector3(0.23,0.19,0.25),ink)
	if role == Run.WARRIOR:
		box(Vector3(0,0.14,0),Vector3(0.55,0.14,0.18),BRASS)
		box(Vector3(0,0.71,0),Vector3(0.2,1.04,0.18),Color("edfcff"))
		box(Vector3(-0.09,0.67,0),Vector3(0.08,0.93,0.16),Color("7ab6da"))
	elif role == Run.ARCHER:
		box(Vector3(0,0.15,0),Vector3(0.05,1.36,0.05),Color("fff5d8"))
		for i in range(-3,4):
			box(Vector3(0.29-i*i*0.032,0.15+i*0.21,0.29-i*i*0.032),Vector3(0.19,0.24,0.19),BRASS)
	else:
		box(Vector3(0,0.21,0),Vector3(0.12,1.73,0.12),BRASS)
		box(Vector3(0,1.01,0),Vector3(0.4,0.16,0.33),BRASS)
		box(Vector3(0,1.25,0),Vector3.ONE*0.34,Color("3bfbea"))
		box(Vector3(0,1.46,0),Vector3.ONE*0.18,Color("fff5d8"))
	finish(hero)
	rotating = false
	return hero

func shadow() -> MeshInstance3D:
	begin()
	quad(Vector3(-0.49,0,-0.44),Vector3.RIGHT*0.98,Vector3.BACK*0.88,Color("41494a"))
	quad(Vector3(-0.37,0.01,-0.34),Vector3.RIGHT*0.74,Vector3.BACK*0.68,Color("303437"))
	return finish()

func opponent(kind: int) -> MeshInstance3D:
	begin()
	var ink := Color("311e48")
	var red := Color("c94832")
	var purple := Color("88499f")
	var stone := Color("52678d")
	var moss := Color("436059")
	var gold := Color("e8ab47")
	if kind == 0:
		# Coral crab with two raised pincers.
		box(Vector3(0,0.46,0),Vector3(1.02,0.58,0.78),red)
		box(Vector3(0,0.68,0),Vector3(0.74,0.29,0.68),Color("ef8351"))
		for s in [-1,1]:
			for i in 3:
				box(Vector3(s*0.48,0.15,i*0.28-0.28),Vector3(0.37,0.25,0.16),Color("bc2851"))
			box(Vector3(s*0.7,0.55,0.25),Vector3(0.29,0.45,0.31),red)
			box(Vector3(s*0.79,0.82,0.25),Vector3(0.15,0.24,0.31),Color("ff9042"))
			box(Vector3(s*0.19,0.74,0.39),Vector3(0.21,0.33,0.17),ink)
			box(Vector3(s*0.19,0.81,0.48),Vector3(0.11,0.12,0.06),Color.WHITE)
	elif kind == 1:
		# Violet tide squid with a bell-shaped hat and tubular snout.
		box(Vector3(0,0.78,0),Vector3(0.97,0.84,0.84),purple)
		box(Vector3(0,1.25,0),Vector3(0.71,0.3,0.61),Color("c285dc"))
		box(Vector3(0,0.88,0.4),Vector3(0.92,0.34,0.16),ink)
		box(Vector3(0,0.56,0.53),Vector3(0.41,0.35,0.39),Color("ff91bc"))
		box(Vector3(0,0.56,0.74),Vector3(0.21,0.21,0.06),ink)
		for s in [-1,1]:
			box(Vector3(s*0.22,0.9,0.49),Vector3(0.12,0.2,0.05),Color.WHITE)
			box(Vector3(s*0.54,0.42,0.1),Vector3(0.28,0.32,0.43),purple)
			box(Vector3(s*0.31,0.23,0.16),Vector3(0.29,0.32,0.55),Color("693cc6"))
	elif kind == 3:
		box(Vector3(0,0.69,0),Vector3(1.13,0.84,0.99),stone)
		box(Vector3(0,0.84,0.52),Vector3(0.78,0.67,0.36),ink)
		for side in [-1,1]:
			box(Vector3(side*0.48,0.25,0),Vector3(0.32,0.5,0.63),ink)
			box(Vector3(side*0.58,1.19,0.24),Vector3(0.34,0.64,0.46),BRASS)
			box(Vector3(side*0.58,1.46,0.56),Vector3(0.25,0.21,0.66),Color("fff3dc"))
			box(Vector3(side*0.21,0.89,0.72),Vector3(0.22,0.1,0.06),Color("ff671a"))
	else:
		# The cairn king. Stacked stones, moss brows and a sun crown.
		box(Vector3(0,0.75,0),Vector3(1.36,0.91,1.03),stone)
		box(Vector3(0,1.52,0),Vector3(1.67,1.08,1.33),Color("7188aa"))
		box(Vector3(0,1.55,0.67),Vector3(1.41,0.59,0.15),ink)
		box(Vector3(0,1.98,0),Vector3(1.82,0.34,1.42),moss)
		box(Vector3(0,2.25,0.01),Vector3(1.36,0.32,1.07),gold)
		for i in range(-1,2):
			box(Vector3(i*0.54,2.51,0.39),Vector3(0.28,0.4 if i else 0.65,0.31),gold)
		box(Vector3(0,2.35,0.61),Vector3(0.26,0.28,0.16),red)
		for s in [-1,1]:
			box(Vector3(s*0.42,0.25,0.15),Vector3(0.57,0.5,0.83),ink)
			box(Vector3(s*1.08,0.82,0.25),Vector3(0.61,0.91,0.84),stone)
			box(Vector3(s*1.08,1.21,0.25),Vector3(0.68,0.28,0.9),moss)
			box(Vector3(s*1.08,0.85,0.25),Vector3(0.67,0.17,0.89),gold)
			box(Vector3(s*0.32,1.56,0.76),Vector3(0.2,0.29,0.06),Color("ffef73"))
			box(Vector3(s*0.24,1.15,0.7),Vector3(0.21,0.26,0.17),Color("fffae3"))
	var part := finish()
	part.rotation.y = 0.65
	return part

func chest(open: bool) -> MeshInstance3D:
	begin()
	var wood := Color("bd4633")
	var gold := Color("ffcd39")
	var dark := Color("502742")
	box(Vector3(0,0.12,0),Vector3(1.34,0.24,0.93),dark)
	box(Vector3(0,0.40,0),Vector3(1.29,0.49,0.87),wood)
	box(Vector3(0,0.66,0),Vector3(1.37,0.13,0.94),gold)
	if open:
		box(Vector3(0,0.98,-0.43),Vector3(1.3,0.61,0.16),wood)
		box(Vector3(0,0.78,0),Vector3(1.08,0.15,0.55),Color("fff98b"))
	else:
		box(Vector3(0,0.90,0),Vector3(1.32,0.35,0.88),wood.lightened(0.18))
		box(Vector3(0,1.10,0),Vector3(1.28,0.13,0.63),wood)
	for s in [-1,1]:
		box(Vector3(s*0.49,0.37,0),Vector3(0.14,0.59,0.91),gold)
		if not open:
			box(Vector3(s*0.49,0.93,0),Vector3(0.14,0.48,0.92),gold)
	box(Vector3(0,0.56,0.51),Vector3(0.34,0.36,0.11),gold)
	box(Vector3(0,0.56,0.58),Vector3(0.12,0.20,0.05),dark)
	var part := finish()
	part.rotation.y = PI/4
	return part
