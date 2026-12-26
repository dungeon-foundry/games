local board = require 'board'
local game = require 'game'
local gardens = require 'gardens'
local input = require 'input'
local pilot = require 'pilot'

-- Build an independent grid graph, without the game's pipe or direction code.
local function graph(b)
    local links={}
    for i=1,b.w*b.h do
        if not b.rocks[i] then
            local adjacent={}
            for _,k in ipairs{i-1,i+1,i-b.w,i+b.w} do
                if k>=1 and k<=b.w*b.h and math.abs((i-1)%b.w-(k-1)%b.w)<=1 and not b.rocks[k] then
                    adjacent[#adjacent+1]=k
                end
            end
            links[i]=adjacent
        end
    end
    return links
end
local function distances(links,origin)
    local dist={[origin]=0}
    local queue={origin}
    for _,i in ipairs(queue) do
        for _,k in ipairs(links[i]) do
            if not dist[k] then
                dist[k]=dist[i]+1
                queue[#queue+1]=k
            end
        end
    end
    return dist
end
local layouts={}
local paths,longest,capacity=0,0,0
local function check(b)
    for j,tile in ipairs(b.queue) do
        local second=b.queue[j%#b.queue+1]
        local third=b.queue[(j+1)%#b.queue+1]
        assert(tile~=second and ((tile<3)~=(second<3) or (tile<3)~=(third<3)))
    end
    local start,finish=1+(b.row-1)*b.w,b.goal*b.w
    local links=graph(b)
    -- Single-channel pipes cannot cross themselves. Enumerate every legal
    -- inlet-to-pot walk to check the stress fixture in the engine replay.
    local seen={}
    local function walk(i,n)
        if i==finish then
            paths=paths+1
            longest=math.max(longest,n)
            return
        end
        seen[i]=true
        for _,j in ipairs(links[i]) do if not seen[j] then walk(j,n+1) end end
        seen[i]=nil
    end
    walk(start,1)
    local free=0
    for _ in pairs(links) do free=free+1 end
    capacity=math.max(capacity,free)
    -- Neither star can occur on any shortest route.
    local from,to=distances(links,start),distances(links,finish)
    assert(#b.short==from[finish]+1 and #b.long>#b.short)
    local stars,key=0,b.row..':'..b.goal..':'
    for i=1,b.w*b.h do
        if b.stars[i] then
            stars=stars+1
            assert(from[i]+to[i]>from[finish])
        end
        key=key..(b.stars[i] and '*' or b.rocks[i] and '#' or '.')
    end
    assert(stars==2 and not layouts[key],'missing stars or repeated layout')
    layouts[key]=true
    for j,path in ipairs{b.short,b.long} do
        local tiles={}
        for _,step in ipairs(path) do
            assert(not tiles[step.i] and not b.rocks[step.i])
            tiles[step.i]=step.tile
        end
        local flow=board.trace(b,tiles)
        assert(flow.ready and #flow==#path and flow.stars==2*j-1)
        for k,step in ipairs(flow) do assert(step.i==path[k].i) end
    end
    assert(not board.trace(b,b.start).ready)
end
local rounds=gardens.count-gardens.page
for n=1,gardens.count do check(gardens.bed(n)) end
for round=1,rounds do check(gardens.bed(gardens.remix,round)) end
print('PASS '..gardens.count..' beds + '..rounds..' distinct remixes, independent shortest distances, two off-route stars, both routes')
assert(longest==34 and capacity==37,'refresh the full-bed rendering benchmark')
print(('PASS %d possible winning paths, longest %d tiles, largest bed %d usable squares'):format(paths,longest,capacity))

local function new(stick)
    local g=game.new(function() end)
    local control=input.new(g)
    local host={axis=control.axis,button=control.pad,tick=function()
        control.update(1/60)
        assert(g.mode~='run' or g.flow.ready,'unexpected pour on a partial route')
        game.update(g,1/60)
    end}
    return g,pilot.new(g,host,stick)
end
for _,route in ipairs{'short','long'} do
    local g,player=new(route=='long')
    local stars=route=='long' and 3 or 1
    for n=1,gardens.count do
        assert(g.number==n and game.unlocked(g)==n)
        player.solve(g.bed[route])
        assert(g.best[n]==stars)
        player.pad('b')
    end
    assert(g.panel=='finish' and game.unlocked(g)==gardens.remix)
    print(('PASS %s campaign: %d cursor steps, %d edits, %d stars'):format(
        route,player.steps,player.edits,stars*gardens.count))
    player.pad('b')
    for round=1,rounds do
        assert(g.number==gardens.remix and g.round==round)
        player.solve(g.bed[route])
        assert(g.flow.stars==stars)
        player.pad('b')
    end
    assert(g.record==(stars==3 and rounds or 0))
    player.solve(g.bed.short) player.pad('b')
    assert(g.streak==0 and g.record==(stars==3 and rounds or 0))
end
print('PASS both complete remix cycles, personal best survives a broken streak')

-- Follow only the indicated face button and target, first to a bloom and
-- then back to the optional detour. Protect the fast path against hint loops.
local g,player=new(false)
for n=1,gardens.count do
    for _=1,500 do
        if g.mode=='run' then
            player.pad('x') -- Skip only after the pour has started.
            if g.flow.stars==3 then break end
            player.pad('a') -- Back to chase the detour.
        end
        local i,k=game.hint(g)
        assert(i and (k=='A' or k=='X'))
        player.go(i)
        player.pad(k=='A' and 'b' or 'y')
    end
    assert(g.mode=='won' and g.best[n]==3,'hint loop '..n)
    player.pad('b')
end
print('PASS icon prompts through three stars in all '..gardens.count..' beds')
