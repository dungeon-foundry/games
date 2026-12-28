extends RefCounted

const Enemy = preload("res://trial.gd")
const CHEST := Vector2(0,-4.65)
const START := Vector2(-1.6,1.25)
const SWING := 0.31
const ROLL := 0.22
const COOLDOWN := 0.88
const HEARTS := 5
const SQUID_HIT_RADIUS := 0.55
var stage := 0
var pos := START
var facing := Vector2.RIGHT
var hp := HEARTS
var ammo := 3
var enemies := []
var shots := []
var awake := false
var hurt_time := 0.0
var roll := 0.0
var cooldown := 0.0
var swing := 0.0
var slash := Vector2.RIGHT
var reload := 0.0
var celebration := 0.0
var burst := Vector2.ZERO
var burst_time := 0.0

func _init(level := 0):
	stage = level
	match stage:
		0:
			enemies.append(Enemy.new(Enemy.CRAB,Vector2(0.45,1.25)))
		1:
			enemies.append(Enemy.new(Enemy.SQUID,Vector2(3.55,-1.7)))
			enemies.append(Enemy.new(Enemy.CRAB,Vector2(-3.8,-1.65)))
		2:
			enemies.append(Enemy.new(Enemy.KING,Vector2(2.6,-1.3)))
		4:
			pos = CHEST + Vector2(0,1.3)

func power() -> int:
	return 2 if stage >= 2 else 1

func can_open_chest() -> bool:
	return stage == 3 and pos.distance_to(CHEST) <= 1.95

func bound(p: Vector2, margin := 0.0) -> Vector2:
	var span := Vector2(6.45,5.25)-Vector2.ONE*margin
	var point := (p/span).limit_length()*span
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
	foe.hp -= damage
	foe.flash = 0.16
	if foe.hp <= 0:
		burst = foe.pos
		burst_time = 0.38
		enemies.erase(foe)

func strike():
	swing = SWING
	var target := nearest()
	slash = pos.direction_to(target.pos) if target else facing
	if not slash:
		slash = facing
	for foe in enemies.duplicate():
		if pos.distance_to(foe.pos) <= 1.85+Enemy.RADIUS[foe.kind] and slash.dot(pos.direction_to(foe.pos)) >= -0.25:
			hit(foe,power())
			ammo = mini(3,ammo+1)

func launch(origin: Vector2, aim: Vector2, friendly: bool):
	shots.append({"pos":origin,"velocity":aim*(13 if friendly else 4.7),"friendly":friendly})

func projectiles(dt: float):
	for i in range(shots.size()-1,-1,-1):
		var shot = shots[i]
		shot.pos += shot.velocity*dt
		if shot.pos.length() > 8:
			shots.remove_at(i)
		elif shot.friendly:
			for foe in enemies:
				if foe.pos.distance_to(shot.pos) <= Enemy.RADIUS[foe.kind]+0.12:
					hit(foe,1)
					shots.remove_at(i)
					break
		elif pos.distance_to(shot.pos) < SQUID_HIT_RADIUS:
			hurt()
			shots.remove_at(i)

func tick(dt: float, dir: Vector2, attack: bool, dodge: bool, shoot: bool):
	celebration = maxf(0,celebration-dt)
	burst_time = maxf(0,burst_time-dt)
	if stage == 4 or hp == 0:
		return
	if not awake and not (dir or attack or dodge or shoot):
		return
	awake = true
	# Small steps keep arrows and charges from skipping through targets.
	var steps := maxi(1,ceili(dt*60))
	for i in steps:
		step(dt/steps,dir,attack and i==0,dodge and i==0,shoot and i==0)
		if hp == 0 or (stage < 3 and enemies.is_empty()):
			return

func step(dt: float, dir: Vector2, attack: bool, dodge: bool, shoot: bool):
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
		# Keep both silhouettes visible at melee range. A roll can pass through.
		for foe in enemies:
			if foe.mode != Enemy.RUSH:
				var radius: float = Enemy.RADIUS[foe.kind]+0.62
				if pos.distance_to(foe.pos) < radius:
					var away: Vector2 = foe.pos.direction_to(pos)
					pos = bound(foe.pos+(away if away else facing)*radius)
		if attack and swing <= 0:
			strike()
		elif shoot and ammo > 0 and reload <= 0 and not enemies.is_empty():
			var aim := pos.direction_to(nearest().pos)
			launch(pos,aim if aim else facing,true)
			ammo -= 1
			reload = 0.2
	projectiles(dt)
	for foe in enemies:
		foe.step(self,dt)

func snapshot() -> Dictionary:
	return {"version":2, "stage":stage}

static func whole(value, low: int, high: int) -> bool:
	return (value is int or value is float) and value >= low and value <= high and value == int(value)

static func from_snapshot(data: Dictionary):
	if data.size() != 2 or not whole(data.get("version"),2,2) or not whole(data.get("stage"),0,4):
		return null
	return new(int(data.stage))
