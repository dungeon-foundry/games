extends RefCounted

const Enemy = preload("res://trial.gd")
enum { WARRIOR, ARCHER, MAGE }
const NAMES = ["Warrior","Archer","Mage"]
const ATTACKS = ["Slash","Shoot","Blast"]
const PLACES = ["Breakwater","Pine Watch","Tide Shrine","Ram Gate","Old Keep","Twin Spires","King's Court"]
const ROUTE = [Vector2.ZERO,Vector2(4,-15),Vector2(-2,-30),Vector2(-6,-45),
	Vector2(0,-60),Vector2(4,-75),Vector2(0,-90)]
const BOSS := 6
const CHEST := Vector2(0,-94.5)
const SPAN := Vector2(6.7,5)
const SWING := 0.31
const ROLL := 0.22
const COOLDOWN := 0.88
const HEARTS := 5
const SQUID_HIT_RADIUS := 0.55
const SPLASH := 2.45
var stage := 0
var role := WARRIOR
var pos := Vector2.ZERO
var facing := Vector2.UP
var hp := HEARTS
var enemies := []
var shots := []
var awake := false
var won := false
var hurt_time := 0.0
var roll := 0.0
var cooldown := 0.0
var swing := 0.0
var slash := Vector2.RIGHT
var reload := 0.0
var blast := Vector2.ZERO
var celebration := 0.0
var burst := Vector2.ZERO
var burst_time := 0.0

func _init(hero := WARRIOR, level := 0):
	role = hero
	stage = level
	pos = ROUTE[stage]+Vector2(0,3.8)
	populate()

func populate():
	match stage:
		0:
			spawn(Enemy.CRAB,0,1.6)
		1:
			spawn(Enemy.CRAB,-3,1)
			spawn(Enemy.CRAB,3,-2)
		2:
			spawn(Enemy.SQUID,2,-2)
			spawn(Enemy.CRAB,-3,0)
		3:
			spawn(Enemy.RAM,0,-3)
			spawn(Enemy.CRAB,4,0)
		4:
			spawn(Enemy.CRAB,-3,-1)
			spawn(Enemy.CRAB,-1,-2)
			spawn(Enemy.SQUID,4,-2)
		5:
			spawn(Enemy.RAM,-4,-1)
			spawn(Enemy.SQUID,3,-3)
			spawn(Enemy.CRAB,3,0)
		BOSS:
			spawn(Enemy.KING,0,-1)

func spawn(kind: int, x: float, y: float):
	enemies.append(Enemy.new(kind,ROUTE[stage]+Vector2(x,y)))

func gate() -> Vector2:
	return ROUTE[stage].lerp(ROUTE[stage+1],0.5)

func can_open_chest() -> bool:
	return stage == BOSS and enemies.is_empty() and pos.distance_to(CHEST) <= 1.95

func bound(p: Vector2, margin := 0.0) -> Vector2:
	var span := SPAN-Vector2.ONE*margin
	var center: Vector2 = ROUTE[stage]
	if stage < BOSS and enemies.is_empty() and p.y < center.y-span.y:
		if absf(p.x-gate().x) <= 1.5 or pos.y < center.y-span.y:
			return Vector2(clampf(p.x,gate().x-1.5,gate().x+1.5),p.y)
	var point := p.clamp(center-span,center+span)
	if point.distance_to(CHEST) < 1.05:
		point.y = CHEST.y + sqrt(1.05*1.05-point.x*point.x)
	return point

func nearest() -> Enemy:
	var best: Enemy
	for foe in enemies:
		if not best or pos.distance_squared_to(foe.pos) < pos.distance_squared_to(best.pos):
			best = foe
	return best

func hurt():
	if hurt_time <= 0 and roll <= 0:
		hp -= 1
		hurt_time = 1.05

func hit(foe: Enemy, damage: int):
	if foe.guarded():
		return
	foe.hp -= damage
	foe.flash = 0.16
	if foe.hp <= 0:
		burst = foe.pos
		burst_time = 0.38
		enemies.erase(foe)
		if enemies.is_empty():
			celebration = 1.25
			hp = mini(HEARTS,hp+1)

func strike():
	var target := nearest()
	var distance := pos.distance_to(target.pos)
	if role == WARRIOR:
		swing = SWING
		slash = pos.direction_to(target.pos) if distance else facing
		for foe in enemies.duplicate():
			if pos.distance_to(foe.pos) <= 1.85+Enemy.RADIUS[foe.kind] and slash.dot(pos.direction_to(foe.pos)) >= -0.25:
				hit(foe,3)
	elif role == ARCHER and distance <= 6.5:
		launch(pos,pos.direction_to(target.pos),true)
		reload = 0.18
	elif role == MAGE and distance <= 4.8 and not target.guarded():
		blast = target.pos
		reload = 0.76
		for foe in enemies.duplicate():
			if blast.distance_to(foe.pos) <= SPLASH:
				hit(foe,4)

func launch(origin: Vector2, aim: Vector2, friendly: bool):
	shots.append({"pos":origin,"velocity":aim*(15 if friendly else 4.7),"friendly":friendly,
		"life":0.45 if friendly else 1.65})

func projectiles(dt: float):
	for i in range(shots.size()-1,-1,-1):
		var shot = shots[i]
		shot.pos += shot.velocity*dt
		shot.life -= dt
		if shot.life <= 0:
			shots.remove_at(i)
		elif shot.friendly:
			for foe in enemies:
				if foe.pos.distance_to(shot.pos) <= Enemy.RADIUS[foe.kind]+0.12:
					hit(foe,1)
					if enemies.is_empty():
						return
					shots.remove_at(i)
					break
		elif pos.distance_to(shot.pos) < SQUID_HIT_RADIUS:
			hurt()
			shots.remove_at(i)

func tick(dt: float, dir: Vector2, attack: bool, dodge: bool):
	celebration = maxf(0,celebration-dt)
	burst_time = maxf(0,burst_time-dt)
	if not awake and not (dir or attack or dodge):
		return
	awake = true
	var steps := maxi(1,ceili(dt*60))
	for i in steps:
		step(dt/steps,dir,attack and i==0,dodge and i==0)
		if hp == 0:
			return
		if enemies.is_empty():
			shots.clear()
			if stage < BOSS and pos.y <= ROUTE[stage+1].y+SPAN.y:
				stage += 1
				populate()
				pos.y = ROUTE[stage].y+SPAN.y
				return

func step(dt: float, dir: Vector2, attack: bool, dodge: bool):
	hurt_time = maxf(0,hurt_time-dt)
	roll = maxf(0,roll-dt)
	cooldown = maxf(0,cooldown-dt)
	swing = maxf(0,swing-dt)
	reload = maxf(0,reload-dt)
	if roll <= 0 and dir:
		facing = dir.normalized()
	if dodge and cooldown <= 0:
		roll = ROLL
		cooldown = COOLDOWN
	if roll > 0:
		pos = bound(pos+facing*12*dt)
	else:
		pos = bound(pos+dir*4.65*dt)
		for foe in enemies:
			if foe.mode != Enemy.RUSH:
				var radius: float = Enemy.RADIUS[foe.kind]+0.62
				if pos.distance_to(foe.pos) < radius:
					var away: Vector2 = foe.pos.direction_to(pos)
					pos = bound(foe.pos+(away if away else facing)*radius)
		if attack and swing <= 0 and reload <= 0 and not enemies.is_empty():
			strike()
	if not enemies.is_empty():
		projectiles(dt)
	for foe in enemies:
		foe.step(self,dt)
