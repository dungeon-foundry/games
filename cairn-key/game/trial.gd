extends RefCounted

# One actor per opponent. Lock the target before each attack so a side
# step always works, even if the player is out of dodge charges.
enum { CRAB, SQUID, KING, RAM }
enum { WALK, WINDUP, RUSH, REST }
const REACH = [1.65, 0.0, 3.2, 0.0]
const HEALTH = [6, 8, 48, 10]
const RADIUS = [0.52, 0.55, 0.92, 0.68]
const CHARGE_RADIUS := 1.24
const CHARGE_SPEED := 14
const CHARGE_DURATION := 0.6
const CHARGE_DISTANCE := CHARGE_SPEED * CHARGE_DURATION
var kind: int
var pos: Vector2
var hp: int
var mode := WALK
var timer := 0.0
var warning := 0.0
var flash := 0.0
var block := 0.0
var aim := Vector2.DOWN
var slam := false
var phase := 0.0

func _init(type: int, start: Vector2):
	kind = type
	pos = start
	hp = HEALTH[kind]
	timer = [0.0, 0.85, 1.15, 0.55][kind]

func guarded() -> bool:
	return kind == KING and mode != REST

func step(run, dt: float):
	phase += dt
	timer -= dt
	flash = maxf(0,flash-dt)
	block = maxf(0,block-dt)
	var distance := pos.distance_to(run.pos)
	match mode:
		WALK:
			# Approach before locking a lane. A distant King charges again
			# instead of wasting a slam where it can never connect.
			if kind == KING and slam and timer < -0.85 and distance > 2.6:
				slam = false
			var reach: float = 2.25 if kind == KING and slam else [1.25,5.6,6.8,6.1][kind]
			# Walk around a blocked charge lane. If still blocked at
			# melee range, telegraph a slam instead of hitting the wall.
			if kind == KING and not slam and distance>CHARGE_RADIUS and distance<=reach:
				var contact := pos.move_toward(run.pos,distance-CHARGE_RADIUS)
				var near := Geometry2D.get_closest_point_to_segment(run.CHEST,pos,contact)
				if not contact.is_equal_approx(run.bound(contact,0.55)) or not near.is_equal_approx(run.bound(near,0.55)):
					reach = RADIUS[KING]+run.HERO_RADIUS
					slam = distance<=reach
			# Close into view below the HUD before committing to a lane.
			if distance > reach or absf(pos.y-run.pos.y)>6.0:
				pos = run.bound(pos.move_toward(run.pos,dt*(3.25 if kind == KING else 2.1)),0.55)
				return
			if timer <= 0:
				mode = WINDUP
				aim = pos.direction_to(run.pos)
				if not aim:
					aim = Vector2.DOWN
				warning = [0.58,0.7,0.85,0.77][kind]
				timer = warning
		WINDUP:
			if timer > 0:
				return
			if kind == SQUID:
				run.launch(pos,aim,false)
			elif kind == RAM or (kind == KING and not slam):
				mode = RUSH
				timer = CHARGE_DURATION
				return
			elif distance <= REACH[kind]:
				run.hurt()
			mode = REST
			timer = 1.65 if kind == KING else 0.75
		RUSH:
			var next := pos + aim*dt*CHARGE_SPEED
			pos = run.bound(next,0.55)
			if pos.distance_to(run.pos) < CHARGE_RADIUS:
				run.hurt()
			if timer <= 0 or not pos.is_equal_approx(next):
				mode = REST
				timer = 1.65 if kind == KING else 1.1
		REST:
			if timer <= 0:
				mode = WALK
				slam = kind == KING and not slam
				timer = 0.5
