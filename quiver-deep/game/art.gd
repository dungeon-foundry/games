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
	var img := Image.create(rows[0].length(), rows.size(), false, Image.FORMAT_RGBA8)
	for y in rows.size():
		for x in rows[y].length():
			var c: String = rows[y][x]
			if PALETTE.has(c):
				img.set_pixel(x, y, Color(PALETTE[c]))
	return ImageTexture.create_from_image(img)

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
var chart: Texture2D
var flags: Array[Vector2] = []

# Bake the meadow, cliffs and ruined shrines once. Only the gameplay layer moves.
func bake(map: Dungeon):
	var size := Dungeon.SIZE * Dungeon.CELL
	var img := Image.create(size.x, size.y, false, Image.FORMAT_RGBA8)
	var rng := RandomNumberGenerator.new()
	rng.seed = map.rng.seed
	torches.clear()
	flags.clear()
	img.fill(Color("102539"))
	var heading := Vector2(map.exit - map.entrance).normalized()
	var phase := rng.randf_range(0, TAU)
	for y in Dungeon.SIZE.y:
		for x in Dungeon.SIZE.x:
			var tile := Vector2i(x, y)
			var p := tile * Dungeon.CELL
			if map.open(tile):
				var v := Vector2(tile - map.entrance)
				var u := v.dot(heading)
				var w := v.cross(heading)
				var road := minf(absf(w - sin(u * 0.26) * 2.4), absf(u - 15 - sin(w * 0.23 + phase) * 4))
				meadow(img, p, rng, road, sin(x * 0.34 + phase) + sin(y * 0.5 + x * 0.13))
			else:
				sea(img, p, rng, map, tile)
	# Paint grass lips and shadows after the ground so they cross tile seams.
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
	var mini := Image.create(size.x / 32, size.y / 32, false, Image.FORMAT_RGBA8)
	for y in mini.get_height():
		for x in mini.get_width():
			if map.open(Vector2i(x * 2, y * 2)):
				mini.set_pixel(x, y, Color("59887a"))
	chart = ImageTexture.create_from_image(mini)
	ground = ImageTexture.create_from_image(img)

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
					img.set_pixelv(p - out * j, Color("15374a"))
				else:
					img.set_pixelv(p + out * j, Color("28564a"))
			img.set_pixelv(p + out * offset, Color("69a96a"))
			img.set_pixelv(p + out * (offset - 1), Color("69a96a"))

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

func sea(img: Image, p: Vector2i, rng: RandomNumberGenerator, map: Dungeon, tile: Vector2i):
	var front := map.open(tile + Vector2i.UP)
	if front:
		stone(img, p, 16, 16, INK)
		for i in 4:
			var h := rng.randi_range(8, 13)
			var q := p + Vector2i(i * 4, 0)
			stone(img, q, 4, h, Color("38344b"))
			stone(img, q, 3, h - 3, Color("5b4b55"))
			stone(img, q, 4, rng.randi_range(2, 5), Color("25403b"))
			stone(img, q + Vector2i(0, 14), 4, 2, Color("205464"))
	else:
		var near := map.open(tile + Vector2i.DOWN) or map.open(tile + Vector2i.LEFT) or map.open(tile + Vector2i.RIGHT)
		for i in 3:
			var q := p + Vector2i(rng.randi_range(0, 8), rng.randi_range(0, 14))
			stone(img, q, rng.randi_range(2, 8), 1, Color("3b8388") if near else Color("17374d"))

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
		stone(img, q + Vector2i(0, -1), 9, 3, Color("51904e"))
		stone(img, q + Vector2i(6, 0), 2, 8, Color("367150"))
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
