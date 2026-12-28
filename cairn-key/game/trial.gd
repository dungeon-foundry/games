extends RefCounted

const WARM := 2000000
const SPAN := 12000000
const PERIOD := 500000
const HALF_PERIOD := PERIOD / 2
const EXPECTED_EDITS := SPAN / PERIOD
const TOTAL_SECONDS := (WARM + SPAN) / 1000000
const TARGETS := [Vector2i(3,1), Vector2i(0,3), Vector2i(-3,1),
	Vector2i(-3,-1), Vector2i(0,-3), Vector2i(3,-1)]

var editing: bool
var valid := true
var start := 0
var last := 0
var first_frame := 0
var events := 0
var frames := PackedInt64Array()
var edits := PackedInt64Array()
var edit_frames := PackedInt64Array()
var pending := false
var late := 0
var over16 := 0
var over33 := 0
var cut_stats := []
var second := -1

func _init(with_edits: bool):
	editing = with_edits

func render_stats():
	return [RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_OBJECTS_IN_FRAME),
		RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME),
		RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME)]

# Start-to-start intervals include the engine's draw of the previous update.
func step(game) -> bool:
	var now := Time.get_ticks_usec()
	if start == 0:
		start = now
	var elapsed := now-start
	if last > 0:
		var dt := now-last
		frames.append(dt)
		over16 += int(dt>16667)
		over33 += int(dt>33333)
		if pending:
			edit_frames.append(dt)
			pending = false
			if cut_stats.is_empty():
				cut_stats = render_stats()
		if elapsed >= WARM+SPAN:
			report(game)
			return true

	# Never catch up with a burst of edits after a pause.
	var deadline := PERIOD*events + HALF_PERIOD
	if elapsed >= deadline + HALF_PERIOD:
		valid = false
		game.island.reset()
		game.status = "Schedule missed    B Back"
		print("INVALID missed action ",events)
		return true
	if elapsed >= WARM:
		if last == 0:
			first_frame = Engine.get_frames_drawn()
		last = now
	# Both passes follow the same six-second orbit, including the lead-in.
	var angle := TAU*(elapsed-WARM)/6000000.0
	var orbit := Vector2.from_angle(angle)*1.65
	game.target = TARGETS[posmod(floori((elapsed-WARM)/1000000.0),TARGETS.size())]
	if elapsed >= deadline:
		events += 1
		if editing:
			var before := Time.get_ticks_usec()
			game.island.toggle(game.target)
			if last > 0:
				edits.append(Time.get_ticks_usec()-before)
				pending = true
				late = maxi(late,elapsed-deadline)
	game.place(orbit)
	var tick := floori(elapsed/1000000.0)
	if second != tick:
		second = tick
		var mode := "DIG" if editing else "WALK"
		var count := "Warm" if last == 0 else "%ds   %d fps" % [TOTAL_SECONDS-tick,Engine.get_frames_per_second()]
		game.status = "%s   %s   B Stop" % [mode,count]
	return false

func summary(times):
	var ordered = times.duplicate()
	ordered.sort()
	var n = ordered.size()
	var total := 0
	for t in times:
		total += t
	return [n,total/float(n),ordered[ceili(n*0.50)-1],ordered[ceili(n*0.95)-1],ordered[ceili(n*0.99)-1],ordered[-1]]

func report(game):
	var times = summary(frames)
	var fps = 1000000.0/times[1]
	var name := "DIG" if editing else "WALK"
	var stats = render_stats()
	var drawn := Engine.get_frames_drawn()-first_frame
	print(name," [count,mean,p50,p95,p99,max] us=",times," fps=",snappedf(fps,0.1),
		" drawn=",drawn," >16.67/33.33ms=",[over16,over33],
		" objects/primitives/calls=",stats," remaining_cuts=",game.island.cuts.size())
	valid = drawn == frames.size() and stats[2]>0 and game.island.cuts.is_empty()
	if editing:
		valid = valid and edits.size()==EXPECTED_EDITS and edit_frames.size()==EXPECTED_EDITS
	if not valid:
		game.status = "Invalid run    B Back"
		print("INVALID render or edit count")
		return
	game.results += "%s  %.1f fps   %.2f / %.2f ms\n" % [name,fps,times[3]*0.001,times[5]*0.001]
	if editing:
		var costs = summary(edits)
		var affected = summary(edit_frames)
		print("REBUILD us=",costs," edit_frames us=",affected," max_late_us=",late," first_cut=",cut_stats)
		print("rebuild_us=",edits," affected_us=",edit_frames)
		game.status = "P95 / PEAK     %d calls\n" % stats[2] + game.results + \
			"BUILD ×%d    %.2f / %.2f ms\n" % [edits.size(),costs[3]*0.001,costs[5]*0.001] + \
			"EDIT FRAME     %.2f / %.2f ms\nB Back" % [affected[3]*0.001,affected[5]*0.001]
