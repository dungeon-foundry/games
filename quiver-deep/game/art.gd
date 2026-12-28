extends RefCounted

const Dungeon = preload("res://dungeon.gd")
const INK = Color("100f24")
const PALETTE = {
	"#":"100f24", "o":"33213f", "w":"fffbd8", "t":"a5ffce", "g":"22e2ad", "G":"069c93",
	"k":"185466", "b":"322e56", "a":"fdb047", "y":"ffe773", "r":"f34942", "R":"a5274f",
	"p":"ff7093", "P":"d8306b", "m":"851e57", "v":"a869ed", "V":"623d9d", "l":"dec6ff",
	"d":"776488", "s":"c2a591", "u":"563a55", "e":"ff8036"
}

static func sprite(rows: Array) -> Texture2D:
	return ImageTexture.create_from_image(pixels(rows, PALETTE))

static func pixels(rows: Array, palette: Dictionary) -> Image:
	var img := Image.create(rows[0].length(), rows.size(), false, Image.FORMAT_RGBA8)
	for y in rows.size():
		for x in rows[y].length():
			var c: String = rows[y][x]
			if palette.has(c):
				img.set_pixel(x, y, Color(palette[c]))
	return img

var menu_icons := [
	sprite([".t.......",".ttt.....",".ttttt...",".ttttttt.",".ttttt...",".ttt.....",".t......."]),
	sprite(["aaaaaa...","a....a...","a....a.w.","a..wwwwww","a....a.w.","a....a...","aaaaaa..."]),
]
var retry := sprite(["...tttt..",".tt....t.","tt......t","t.....ttt","t......t.","tt.......",".tt....t.","...tttt.."])

var hood := sprite([
	".....#######.....",
	"...##tggggtg#....",
	"..#ttgggggggg#...",
	".#ggggggGGGGgg#..",
	".#GGggGG####Gg#..",
	"..#GggG######G#..",
	"..#Ggg#ow#ow#G#..",
	"..#kGg#ow#ow#G#..",
	"...#kGG####GG#...",
	".##R#kyyaaaR#....",
	"#rrrR#rrrRRG##...",
	".#RR#kGggG#ay#...",
	"#r#.#GaaaaG##....",
	".#.#kGGggGGk#....",
	"...###b##b###....",
	"....#so##os#.....",
	"....###..###....."])
var slime := sprite([
	"....##.....##....",
	"...#wy#...#yw#...",
	"...#ay#####ya#...",
	"..#PpppppppppP#..",
	".#PpwwppppppppP#.",
	".#ppppppppppppP#.",
	"#ppp##ppppp##pPP#",
	"#pPPw##PPP##wPPP#",
	"#PPPww#PPP#wwPPm#",
	"#mPPPP#####PPPPm#",
	".#mPPPPPPPPPPmm#.",
	".#PmmmPPPPmmmPm#.",
	"..#############."])
var wolf := sprite([
	"....#.......#....",
	"...#l#.....#l#...",
	"...#lw#####wl#...",
	"...#lpdllldpl#...",
	"..#lldddllddll#..",
	".#ld##ddddd##dl#.",
	"#blday#ddd#yadlb#",
	".#ld###www###dl#.",
	"..#dlww###wwld#..",
	".#dlwww#r#wwwld#.",
	"#bdld#wwwww#dldb#",
	".##dld#www#dld##.",
	"...#bbd#w#dbb#...",
	"..#ll###d###ll#..",
	"..####.###.####.."])
var knight := sprite([
	"......######.....",
	".....#rraaRr#....",
	".....#RR###R#....",
	"...###aa###.#....",
	"..#wlllylld##....",
	".#wllddylddb#....",
	".#lldddydddb#....",
	".#b####a####b#...",
	".#bwrr#a#rrwb#...",
	".#dl###a###ld#...",
	"..#ldbdadbdb#....",
	".##bbddaddbb##...",
	"#lld#RrrrR#dll#..",
	"#ddb#bbybb#bdd#..",
	".##blddadldb##...",
	"..#ddbb#bbdd#....",
	".#llld#.#dlll#...",
	".######.######..."])
var archer := sprite([
	"....#####......##..",
	"..##wwwww##...#a#..",
	".#wwwwwwwww#..#ya#.",
	".#wwwwwwwww#..#wa#.",
	".#w###w###w#..#s#a#",
	".#s#r###r#s#..#s#a#",
	"..#ssw#wss#...#s#y#",
	"...#wwwww#....#s#y#",
	"..#G#w#w#G####wwwy#",
	".#wgGgggGgwwww#s#y#",
	".#s##w#w#######s#a#",
	"..##wwwww#....#s#a#",
	"...##w#w##....#wa#.",
	"...#s###s#....#ya#.",
	"..#ww#.#ww#....#a#.",
	"..####.####....##.."])
var summoner := sprite([
	".........#.........",
	"........#w#........",
	".......#lyl#.......",
	"....###vvvvv###....",
	"...#llvvvvvvvll#...",
	".##vVVVvvvVVVVvv##.",
	"#llvvvVVVVVvvvlllv#",
	".#####aaaaaaa#####.",
	"....#Vo#####oV#....",
	"....#V#gy#yg#V#....",
	".##.#v#######v#.##.",
	"#gt##lvVVaVVvl##tg#",
	"#kg#VlVvayaVvVv#gk#",
	".##VVvVVVaVVVvVV##.",
	"..##VvVvVaVvVvV##..",
	"...#lvVVVaVVVvl#...",
	"..#lVvv##y##vvVl#..",
	"..#####..#..#####.."])
var flame := sprite([
	"....y..",
	"...ya..",
	".a.ya..",
	".aayae.",
	"eaywyaa",
	"eaywyae",
	".eywye.",
	"..eya..",
	"#aaaaa#",
	".#usu#.",
	"..#u#..",
	"..###.."])
var heart := sprite([
	".###.###.",
	"#ppp#prr#",
	"#pwprrrr#",
	"#prrrrrR#",
	"#rrrrrRR#",
	".#rrrRR#.",
	"..#rRR#..",
	"...#R#...",
	"....#...."])
var portal := sprite([
	".........yy.........",
	"........ywwy........",
	".......ywaawy.......",
	"......#aywwya#......",
	"....##ssayyaes##....",
	"...#swss####ssws#...",
	"..#ss##gttttg##ss#..",
	".#ss#gtwwwwwwtg#ss#.",
	".#s#gtwggggggwtg#s#.",
	"#ss#twgGGGGGGgwt#ss#",
	"#dd#tggGkkkkGggt#dd#",
	"#aa#tgGkkttkkGgt#aa#",
	"#ss#tgGktwwtkGgt#ss#",
	"#sd#tgGtwwwwtGgt#ds#",
	"#sd#tgGwwwwwwGgt#ds#",
	"#sd#tgGGGwwGGGgt#ds#",
	"#dd#tgGGGwwGGGgt#dd#",
	"#aa#tgGGGwwGGGgt#aa#",
	"#ss#ggttttttttgg#ss#",
	"#ds#wwwwwwwwwwww#sd#",
	"##dssssssssssssssd##",
	".##################."])
var foes := [slime, wolf, knight, archer, summoner]
var banner := sprite([
	"aaaaaaaaaaa",
	".#PPPPPPR#.",
	".#PRRRRPR#.",
	".#RRRyRRR#.",
	".#RRyayRR#.",
	".#RyaRyaR#.",
	".#RRyayRR#.",
	".#RRRyRRR#.",
	".#RRRRRRR#.",
	".#mRRRRRm#.",
	"..#mRRRm#..",
	"...#mRm#...",
	"....#a#...."])
var torches: Array[Vector2] = []
var ground: Texture2D
var chart: ImageTexture
var charted := 0
var flags: Array[Vector2] = []

const MOSS = 0
const FROST = 1
const REGIONS = ["Mosswood", "Frost Keep", "Ember Rift"]
const WATER = [Color("102539"), Color("152240"), Color("7c2431")]
const RIM = [Color("69a96a"), Color("ace1ff"), Color("dc7451")]
const ROCK = [Color("28564a"), Color("426489"), Color("59394c")]
const FOAM = [Color("3b8388"), Color("66aeef"), Color("ffac4f")]
const GLINT = [Color("17374d"), Color("233c64"), Color("c44433")]
var region := MOSS
var crests := [
	sprite(["g..g...g..g","t..g...g..t","gtgg...ggtg","..gt...tg..","...ggggg...","..gygggyg..","...ggggg...","....gtg....",".....g....."]),
	sprite([".....w.....","....tlw....","t...ltl...t","lt.ltttl.tl","lltltwtltll",".llttvttll.",".vltttttlv.",".vvvvvvvvv.",".wwwwwwwww."]),
	sprite(["......a....",".....aa....","..e.aya..r.",".reaaya..e.",".eaywyyaae.",".aywwwyyye.",".eaywwyaer.","..eaayaer..","...reeer..."]),
]
var lock := sprite(["..aaaaa..",".aw...aa.",".aa...aa.","yyyyyyyyy","yaaa#aaay","yaa###aay","yaa###aay","yaaaaaaay","eeeeeeeee"])
var disk := sprite(["wwwwwwww.","w#www##ww","w#www##ww","w######ww","wwwwwwwww","ww#####ww","ww#####ww","ww#####ww","wwwwwwwww"])

# Shoreline silhouettes sit entirely over impassable cells, even in the arenas.
const GROVE = [
	"......hh.......","....hhllhh.....","..hhllllllh....",".hllldlldllh...",
	".hllddddddlhh..","hlldddbddddlhh.","hddddbbddbdddh.","bdhdbbbbdddldb.",
	".bddbbtbbdddb..","..bbbtttbbbb...",".....btbb......","....btttbb.....",
	"...bttttttb....","..bbtbbbbtbb..."]
const SPIRE = [
	".......h.......","......hhl......","......hll......",".....hhlld.....",
	".....hllld..h..","..h.hhlldd.hd..","..hlhlllddhld..","..hlllldddldd..",
	"..bhlllddbldd..","...hlllddbdd...","...bhlldddd....","....bhlldb.....",
	"...ddbbbbbdd...","..bbbbbbbbbbb.."]
const VENT = [
	"........l......","....l..........",".........h.....",".......hl......",
	"....d..hl.d....","...db.lhl.b....","...dbllhl.db...","..dbblhhldbbd..",
	"..dbblllldbbb..",".ddbbblldbbbbd.",".dbbdbldbbbdbb.",".dbbbblbbddbbb.",
	"dbbdbblldbbbbbb","bbbbbbblbbbbbbb"]
const SCENERY = [GROVE, SPIRE, VENT]
const SHADES = [
	{"h":"80b748", "l":"4b9147", "d":"28624b", "b":"15283a", "t":"815143"},
	{"h":"c4f6ff", "l":"75cdee", "d":"41669c", "b":"22264e"},
	{"h":"ffde74", "l":"f47c39", "d":"70394a", "b":"311f3b"},
]

var scenery: Image

func bake(map: Dungeon, stage: int):
	region = (stage - 1) / 3
	scenery = pixels(SCENERY[region], SHADES[region])
	var size := Dungeon.SIZE * Dungeon.CELL
	var img := Image.create(size.x, size.y, false, Image.FORMAT_RGBA8)
	var rng := RandomNumberGenerator.new()
	rng.seed = map.rng.seed
	torches.clear()
	flags.clear()
	img.fill(WATER[region])
	var heading := Vector2.from_angle(rng.randf_range(0, TAU))
	var phase := rng.randf_range(0, TAU)
	var arena := map.arena.has_area()
	for y in Dungeon.SIZE.y:
		for x in Dungeon.SIZE.x:
			var tile := Vector2i(x, y)
			var p := tile * Dungeon.CELL
			if not map.open(tile):
				sea(img, p, rng, map, tile)
				continue
			var v := Vector2(tile - map.entrance)
			var u := v.dot(heading)
			var w := v.cross(heading)
			var road := minf(absf(w - sin(u * 0.26) * 2.4), absf(u - 15 - sin(w * 0.23 + phase) * 4))
			if arena:
				road = absf(map.arena.get_center().distance_to(map.pixel(tile)) / 16 - 4.0) + 1.6
			var shade := sin(x * 0.34 + phase) + sin(y * 0.5 + x * 0.13)
			if region == MOSS:
				meadow(img, p, rng, road, shade)
			else:
				paving(img, p, rng, road, shade)
	# Paint lips after the ground so they cross tile seams.
	for y in Dungeon.SIZE.y:
		for x in Dungeon.SIZE.x:
			var tile := Vector2i(x, y)
			if map.open(tile):
				for d in Dungeon.DIRS:
					if not map.open(tile + d):
						shore(img, map, tile, d)
	for i in map.ruins.size():
		var p := Vector2i(map.pixel(map.ruins[i]))
		ruin(img, p, i % 3)
		torches.append(Vector2(p + Vector2i(12, 12)))
		if i % 3 == 0:
			flags.append(Vector2(p + Vector2i(-12, 3)))
	ground = ImageTexture.create_from_image(img)
	charted = 0

# Only paint observed cells. A known shore and an unknown neighbour can
# share a mini-map pixel, so never sample the underlying map here.
func update_chart(map: Dungeon):
	if charted == map.explored.size():
		return
	charted = map.explored.size()
	var img := Image.create(42, 34, false, Image.FORMAT_RGBA8)
	img.fill(INK)
	var size := Vector2i(2, 2) if map.arena.has_area() else Vector2i.ONE
	for tile in map.explored:
		var p := chart_pos(map, tile)
		if map.explored[tile]:
			img.fill_rect(Rect2i(p, size), Color("7e94ac"))
		elif img.get_pixelv(p).is_equal_approx(INK):
			img.fill_rect(Rect2i(p, size), Color("343659"))
	if chart:
		chart.update(img)
	else:
		chart = ImageTexture.create_from_image(img)

func chart_pos(map: Dungeon, tile: Vector2i) -> Vector2i:
	if map.arena.has_area():
		return (tile - Dungeon.SIZE / 2) * 2 + Vector2i(21, 17)
	return tile / 2

func stone(img: Image, p: Vector2i, w: int, h: int, color: Color):
	img.fill_rect(Rect2i(p, Vector2i(w, h)), color)

# Join the middle of each exposed tile edge to the next. Round both
# headlands and inlets, keeping the diagonal within the archer's footprint.
func shore(img: Image, map: Dungeon, tile: Vector2i, out: Vector2i):
	var tangent := Vector2i(-out.y, out.x)
	var edge := tile * 16 + Vector2i(8, 8) + out * 7
	edge += Vector2i(mini(0, out.x), mini(0, out.y))
	for side in [tangent, -tangent]:
		var start := edge + Vector2i(mini(0, side.x), mini(0, side.y))
		var turn := 0
		if not map.open(tile + side):
			turn = -1
		elif map.open(tile + side + out):
			turn = 1
		for i in 8:
			var p: Vector2i = start + side * i
			var offset := turn * i
			for j in absi(offset):
				if turn < 0:
					img.set_pixelv(p - out * j, WATER[region])
				else:
					img.set_pixelv(p + out * j, ROCK[region])
			img.set_pixelv(p + out * offset, RIM[region])
			img.set_pixelv(p + out * (offset - 1), RIM[region])

func meadow(img: Image, p: Vector2i, rng: RandomNumberGenerator, road: float, shade: float):
	var base := Color("20504b").lerp(Color("386448"), clampf(0.5 + shade * 0.32, 0, 1))
	var worn := clampf((2.8 - road) * 0.6, 0, 1)
	base = base.lerp(Color("76634c"), worn * 0.86)
	stone(img, p, 16, 16, base)
	for i in 8:
		var q := p + Vector2i(rng.randi_range(-2, 13), rng.randi_range(-1, 13))
		stone(img, q, rng.randi_range(2, 7), rng.randi_range(1, 4), base.lightened(0.045) if i % 2 else base.darkened(0.11))
	if worn > 0.65 and rng.randf() < 0.52:
		var q := p + Vector2i(rng.randi_range(1, 5), rng.randi_range(2, 10))
		stone(img, q, 10, 5, Color("494740"))
		stone(img, q, 10, 4, Color("898069"))
		stone(img, q + Vector2i(2, -1), 7, 1, Color("b1a585"))
		stone(img, q + Vector2i(8, 3), 2, 2, base)
	elif rng.randf() < (0.32 if worn < 0.35 else 0.05):
		var q := p + Vector2i(3, rng.randi_range(8, 14))
		var flowers := rng.randf() < 0.24
		stone(img, q, 10, 2, Color("163f3e"))
		for i in 5:
			var h := rng.randi_range(2, 6)
			var stem := q + Vector2i(i * 2, -h)
			stone(img, stem, 2, h + 1, Color("367249"))
			stone(img, stem + Vector2i(i / 2 - 1, 0), 2, 2, Color("70a857"))
			if flowers and i % 2 == 0:
				stone(img, stem + Vector2i(0, -1), 2, 2, Color("ffcd68") if shade > 0 else Color("c3a5ed"))

# Frost masonry and fractured basalt share a worn path to the gate.
func paving(img: Image, p: Vector2i, rng: RandomNumberGenerator, road: float, shade: float):
	var ice := region == FROST
	var base := Color("365480") if ice else Color("42314b")
	var path := Color("718faf") if ice else Color("854846")
	base = base.lerp(path, clampf((2.8 - road) * 0.45, 0, 0.84))
	base = base.lightened(maxf(0, shade * 0.04 + rng.randf_range(-0.02, 0.04)))
	stone(img, p, 16, 16, base.darkened(0.23))
	stone(img, p + Vector2i(0, 1), 15, 14, base)
	stone(img, p, 14, 1, base.lightened(0.09))
	if ice:
		var q := p + Vector2i(rng.randi_range(0, 7), rng.randi_range(1, 8))
		for i in rng.randi_range(2, 6):
			stone(img, q + Vector2i(-i, i), 8, 1, base.lightened(0.08))
		if rng.randf() < 0.16:
			stone(img, q + Vector2i(-2, 0), 5, 1, Color("94badb"))
			stone(img, q + Vector2i(0, -2), 1, 5, Color("b2d8e6"))
	else:
		var x := rng.randi_range(3, 10)
		var glowing := road > 2 and rng.randf() < 0.22
		for y in rng.randi_range(4, 12):
			x = clampi(x + rng.randi_range(-1, 1), 1, 13)
			var crack := p + Vector2i(x, y)
			stone(img, crack - Vector2i.RIGHT, 3, 1, base.darkened(0.38))
			if glowing:
				stone(img, crack, 1, 1, Color("dd7841") if y < 4 else Color("94403d"))
		for i in 3:
			var q := p + Vector2i(rng.randi_range(1, 11), rng.randi_range(2, 13))
			stone(img, q, 3, 2, base.darkened(0.13))
			stone(img, q, 2, 1, Color("ffa34f") if glowing and i == 0 else base.lightened(0.13))

func sea(img: Image, p: Vector2i, rng: RandomNumberGenerator, map: Dungeon, tile: Vector2i):
	var front := map.open(tile + Vector2i.UP)
	if front:
		stone(img, p, 16, 16, INK)
		for i in 4:
			var h := rng.randi_range(8, 13)
			var q := p + Vector2i(i * 4, 0)
			stone(img, q, 4, h, ROCK[region].darkened(0.36))
			stone(img, q, 3, h - 3, ROCK[region])
			stone(img, q, 4, rng.randi_range(2, 5), ROCK[region].darkened(0.19))
			stone(img, q + Vector2i(0, 14), 4, 2, GLINT[region])
	else:
		var near := map.open(tile + Vector2i.DOWN) or map.open(tile + Vector2i.LEFT) or map.open(tile + Vector2i.RIGHT)
		for i in 3:
			var q := p + Vector2i(rng.randi_range(0, 8), rng.randi_range(0, 14))
			stone(img, q, rng.randi_range(2, 8), 1, FOAM[region] if near else GLINT[region])

		if near and rng.randf() < 0.45:
			img.blit_rect_mask(scenery, scenery, Rect2i(Vector2i.ZERO, scenery.get_size()), p)

# The broken gate, sun altar and amethyst spire each have a different skyline.
func ruin(img: Image, p: Vector2i, kind: int):
	for step in 3:
		var q := p + Vector2i(-21 + step * 3, 5 - step * 4)
		stone(img, q, 42 - step * 6, 7, INK)
		stone(img, q + Vector2i(1, 0), 40 - step * 6, 5, Color("59516a"))
		stone(img, q + Vector2i(1, 0), 40 - step * 6, 2, Color("a39385"))
	if kind == 2:
		for y in range(-14, 15):
			var w := 9 - absi(y) / 2
			var q := p + Vector2i(0, y - 18)
			stone(img, q - Vector2i(w + 2, 0), w * 2 + 4, 1, INK)
			stone(img, q - Vector2i(w, 0), w * 2, 1, Color("7147bd"))
			stone(img, q - Vector2i(w, 0), w, 1, Color("c275fc"))
			stone(img, q - Vector2i(w, 0), 2, 1, Color("f5ccff"))
		return
	for side in [-1, 1]:
		var q := p + Vector2i(side * 11 - 5, -23 if kind == 0 else -14)
		var h := p.y - q.y
		stone(img, q - Vector2i.ONE, 12, h, INK)
		stone(img, q, 10, h - 2, Color("655773"))
		stone(img, q, 5, h - 2, Color("aca08b"))
		stone(img, q + Vector2i(-2, 0), 14, 4, Color("d2c19a"))
		stone(img, q + Vector2i(0, -1), 9, 3, RIM[region])
		stone(img, q + Vector2i(6, 0), 2, 8, ROCK[region])
	if kind == 0:
		stone(img, p + Vector2i(-19, -31), 38, 8, INK)
		stone(img, p + Vector2i(-18, -30), 36, 5, Color("8c7c78"))
		stone(img, p + Vector2i(-18, -30), 36, 2, Color("d5bd98"))
	else:
		for y in range(-9, 10):
			var w := roundi(sqrt(90 - y * y))
			var q := p + Vector2i(0, y - 20)
			stone(img, q - Vector2i(w + 2, 0), w * 2 + 4, 1, INK)
			stone(img, q - Vector2i(w, 0), w * 2, 1, Color("ffb747"))
			stone(img, q - Vector2i(w - 2, 0), w * 2 - 4, 1, Color("7a423f"))
		stone(img, p + Vector2i(-2, -25), 4, 10, Color("fff899"))
		stone(img, p + Vector2i(-5, -22), 10, 4, Color("fff899"))

const HUES = [Color("82ffed"), Color("fff477"), Color("daabff"), Color("ff7543")]
var crystal := sprite([
	".....#.....",
	"....#w#....",
	"...#wtw#...",
	"..#wtttl#..",
	".#wttttll#.",
	"#wttttlllv#",
	"#wwwwllllv#",
	".#tlllvvV#.",
	"..#llvvV#..",
	"...#lvV#...",
	"....#V#....",
	".....#....."])
var chest := sprite([
	"..#############.",
	".#yyyyyyyyyyyya#",
	"#yaReeaaaeeeRay#",
	"#yaRaaaaaaaaRay#",
	"#aa#########aaa#",
	"#yyyaaawyyaayyy#",
	"#RaRR#y#y#RRaRR#",
	"#yaee#yyy#eeaya#",
	"#yaRRR###RRRaya#",
	"#aaaaeeeeeeaaaa#",
	".##############."])
var star := sprite(["....y....","...yyy...","...yyy...","wwwwyyyyy",".yyyyyyy.","..yyyyy..","..yyaay..",".yya.ayy."])
var spark := sprite(["..w..","..y..","wyyyw","..y..","..w.."])
var check := sprite([".......tt","......ttt",".....ttt.","tt..ttt..","tttttt...","..ttt....","...t....."])
var power := sprite(["....yyyyy",".....yyyy",".....yyyy","....yy.yy","...yy...y","y.yy.....","yyy......","yy.......",".yy......"])
var speed := sprite(["tg..tg...","ttg.ttg..",".ttg.ttg.","..ttg.ttg",".ttg.ttg.","ttg.ttg..","tg..tg..."])
var effects := [
	sprite(["....t....",".g..t..g.","..t.t.t..","...www...","tttwwwttt","...www...","..t.t.t..",".g..t..g.","....t...."]),
	sprite([".a..a....",".a..a.y..",".a..a.yy.","wwwwwwwww",".a..a.yy.",".a..a.y..",".a..a...."]),
	sprite(["..lllll..",".ll...ll.","ll.....lv","ll.....lv","..l....lv",".ll...ll.","wllllll..",".ll......","..l......"]),
	sprite(["....a....","...aa....","...aya.a.",".a.aya.a.",".aayyyaaa","aayywyyya","aeywwwyea",".eeyyyee.","..eeeee.."]),
]
var dummy := sprite([
	".....sss.....","....saaas....","....a#a#a....",".....aaa.....",
	"sssssssssssss",".uuuaayyyuuu.","....aywya....","....aayaa....",
	".....usu.....",".....usu.....",".....usu.....","...sssssss..."])
# Draw one limb of each bow and reflect it across the grip.
var bows := [
	limbs(["..tt.........","...tg..t.....","....tttt.....","....gwttg....",".....ggttttt.","......gtwg...",".......gtt...", "........gtg..",".........aa.."]),
	limbs(["..y..........","..ay.........","...ay........","....ay.......",".....ay......","......ay.....",".......ay...y","........ayyy.",".........ee.."]),
	limbs(["....llll.....","...lv..ll....","...vl..lv....","....vvvl.....","......vll....",".......vll...",".......l.vl..","......l..vl..",".....l..aa..."]),
	limbs(["..r......a...","...ra...aa...","...ray.aya...","....ryayya...","....rayaar...","...r.raa...a.","...ar.rayyaa.","....raarayr..",".......aa...."]),
]

static func limbs(top: Array) -> Texture2D:
	var rows := []
	for i in top.size():
		var row: String = top[i]
		var x := 2 - i / 3
		if row[x] == ".":
			row[x] = "s"
		rows.append(row)
	var bottom := rows.duplicate()
	bottom.reverse()
	return sprite(rows + ["aaaaaaaaww..."] + bottom)
