-- Coordinates are in 320 x 240 artwork pixels. One tick is 1/60 second.
-- The whole mountain stays in play. IDs double as stable save landmarks.
local Peak = {}
local function bread(x, y, w, kind)
    return {x=x, y=y, w=w, kind=kind}
end
local ledges = {
    bread(0,   925,320,"blanket"),
    bread(44,  905, 86,"baguette"),
    bread(142, 882, 38,"roll"),
    bread(240, 839, 54,"toast"),
    bread(109, 807, 72,"baguette"),
    bread(193, 782, 37,"swirl"),

    bread(64,  738, 64,"toast"),
    bread(155, 702, 67,"baguette"),
    bread(245, 671, 39,"roll"),
    bread(131, 645, 45,"swirl"),
    bread(32,  600, 59,"toast"),
    bread(130, 555, 81,"baguette"),

    bread(243, 519, 45,"roll"),
    bread(127, 482, 54,"toast"),
    bread(53,  457, 40,"swirl"),
    bread(173, 424, 55,"baguette"),
    bread(239, 383, 47,"toast"),
    bread(104, 337, 81,"baguette"),

    bread(37,  297, 42,"roll"),
    bread(135, 255, 52,"swirl"),
    bread(233, 205, 51,"toast"),
    bread(132, 175, 48,"baguette"),
    bread(218, 148, 42,"roll"),
    bread(56,  103,130,"waffle"),

    -- Thin catch ledges under the longer flights.
    bread(184, 909, 40,"stick"),
    bread(73,  698, 43,"stick"),
    bread(200, 476, 44,"stick"),
    bread(44,  227, 41,"stick"),
}
Peak.ledges = ledges
Peak.berries = {{234,765}, {135,630}, {221,408}, {269,132}}
Peak.top = 24
Peak.replayAt = 63
local function clamp(n, low, high) return math.max(low, math.min(high, n)) end

function Peak.new(save)
    local id = save.id
    local x, y = id==Peak.top and 88 or save.x, ledges[id].y
    return {
        x=x, y=y, vx=0, vy=0, face=1, ground=id, last=id, safeX=x,
        camera=clamp(y-146, 0, 720), age=0, steps=0, land=0,
        grace=6, buffer=0, kick=0, wallGrace=0, berries=save.berries,
        win=id==Peak.top and 96 or nil,
    }
end

function Peak.hasBerry(g, i)
    return math.floor(g.berries / 2^(i-1)) % 2 == 1
end

-- Do not scroll through every small change at the apex. Lower the sight
-- line as the fall gathers speed so the next landing stays in view.
local function follow(g)
    local bottom = 154 - math.max(0, g.vy-1.6)*11
    local target = clamp(g.camera, g.y-bottom, g.y-math.min(128,bottom))
    g.camera = clamp(g.camera + (target-g.camera)*.22, 0, 720)
end

local function land(g, id, sound)
    local p=ledges[id]
    if not g.ground then
        g.land, g.puffX, g.puffY = 12, g.x, p.y
        sound(g.vy>4.5 and "thump" or "land")
    end
    g.y, g.vy, g.ground, g.last = p.y, 0, id, id
    g.safeX = clamp(math.floor(g.x+.5), p.x+6, p.x+p.w-6)
    g.grace, g.wallGrace, g.wall = 6, 0, nil
    if id==Peak.top then
        g.win, g.vx, g.face = 0, 0, g.x>88 and -1 or 1
        g.arrival = g.x
    end
end

local function jump(g, sound)
    if g.grace>0 then
        sound("jump")
    elseif g.wallGrace>0 then
        g.face = -g.crust
        g.vx, g.kick = g.face*2.9, 6
        sound("kick")
    else
        return
    end
    g.ground, g.wall, g.vy = nil, nil, -5
    g.buffer, g.grace, g.wallGrace = 0, 0, 0
end

-- All tops accept a jump from below. Toast also has vertical crusts. The
-- last few pixels of a corner stay soft so a rising mouse can clear the lip.
local function move(g, dir, sound)
    local oldX = g.x
    g.x = clamp(g.x+g.vx, 16, 304)
    if g.x==16 or g.x==304 then g.vx=0 end
    g.wall = nil
    for _,p in ipairs(ledges) do
        if p.kind=="toast" and g.y>p.y+4 and g.y<p.y+60 then
            local l, r = p.x-5, p.x+p.w+5
            local side = oldX<=l and g.x>=l and 1 or oldX>=r and g.x<=r and -1
            if side then
                g.x, g.vx = side==1 and l or r, 0
                if dir==side and not g.ground then
                    g.wall, g.crust, g.wallGrace = side, side, 5
                    g.vy = math.min(g.vy, 1.15)
                end
            end
        end
    end

    local y = g.y+g.vy
    if g.vy>=0 then
        for id,p in ipairs(ledges) do
            local l,r=p.x-4,p.x+p.w+4
            local atLip=(oldX<l or oldX>r) and g.y<=p.y+4
            if (g.y<=p.y or atLip) and y>=p.y and g.x>=l and g.x<=r then
                land(g, id, sound)
                return
            end
        end
    end
    g.y, g.ground = y, nil
end

function Peak.tick(g, dir, pressed, held, sound)
    g.age, g.land = g.age+1, math.max(0, g.land-1)
    if g.win then
        g.win = g.win+1
        if g.win<=28 then
            g.x = g.arrival+(88-g.arrival)*(1-(1-g.win/28)^2)
            if g.win==21 then g.face=1 end
        end
        if g.win==30 then sound("melt") end
        if g.win==Peak.replayAt then sound("happy") end
        return
    end
    if pressed then g.buffer=7 end
    if g.buffer>0 then jump(g, sound) end
    g.buffer, g.grace, g.wallGrace = g.buffer-1, g.grace-1, g.wallGrace-1

    if g.kick>0 then
        g.kick = g.kick-1
    else
        if dir~=0 then g.face=dir end
        local accel
        if dir==0 then accel = g.ground and .54 or .16
        elseif dir*g.vx<0 then accel = g.ground and .55 or .37
        else accel = g.ground and .30 or .265 end
        g.vx = g.vx + clamp(dir*2.65-g.vx, -accel, accel)
    end
    if not held and g.vy< -3.3 then g.vy=-3.3 end
    g.vy = math.min(5.6, g.vy+(g.vy<0 and .20 or .265))
    move(g, dir, sound)
    if g.ground then g.steps=g.steps+math.abs(g.vx) end
    for i,b in ipairs(Peak.berries) do
        if not Peak.hasBerry(g,i) and math.abs(g.x-b[1])<11 and math.abs(g.y-12-b[2])<13 then
            g.berries, g.pick, g.pickAge = g.berries+2^(i-1), i, g.age
            sound("berry")
        end
    end
    follow(g)
end

return Peak
