extends SceneTree

const Run = preload("res://run.gd")

func flood(map, radius: int) -> Dictionary:
	var queue := [map.entrance]
	var visited := {map.entrance: true}
	var reached := {}
	while queue:
		var p: Vector2i = queue.pop_back()
		if not map.open(p) or (radius and not map.clear_disk(p, radius)):
			continue
		reached[p] = true
		for dir in map.DIRS:
			var q: Vector2i = p + dir
			if not visited.has(q):
				queue.append(q)
				visited[q] = true
	return reached

# If each ruin is isolated by reachable land, the archer can circle it.
func loops(map, lane: Dictionary) -> bool:
	var seen := {}
	for center in map.ruins:
		if seen.has(center):
			return false
		var queue := [center]
		seen[center] = true
		while queue:
			var p: Vector2i = queue.pop_back()
			if p.x <= 0 or p.y <= 0 or p.x >= map.SIZE.x - 1 or p.y >= map.SIZE.y - 1:
				return false
			for i in 4:
				for step in [map.DIRS[i], map.DIRS[i] + map.DIRS[(i + 1) % 4]]:
					var q: Vector2i = p + step
					if not lane.has(q) and not seen.has(q):
						queue.append(q)
						seen[q] = true
	return true

func landmarks(run: Run, reachable: Dictionary) -> bool:
	var map := run.map
	if run.crystals.size() != run.crystal_goal or not map.discovered(run.crystals[0]):
		return false
	for p in run.crystals:
		if not reachable.has(Vector2i(p / map.CELL)) or run.crystals.count(p) != 1:
			return false
		if p in [run.hero, map.pixel(map.exit), map.chest] or run.enemies.any(func(e): return e.pos == p):
			return false
		if not run.boss and p != run.crystals[0] and map.discovered(p):
			return false
	return true

func connected(run) -> bool:
	var map = run.map
	var reached := flood(map, 0)
	if reached.size() != map.tiles.count(1):
		return false
	for e in run.enemies:
		if not reached.has(Vector2i(e.pos / map.CELL)) or not map.walkable(e.pos):
			return false
	var wide := flood(map, 2)
	if not wide.has(map.exit) or not wide.has(Vector2i(map.chest / map.CELL)):
		return false
	if map.ruins.size() < 2 or not loops(map, flood(map, 1)):
		printerr("loops ", map.ruins)
		return false
	if run.crystal_goal != ceili(sqrt(reached.size()) / 7.3) or not landmarks(run, wide):
		return false
	if not map.clear_disk(map.entrance, 11) or map.explored.has(map.exit):
		return false
	if run.enemies.size() < run.goal + 4:
		return false
	if run.stage != 1:
		return map.chest.distance_to(map.pixel(map.exit)) == 96
	return map.discovered(map.chest)

# Isolate traversal from combat. Use the real 10px footprint, movement
# substeps, discovery, pickup and chest entry along cardinal routes.
func walk_objectives(run: Run) -> bool:
	var map := run.map
	var grid := AStarGrid2D.new()
	grid.region = Rect2i(Vector2i.ZERO, map.SIZE)
	grid.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_NEVER
	grid.update()
	for y in map.SIZE.y:
		for x in map.SIZE.x:
			var tile := Vector2i(x, y)
			grid.set_point_solid(tile, not map.open(tile))
	for i in run.goal:
		run.enemies[i].hp = 0
	run.tick(0.01, Vector2.ZERO, false)
	run.enemies.clear()
	var goals := run.crystals.duplicate()
	if run.chest == Run.READY:
		goals.append(map.chest)
	if run.stage != 9:
		goals.append(map.pixel(map.exit))
	for goal in goals:
		var route := grid.get_id_path(Vector2i(run.hero / map.CELL), Vector2i(goal / map.CELL))
		if route.is_empty():
			return false
		for tile in route:
			var p := map.pixel(tile)
			for i in 8:
				if run.hero == p or run.won:
					break
				run.tick(0.02, run.hero.direction_to(p), false)
				if run.offers:
					run.equip(2)
				if not map.walkable(run.hero):
					return false
			if run.won:
				return run.stage == 9 and run.crystals.is_empty()
			if run.hero != p or not map.discovered(p):
				return false
		if goal in run.crystals or not map.explored.has(map.entrance):
			return false
	return run.exit_open and run.hero == map.pixel(map.exit)

func fog() -> bool:
	var run := Run.new(7)
	var map := run.map
	var start := run.hero
	var near := run.crystals[0]
	var far := run.crystals[1]
	if map.discovered(far) or map.explored.has(map.exit) or not map.discovered(near):
		return false
	map.explore(far)
	map.explore(map.pixel(map.exit))
	map.explore(start)
	if not map.discovered(far) or not map.explored.has(map.exit):
		return false
	# A wall reveals its own face but never the land or marker beyond it.
	map.explored.clear()
	map.tiles[map.entrance.y * map.SIZE.x + map.entrance.x + 1] = 0
	map.last_cell = Vector2i(-1, -1)
	map.explore(start)
	if map.explored.get(map.entrance + Vector2i.RIGHT, true) or map.discovered(start + Vector2.RIGHT * 32):
		return false
	run.hero = near
	run.tick(0.01, Vector2.ZERO, false)
	return near not in run.crystals and run.crystals.size() == run.crystal_goal - 1 and map.discovered(near)

func arenas() -> bool:
	var shapes := {}
	for stage in [3, 6, 9]:
		var run := Run.new(7, stage)
		var map := run.map
		var reached := flood(map, 0)
		shapes[reached.size()] = true
		if run.crystal_goal != 2 or not landmarks(run, reached):
			return false
		if reached.size() != map.tiles.count(1) or not reached.has(map.exit) or not reached.has(Vector2i(map.chest / map.CELL)):
			return false
		for tile in reached:
			run.hero = map.pixel(tile)
			if not map.walkable(run.hero) or run.target() != run.boss:
				return false
		if not walk_objectives(Run.new(7, stage)):
			return false
	return shapes.size() == 3

func _init():
	if not fog():
		printerr("Fog leaked, forgot terrain or kept a pickup")
		quit(1)
		return
	if not arenas():
		printerr("Disconnected, obstructed or identical arenas")
		quit(1)
		return
	var exits := {}
	var counts := {}
	var samples := 0
	var clear := 0
	var wide := 0
	var enemies := 0
	for n in 256:
		var run := Run.new(n, [1, 2, 4, 5, 7, 8][n % 6])
		counts[run.crystal_goal] = true
		if not connected(run) or (n < 24 and not walk_objectives(Run.new(n, run.stage))):
			printerr("Disconnected or narrow floor ", n)
			quit(1)
			return
		# Compare the same 112 px clear squares and 160 px rays across generators.
		var map := run.map
		for y in range(0, map.SIZE.y, 3):
			for x in range(0, map.SIZE.x, 3):
				var tile := Vector2i(x, y)
				if not map.open(tile):
					continue
				samples += 1
				var origin := map.pixel(tile)
				for ray in [Vector2(128, 96), Vector2(128, -96), Vector2(-128, 96), Vector2(-128, -96)]:
					clear += int(map.clear_ray(origin, origin + ray))
				var space := true
				for dy in range(-3, 4):
					for dx in range(-3, 4):
						if not map.open(tile + Vector2i(dx, dy)):
							space = false
							break
					if not space:
						break
				wide += int(space)
		exits[run.map.exit] = true
		enemies += run.enemies.size()
	if counts.size() < 2:
		printerr("Constant crystal count")
		quit(1)
		return
	print("Crystals ", counts.keys(), ", walked objectives on 24 islands and three arenas")
	print("Clear squares %.2f%%, clear diagonals %.2f%%" % [100.0 * wide / samples, 25.0 * clear / samples])
	print("256 connected floors, ", exits.size(), " distinct exits, ", enemies, " reachable enemies")
	quit()
