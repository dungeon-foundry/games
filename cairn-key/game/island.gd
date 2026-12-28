extends Node3D

# Use screen-aligned coordinates for combat and rotate the voxel grid below it.
const TREES = [Vector2i(-7,1),Vector2i(-6,-2),Vector2i(-2,-6),Vector2i(1,-7),Vector2i(7,-2)]
const ROCKS = [Vector2i(-7,3),Vector2i(4,-6),Vector2i(-2,7),Vector2i(6,3)]
var heights := {}
var paint := StandardMaterial3D.new()
var batch := SurfaceTool.new()
var faces := 0

func _ready():
	paint.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	paint.vertex_color_use_as_albedo = true
	paint.vertex_color_is_srgb = true
	for z in range(-9,10):
		for x in range(-9,10):
			var p := Vector2i(x,z)
			var screen := Vector2(p).rotated(PI/4)
			var coast := (screen/Vector2(7.25,5.94)).length()
			if coast < 1 or p in TREES or p in ROCKS:
				heights[p] = 1
			elif coast < 1.14:
				heights[p] = 0
	scenery()

func height(p: Vector2i) -> int:
	return heights.get(p,-2)

func begin():
	faces = 0
	batch.begin(Mesh.PRIMITIVE_TRIANGLES)
	batch.set_material(paint)

func finish() -> MeshInstance3D:
	var part := MeshInstance3D.new()
	part.mesh = batch.commit()
	add_child(part)
	return part

# The fixed camera only sees the top, +X and +Z. One color per quad.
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

func terrain():
	for p in heights:
		var h := height(p)
		var r := height(p+Vector2i.RIGHT)
		var f := height(p+Vector2i.DOWN)
		var top := Vector3(p.x,h,p.y)
		var c := Color("f6ce83") if h == 0 else Color("8fd754")
		c = c.darkened(posmod(p.x*13+p.y*7,5)*0.018)
		# Grass lip, then exposed cliff down to the next column or sea.
		box(top-Vector3.UP*0.105, Vector3(1,0.21,1), c, r<h, f<h)
		if r < h:
			quad(top+Vector3(0.5,r-h,-0.5),Vector3.BACK,Vector3.UP*(h-r-0.21),Color("995044"))
		if f < h:
			quad(top+Vector3(-0.5,f-h,0.5),Vector3.UP*(h-f-0.21),Vector3.RIGHT,Color("d57d4f"))
		# Tiny daisies and beach shells share the terrain batch.
		if p not in ROCKS and p not in TREES and posmod(p.x*7+p.y*11,13) == 1:
			var center := top+Vector3(0.22,0.06,0.16)
			box(center, Vector3(0.21,0.12,0.21), Color("fff5d5"))
			box(center+Vector3.UP*0.08, Vector3(0.10,0.06,0.10), Color("ff9f35"))
			box(center-Vector3(0.32,0,0.12), Vector3(0.13,0.1,0.13), Color("fff5d5"))
		elif h == 1 and posmod(p.x*5+p.y*3,7) < 2:
			for i in 2:
				box(top+Vector3(i*0.2,0.055,i*0.1),Vector3(0.09,0.11+i*0.06,0.11),Color("66bc54"))

func scenery():
	begin()
	terrain()
	var rng := RandomNumberGenerator.new()
	rng.seed = 131
	quad(Vector3(-32,-0.49,-32),Vector3.RIGHT*64,Vector3.BACK*64,Color("168eae"))
	for z in range(-15,16):
		for x in range(-15,16):
			var p := Vector2i(x,z)
			var pos := Vector3(x, height(p), z)
			if p in TREES:
				box(pos+Vector3.UP*0.57,Vector3(0.38,1.14,0.38),Color("9d5340"))
				var leaf := Color("24ae70") if x%2 == 0 else Color("ff8846")
				box(pos+Vector3.UP*1.41,Vector3(1.48,1.05,1.38),leaf)
				box(pos+Vector3(-0.08,2.13,-0.06),Vector3(1.04,0.57,1.01),leaf.lightened(0.22))
				box(pos+Vector3(0.52,1.66,0.53),Vector3(0.64,0.66,0.63),leaf.lightened(0.08))
				for side in [-1,1]:
					box(pos+Vector3(side*0.39,1.9,0.66),Vector3.ONE*0.22,Color("ffe04a"))
			elif p in ROCKS:
				box(pos+Vector3(-0.12,0.35,-0.09),Vector3(0.79,0.7,0.72),Color("8995af"))
				box(pos+Vector3(0.32,0.16,0.29),Vector3(0.42,0.32,0.39),Color("b1bfd0"))
			elif not heights.has(p):
				var beach := false
				for d in [Vector2i.LEFT,Vector2i.RIGHT,Vector2i.UP,Vector2i.DOWN]:
					if heights.has(p+d):
						beach = true
						var edge := Vector3(x,-0.40,z)+Vector3(d.x,0,d.y)*0.46
						quad(edge-Vector3(0.5,0,0.5), Vector3.RIGHT,Vector3.BACK,Color("b6f9da"))
				if beach:
					quad(Vector3(x-0.5,-0.42,z-0.5),Vector3.RIGHT,Vector3.BACK,Color("48cec5"))
				if rng.randf() < 0.19:
					var here := Vector3(x,-0.38,z)
					quad(here,Vector3(0.34,0,-0.34),Vector3(0.07,0,0.07),Color("75dfdb"))
	finish()

func explorer() -> MeshInstance3D:
	begin()
	# Feet, coat, pack, scarf, hood, face, eyes, headlamp.
	for side in [-1,1]:
		box(Vector3(side*0.19,0.13,0.06),Vector3(0.28,0.26,0.46),Color("482e3e"))
		box(Vector3(side*0.37,0.54,0.03),Vector3(0.22,0.36,0.37),Color("ffb029"))
	box(Vector3(0,0.48,0),Vector3(0.58,0.54,0.48),Color("106080"))
	box(Vector3(0,0.59,-0.32),Vector3(0.72,0.64,0.32),Color("904537"))
	box(Vector3(0,0.79,0),Vector3(0.74,0.19,0.62),Color("ff4634"))
	box(Vector3(-0.22,0.61,0.32),Vector3(0.18,0.28,0.08),Color("ff4634"))
	box(Vector3(0,1.19,0),Vector3(0.93,0.78,0.82),Color("ffad16"))
	box(Vector3(0,1.16,0.41),Vector3(0.76,0.53,0.10),Color("262439"))
	for side in [-1,1]:
		box(Vector3(side*0.16,1.19,0.48),Vector3(0.10,0.21,0.06),Color("fffdd7"))
	box(Vector3(0,1.54,0.35),Vector3(0.34,0.29,0.34),Color("714038"))
	box(Vector3(0,1.54,0.52),Vector3(0.21,0.18,0.06),Color("fffed4"))
	var hero := finish()
	hero.rotation.y = 0.55
	return hero

func sword() -> MeshInstance3D:
	begin()
	# Sword with a gold crossguard and a bright bevel.
	box(Vector3(0.55,0.58,0.29),Vector3(0.11,0.46,0.12),Color("523457"))
	box(Vector3(0.55,0.74,0.29),Vector3(0.46,0.13,0.18),Color("ffbb1a"))
	box(Vector3(0.55,1.14,0.29),Vector3(0.19,0.72,0.13),Color("b1ecff"))
	box(Vector3(0.62,1.15,0.35),Vector3(0.07,0.76,0.06),Color("ffffff"))
	box(Vector3(0.55,1.55,0.29),Vector3(0.11,0.12,0.13),Color("ffffff"))
	return finish()

func shadow() -> MeshInstance3D:
	begin()
	quad(Vector3(-0.49,0,-0.44),Vector3.RIGHT*0.98,Vector3.BACK*0.88,Color("52934f"))
	quad(Vector3(-0.37,0.01,-0.34),Vector3.RIGHT*0.74,Vector3.BACK*0.68,Color("456e50"))
	return finish()

func opponent(kind: int) -> MeshInstance3D:
	begin()
	var ink := Color("311e48")
	var red := Color("ff4842")
	var purple := Color("a65aff")
	var stone := Color("52678d")
	var moss := Color("2ab08a")
	var gold := Color("ffbf23")
	if kind == 0:
		# Coral crab with two raised pincers.
		box(Vector3(0,0.46,0),Vector3(1.02,0.58,0.78),red)
		box(Vector3(0,0.68,0),Vector3(0.74,0.29,0.68),Color("ff7946"))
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
		box(Vector3(0,1.25,0),Vector3(0.71,0.3,0.61),Color("e88cff"))
		box(Vector3(0,0.88,0.4),Vector3(0.92,0.34,0.16),ink)
		box(Vector3(0,0.56,0.53),Vector3(0.41,0.35,0.39),Color("ff91bc"))
		box(Vector3(0,0.56,0.74),Vector3(0.21,0.21,0.06),ink)
		for s in [-1,1]:
			box(Vector3(s*0.22,0.9,0.49),Vector3(0.12,0.2,0.05),Color.WHITE)
			box(Vector3(s*0.54,0.42,0.1),Vector3(0.28,0.32,0.43),purple)
			box(Vector3(s*0.31,0.23,0.16),Vector3(0.29,0.32,0.55),Color("693cc6"))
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
