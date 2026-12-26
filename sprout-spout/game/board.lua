-- Directions run clockwise from north. A hose joins exactly two edges.
local B = {
    dx = {0, 1, 0, -1}, dy = {-1, 0, 1, 0},
    opposite = {3, 4, 1, 2},
    edges = {{2,4}, {1,3}, {1,2}, {2,3}, {3,4}, {4,1}},
    turn = {2, 1, 4, 5, 6, 3}
}
local exits = {}
for tile, pair in ipairs(B.edges) do
    exits[tile] = {[pair[1]]=pair[2], [pair[2]]=pair[1]}
end

function B.index(b, x, y)
    if x >= 1 and x <= b.w and y >= 1 and y <= b.h then
        return (y-1)*b.w + x
    end
end

function B.xy(b, i)
    return (i-1)%b.w+1, math.floor((i-1)/b.w)+1
end

-- A route starts just outside the bed on the left. The final east step
-- into the pot is implicit. This is also the notation for the garden book.
local directions = {U=1, R=2, D=3, L=4}
function B.route(b, steps)
    local x, y, route = 0, b.row, {}
    for j=1,#steps do
        local d = directions[steps:sub(j,j)]
        local out = directions[steps:sub(j+1,j+1)] or 2
        x, y = x+B.dx[d], y+B.dy[d]
        local i = assert(B.index(b,x,y))
        for tile, ports in ipairs(exits) do
            if ports[B.opposite[d]] == out then
                route[j] = {i=i, tile=tile}
                break
            end
        end
        assert(route[j])
    end
    assert(x == b.w)
    return route, y
end

function B.trace(b, tiles)
    local x, y, d = 1, b.row, 2
    local flow = {picks={}}
    while true do
        local i = B.index(b, x, y)
        local ports = exits[tiles[i]]
        local out = ports and ports[B.opposite[d]]
        if not out then
            flow.ready = x == b.w+1 and y == b.goal
            flow.gap = i and not b.rocks[i] and i or (#flow>0 and flow[#flow].i)
            flow.x, flow.y, flow.dir, flow.stars = x, y, d, 1+#flow.picks
            return flow
        end
        if b.stars[i] then flow.picks[#flow.picks+1] = i end
        flow[#flow+1] = {i=i, from=B.opposite[d], to=out}
        x, y, d = x+B.dx[out], y+B.dy[out], out
    end
end

return B
