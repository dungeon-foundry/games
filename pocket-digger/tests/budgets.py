"""Prove each cave's fewest digs, check its limit and print winning routes.

Each output line holds two routes of U, R, D and L moves, first without and then
with the flower. An exact node-weighted Steiner search joins the start, the
bunnies and the flower. Open tunnels cost 0. Soil and each whole carrot cost 1.
"""
from heapq import heapify, heappop, heappush
from math import inf
from pathlib import Path
import re
import sys

W, H = 13, 8
source = (Path(__file__).parent.parent / "src/sites.h").read_text()
text = "".join(re.findall(r'"([^"]+)"', source))
caves = [text[i:i + W * H] for i in range(0, len(text), W * H)]
limits = [int(n) for n in re.search(r"digs\[\]=\{([^}]+)", source)[1].split(",")]
FAR = (inf, frozenset())


def around(p):
    x, y = p % W, p // W
    for key, u, v in (("U", x, y - 1), ("R", x + 1, y), ("D", x, y + 1), ("L", x - 1, y)):
        if 0 <= u < W and 0 <= v < H:
            yield key, v * W + u


def regions(cave):
    """Merge open tunnels and carrots, which cost the same however many cells they span."""
    kind = ["." if c == "*" else "-" if c in "HMb" else c for c in cave]
    region, cost = {}, []
    for p in range(W * H):
        if p in region or kind[p] == "#":
            continue
        region[p] = len(cost)
        todo = [p]
        while todo and kind[p] != ".":
            for _, q in around(todo.pop()):
                if q not in region and kind[q] == kind[p]:
                    region[q] = len(cost)
                    todo.append(q)
        cost.append(int(kind[p] != "-"))
    near = [set() for _ in cost]
    for p in region:
        for _, q in around(p):
            if q in region and region[q] != region[p]:
                near[region[p]].add(region[q])
    return region, cost, near


def spread(best, cost, near, banned=()):
    heap = [(d, v) for v, (d, _) in enumerate(best) if d < inf]
    heapify(heap)
    while heap:
        d, v = heappop(heap)
        if d > best[v][0]:
            continue
        for u in near[v]:
            if u not in banned and d + cost[u] < best[u][0]:
                best[u] = d + cost[u], best[v][1] | {u}
                heappush(heap, (best[u][0], u))
    return best


def join(best, a, b, cost):
    for v, (x, y) in enumerate(zip(a, b)):
        d = x[0] + y[0] - cost[v]
        if d < best[v][0]:
            best[v] = d, x[1] | y[1]


def parts(group):
    part = group
    while part:
        yield part
        part = (part - 1) & group


def solve(cave):
    region, cost, near = regions(cave)
    start = region[cave.index("M")]
    kits = [region[p] for p, c in enumerate(cave) if c == "b"]
    everyone = 2 ** len(kits) - 1
    # trees[group][v] joins v to those bunnies.
    trees = {}
    for group in range(1, everyone + 1):
        best = [FAR] * len(cost)
        for i, kit in enumerate(kits):
            if group == 1 << i:
                best[kit] = 0, frozenset([kit])
        for part in parts(group):
            if part != group:
                join(best, trees[part], trees[group ^ part], cost)
        trees[group] = spread(best, cost, near)
    rescue = trees[everyone][start]
    # The board ends with the last bunny. Reach the flower while at least one
    # is still cut off, trying each bunny as the last. Keep the dearest sparkle,
    # so a limit that covers it covers every sparkle in the cave.
    picnic = max((min((
        (*trails(start, last, everyone, trees, cost, near)[region[p]], last, p)
        for last in kits), key=lambda x: x[0]) for p, c in enumerate(cave) if c == "*"
    ), key=lambda x: x[0])
    return region, rescue, picnic, near


def trails(start, last, everyone, trees, cost, near):
    banned = near[last] | {last}
    reach = {}
    for group in range(everyone + 1):
        best = [FAR] * len(cost)
        if not group:
            best[start] = 0, frozenset([start])
        for part in parts(group):
            join(best, reach[group ^ part], trees[part], cost)
        reach[group] = spread(best, cost, near, banned)
    return reach[everyone]


def walk(cave, region, near, cells, flower=None, banned=()):
    """Turn chosen cells into moves, digging everything reachable, nearest first."""
    at, moves = cave.index("M"), ""
    done = {region[at]}
    opened = {region[p] for p in region if cave[p] in "HMb-"}
    while not cells <= done:
        paths, todo = {at: ""}, [at]
        goal = None
        for p in todo:
            fresh = region[p] not in done
            if p == flower or (flower is None and fresh):
                goal = p
                break
            for key, q in around(p):
                if q not in paths and region.get(q) in cells and region[q] not in banned:
                    paths[q] = paths[p] + key
                    todo.append(q)
        for key in paths[goal]:
            at = dict(around(at))[key]
            moves += key
            # Open tunnels join as soon as a dig touches them, so stop there.
            done |= {region[at]} | (near[region[at]] & opened)
        if goal == flower:
            flower, banned = None, ()
    return moves


def main():
    if not len(caves) == len(limits) == 20:
        raise SystemExit("Expected 20 caves and limits")
    for i, (cave, limit) in enumerate(zip(caves, limits), 1):
        region, (rescue, cells), (picnic, trail, last, flower), near = solve(cave)
        print(f"cave {i:2}  rescue {rescue:2}  with flower {picnic:2}  limit {limit:2}  "
              f"spare {limit - rescue:2} / {limit - picnic}", file=sys.stderr)
        if not rescue <= picnic <= limit:
            raise SystemExit(f"Cave {i} has no flower route within {limit} digs")
        print(walk(cave, region, near, cells), walk(cave, region, near, trail, flower, near[last] | {last}))


if __name__ == "__main__":
    main()
