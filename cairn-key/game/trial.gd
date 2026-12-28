extends RefCounted

# One actor per opponent. Lock the target before each attack so a side
# step always works, even if the player is out of dodge charges.
enum { CRAB, SQUID, KING }
enum { WALK, WINDUP, RUSH, REST }
const REACH = [1.65, 0.0, 2.85]
const HEALTH = [3, 5, 24]
const RADIUS = [0.52, 0.55, 0.92]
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
var aim := Vector2.DOWN
var slam := false
var phase := 0.0

func _init(type: int, start: Vector2):
	kind = type
	pos = start
	hp = HEALTH[kind]
	timer = [0.0, 0.85, 1.15][kind]

func step(run, dt: float):
	phase += dt
	timer -= dt
	flash = maxf(0,flash-dt)
	var distance := pos.distance_to(run.pos)
	match mode:
		WALK:
			if kind == CRAB or (kind == KING and slam):
				if distance > (1.18 if kind == CRAB else 2.0) and (kind == CRAB or timer > -1.0):
					pos = pos.move_toward(run.pos,dt*(1.9 if kind == CRAB else 2.65))
					return
			if timer <= 0:
				mode = WINDUP
				aim = pos.direction_to(run.pos)
				if not aim:
					aim = Vector2.DOWN
				warning = [0.52,0.65,0.85][kind]
				timer = warning
		WINDUP:
			if timer > 0:
				return
			if kind == SQUID:
				run.launch(pos,aim,false)
			elif kind == KING and not slam:
				mode = RUSH
				timer = CHARGE_DURATION
				return
			elif distance <= REACH[kind]:
				run.hurt()
			mode = REST
			timer = 1.15 if kind == KING else 0.75
		RUSH:
			var next := pos + aim*dt*CHARGE_SPEED
			pos = run.bound(next,0.55)
			if pos.distance_to(run.pos) < CHARGE_RADIUS:
				run.hurt()
			if timer <= 0 or not pos.is_equal_approx(next):
				mode = REST
				timer = 1.2
		REST:
			if timer <= 0:
				mode = WALK
				slam = not slam
				timer = 0.5
