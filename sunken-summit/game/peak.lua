-- Coordinates are in 320 x 240 artwork pixels. One tick is 1/60 second.
local Peak = {routes=require "ruins"}
Peak.rebuild = 120
Peak.scroll = 59*240

-- The route is sorted from shore to summit. Index the first landing in
-- each strip once, including both sides of any fork.
for _,route in ipairs(Peak.routes) do
    local first,terrain={},route.terrain
    local id=1
    for band=240,0,-1 do
        while terrain[id] and terrain[id].y>(band+1)*60 do id=id+1 end
        first[band]=id
    end
    function route.near(y)
        return first[math.floor(y/60)]
    end
end

Peak.replayAt = 63
local function clamp(n, low, high) return math.max(low, math.min(high, n)) end

function Peak.new(save)
    local route=Peak.routes[save.level or 1]
    local ledges=route.ledges
    local id = save.id
    local x, y = id==route.top and 110 or save.x, ledges[id].y
    local cracks={}
    local last,safeX=id,x
    if ledges[id].crack then
        -- Keep a permanent retreat on exit.
        cracks[id]=0
        last=id-1
        safeX=ledges[last].x+ledges[last].w/2
    end
    return {
        route=route, cracks=cracks, x=x, y=y, vx=0, vy=0, face=1, ground=id, last=last, safeX=safeX,
        camera=clamp(y-146, 0, Peak.scroll), age=0, steps=0, land=0,
        grace=6, buffer=0, kick=0, wallGrace=0, fireflies=save.fireflies, passed=save.passed,
        win=id==route.top and 96 or nil,
    }
end

function Peak.hasFirefly(g, i)
    return math.floor(g.fireflies / 2^(i-1)) % 2 == 1
end

-- Do not scroll through every small change at the apex. Lower the sight
-- line as the fall gathers speed so the next landing stays in view.
local function follow(g)
    local bottom = 154 - math.max(0, g.vy-1.6)*11
    local target = clamp(g.camera, g.y-bottom, g.y-math.min(128,bottom))
    g.camera = clamp(g.camera + (target-g.camera)*.22, 0, Peak.scroll)
end

local function land(g, id, sound, turned)
    local p=g.route.ledges[id]
    if not g.ground then
        g.land, g.puffX, g.puffY = 12, g.x, p.y
        if p.crack and not g.cracks[id] then g.cracks[id]=g.age end
        sound(g.vy>4.5 and "thump" or "land")
    end
    g.y, g.vy, g.ground = p.y, 0, id
    -- On the harder forks, brake or turn on the star. Sliding across it
    -- must not give either a pickup or a checkpoint to reload for credit.
    local sliding=p.firefly and g.route.level>1 and g.vx~=0 and not turned
    if p.firefly and not sliding and not Peak.hasFirefly(g,p.firefly) then
        g.fireflies, g.pick, g.pickAge = g.fireflies+2^(p.firefly-1), p.firefly, g.age
        sound("firefly")
    end
    g.passed = math.max(g.passed,p.passed)
    if not p.crack and not sliding then
        g.last=id
        g.safeX = clamp(math.floor(g.x+.5), p.x+6, p.x+p.w-6)
    end
    g.grace, g.wallGrace, g.wall = 6, 0, nil
    if id==g.route.top then
        g.win, g.vx, g.face = 0, 0, g.x>110 and -1 or 1
        g.arrival = g.x
    end
end

local function jump(g, sound)
    if g.grace>0 then
        sound("jump")
    elseif g.wallGrace>0 then
        g.face = -g.side
        g.vx, g.kick = g.face*2.9, 6
        sound("kick")
    else
        return
    end
    g.ground, g.wall, g.vy = nil, nil, -5
    g.buffer, g.grace, g.wallGrace = 0, 0, 0
end

function Peak.crackAge(g,p)
    local start=g.cracks[p.id]
    return start and g.age-start or -1
end

-- All tops accept a jump from below. Pillars also have vertical sides. The
-- last few pixels of a corner stay soft so a rising hunter can clear the lip.
local function move(g, dir, drift, sound, turned)
    local oldX = g.x
    g.x = clamp(g.x+g.vx+drift, 16, 304)
    if g.x==16 or g.x==304 then g.vx=0 end
    g.wall = nil
    local terrain=g.route.terrain
    local firstId=g.route.near(g.y+6)
    for index=firstId,#terrain do
        local p=terrain[index]
        if p.y<=g.y-60 then break end
        if p.kind=="pillar" and g.y>p.y+4 then
            local l, r = p.x-5, p.x+p.w+5
            local side = oldX<=l and g.x>=l and 1 or oldX>=r and g.x<=r and -1
            if side then
                g.x, g.vx = side==1 and l or r, 0
                if dir==side and not g.ground then
                    g.wall, g.side, g.wallGrace = side, side, 5
                    g.vy = math.min(g.vy, 1.15)
                end
            end
        end
    end

    local y = g.y+g.vy
    if g.vy>=0 then
        for index=firstId,#terrain do
            local p=terrain[index]
            if p.y<g.y-4 then break end
            local lip=p.firefly and g.route.level>1 and 0 or 4
            local l,r=p.x-lip,p.x+p.w+lip
            local atLip=oldX<l or oldX>r
            if (g.y<=p.y or (atLip and not p.crack)) and y>=p.y and g.x>=l and g.x<=r
                and (not p.crack or Peak.crackAge(g,p)<p.crack) then
                land(g, p.id, sound, turned)
                return
            end
        end
    end
    g.y, g.ground = y, nil
end

-- Snow moves for a full second before each gust. Only airborne feet drift.
local function weather(g)
    if not g.weatherStart then
        if g.y>13680 then return end
        g.weatherStart=g.age
    end
    local t=g.age-g.weatherStart
    local phase=t%270
    g.snow=phase<150 and 0 or math.floor(t/270)%2==0 and 1 or -1
    g.warning=phase>=150 and phase<210 and math.ceil((210-phase)/20) or nil
    g.wind=phase<210 and 0 or g.snow*(g.y>7200 and .35 or .55)
end

function Peak.slope(p,x,tilt)
    return math.floor(((x-p.x)/p.w-.5)*tilt*2+.5)
end

-- Ease off neutral braking on the final descent over ice. Waiting until
-- contact can erase a slow approach, and restoring speed then gives a kick.
local function onIce(g,p)
    if p then return p.kind=="ice" end
    if g.vy<=0 or g.vx==0 or g.route.level==1 then return false end
    local below=g.y+20
    local terrain=g.route.terrain
    for i=g.route.near(below),#terrain do
        local top=terrain[i]
        if top.y<g.y then break end
        if top.y<=below and top.kind=="ice" and g.x>=top.x and g.x<=top.x+top.w then return true end
    end
end

function Peak.tick(g, dir, pressed, held, sound)
    g.age, g.land = g.age+1, math.max(0, g.land-1)
    if g.win then
        g.win = g.win+1
        if g.win<=28 then
            g.x = g.arrival+(110-g.arrival)*(1-(1-g.win/28)^2)
            if g.win==21 then g.face=1 end
        end
        if g.win==30 then sound("ignite") end
        if g.win==Peak.replayAt then sound("happy") end
        return
    end
    for id,start in pairs(g.cracks) do
        if g.age-start>=g.route.ledges[id].crack+Peak.rebuild then g.cracks[id]=nil end
    end
    -- Resolve saved footing before a first-tick jump clears ground.
    if g.age==1 and g.ground and g.route.ledges[g.ground].firefly then
        land(g,g.ground,sound)
    end
    if pressed then g.buffer=7 end
    if g.buffer>0 then jump(g, sound) end
    g.buffer, g.grace, g.wallGrace = g.buffer-1, g.grace-1, g.wallGrace-1

    local p=g.route.ledges[g.ground]
    local oldVx=g.vx
    if g.kick>0 then
        g.kick = g.kick-1
    else
        if dir~=0 then g.face=dir end
        local accel
        if dir==0 then
            accel = onIce(g,p) and .025 or p and .54 or .16
        elseif dir*g.vx<0 then accel = g.ground and .55 or .37
        else accel = g.ground and .30 or .265 end
        g.vx = g.vx + clamp(dir*2.65-g.vx, -accel, accel)
    end
    if not held and g.vy< -3.3 then g.vy=-3.3 end
    g.vy = math.min(5.6, g.vy+(g.vy<0 and .20 or .265))
    local drift=0
    if g.route.level==2 then
        weather(g)
        if not p then drift=g.wind or 0 end
    elseif p and p.delay then
        -- Test support against the flat pivot. Put feet back on the visible
        -- plank afterwards, so jumping keeps the actual departure height.
        g.y=p.y
        g.weight=(g.weight or 0)+1
        g.downhill=g.downhill or (g.x<p.x+p.w/2 and -1 or 1)
        g.tilt=g.downhill*math.min(7,math.floor(g.weight*4/p.delay))
        if g.weight>=p.delay then drift=g.tilt*.24 end
    end
    move(g, dir, drift, sound, oldVx*g.vx<0)
    if g.tilt then
        if p then g.y=g.y+Peak.slope(p,g.x,g.tilt) end
        if not g.ground or not p then
            g.weight,g.downhill,g.tilt=nil,nil,nil
        end
    end
    if g.ground then g.steps=g.steps+math.abs(g.vx) end
    follow(g)
end

return Peak
