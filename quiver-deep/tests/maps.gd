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

func connected(run) -> bool:
	var map = run.map
	var reached := flood(map, 0)
	if reached.size() != map.tiles.count(1) or map.ruins.size() < 3:
		return false
	for e in run.enemies:
		if not reached.has(Vector2i(e.pos / map.CELL)) or not map.walkable(e.pos):
			return false
	var wide := flood(map, 2)
	if not wide.has(map.exit) or not wide.has(Vector2i(map.chest / map.CELL)):
		return false
	if not loops(map, flood(map, 1)):
		return false
	var trail: Vector2 = run.hero.direction_to(map.pixel(map.exit))
	var offset: Vector2 = map.chest - run.hero
	if run.enemies.size() < run.goal + 4:
		return false
	if run.stage != 1:
		return map.chest.distance_to(map.pixel(map.exit)) == 48 and map.clear_disk(map.entrance, 11)
	return offset.length() >= 160 and absf(offset.cross(trail)) > 110 and map.clear_disk(map.entrance, 11)

func arenas() -> bool:
	var shapes := {}
	for stage in [3, 6, 9]:
		var run := Run.new(7, stage)
		var map := run.map
		var reached := flood(map, 0)
		shapes[reached.size()] = true
		if reached.size() != map.tiles.count(1) or not reached.has(map.exit) or not reached.has(Vector2i(map.chest / map.CELL)):
			return false
		for tile in reached:
			run.hero = map.pixel(tile)
			if not map.walkable(run.hero) or run.target() != run.boss:
				return false
	return shapes.size() == 3

func _init():
	if not arenas():
		printerr("Disconnected, obstructed or identical arenas")
		quit(1)
		return
	var exits := {}
	var samples := 0
	var clear := 0
	var wide := 0
	var enemies := 0
	for n in 256:
		var run := Run.new(n, [1, 2, 4, 5, 7, 8][n % 6])
		if not connected(run):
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
	print("Clear squares %.2f%%, clear diagonals %.2f%%" % [100.0 * wide / samples, 25.0 * clear / samples])
	print("256 connected floors, ", exits.size(), " distinct exits, ", enemies, " reachable enemies")
	quit()
