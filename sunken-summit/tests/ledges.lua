local Peak=require "peak"
local Route=require "route"
local App=require "app"
local draw=require "draw"
local level,ledges=1,Peak.routes[1].ledges
local function silent() end
local function start(id,x)
    local p=ledges[id]
    return Peak.new{level=level,id=id,x=x or p.x+p.w/2,passed=p.passed,fireflies=0}
end

local function sprites(g)
    local seen={}
    draw({game=g,mode="play",toast=0},function(name)
        seen[name]=(seen[name] or 0)+1
    end)
    return seen
end

local function drop(b,id,x,dir,delay,turn,vx)
    local g=start(id,x)
    g.vx=vx
    repeat Peak.tick(g,dir,false,false,silent) until not g.ground or g.age>90
    if g.ground then return 0 end -- bank or adjoining stone
    for i=1,300 do -- include slow pillar slides
        Peak.tick(g,i<=delay and dir or turn,false,false,silent)
        if g.ground==b.id or g.fireflies~=0 then
            error(("drop %d to %d from x=%g vx=%g dir=%d delay=%d turn=%d at tick %d x=%.3f"):
                format(id,b.id,x,vx,dir,delay,turn,g.age,g.x))
        end
        if g.ground or g.y>b.y+6 then return 1 end
    end
    error("unfinished drop from "..id)
end

-- Walk off either end of every surface within a screen above the fork.
-- Coast, keep running or turn back at each delay, including the first air tick.
local function drops(b)
    local attempts=0
    for id,p in ipairs(ledges) do
        if p.y<b.y and b.y-p.y<=260 then
            for _,dir in ipairs{-1,1} do
                -- A different last grounded pixel can turn a miss into a lip catch.
                -- Include the four pixels of support past each visible edge.
                for x=math.max(16,p.x-4),math.min(304,p.x+p.w+4) do
                    for _,vx in ipairs{0,-2.65,-1.2,1.2,2.65} do
                        attempts=attempts+drop(b,id,x,dir,0,dir,vx)
                        attempts=attempts+drop(b,id,x,dir,0,-dir,vx)
                        attempts=attempts+drop(b,id,x,dir,4,-dir,vx)
                    end
                end
                for _,inset in ipairs{0,6,p.w/2} do
                    local x=dir==1 and p.x+p.w-inset or p.x+inset
                    for delay=0,50 do
                        attempts=attempts+drop(b,id,x,dir,delay,0,0)+drop(b,id,x,dir,delay,-dir,0)
                    end
                end
            end
        end
    end
    return attempts
end

local function checkFork(id,b)
    local aim=b.x+8
    local dir=aim>160 and 1 or -1
    local g=start(id)
    -- Even a saved missed landing must score when play resumes.
    Peak.tick(g,0,false,false,silent)
    assert(Peak.hasFirefly(g,b.firefly))
    -- Jumping immediately cannot forfeit a saved landing.
    g=start(id)
    for i=1,40 do
        Peak.tick(g,dir,i==1,false,silent)
        assert(Peak.hasFirefly(g,b.firefly) and g.ground~=id)
    end
    -- Passing upward through the bud, then drifting off, never lands.
    g=start(id)
    g.ground,g.y,g.vy=nil,b.y+12,-4
    for i=1,36 do
        Peak.tick(g,dir,false,true,silent)
        assert(g.ground~=id and g.fireflies==0)
    end
    -- A vertical fall directly over the star must hit solid cover first.
    g=start(id)
    g.ground,g.y=nil,b.y-120
    repeat Peak.tick(g,0,false,false,silent) until g.ground
    assert(g.y<b.y and g.fireflies==0)

    local hits,brush,graze=0,false,false
    for delay=0,18 do
        g=start(id-2)
        for _=1,delay do Peak.tick(g,dir,false,false,silent) end
        if not g.ground then break end
        local cues=0
        local function sound(name)
            if name=="firefly" then cues=cues+1 end
        end
        for i=1,55 do
            Peak.tick(g,Route.steer(g,aim),i==1,true,sound)
            if level==1 then assert(Peak.hasFirefly(g,b.firefly)==(g.ground==id)) end
            if g.ground then break end
            assert(cues==0 and g.fireflies==0)
            if math.abs(g.x-aim)<11 and g.y>b.y-17 and g.y<b.y+9 then brush=true end
        end
        local centered=g.ground==id and math.abs(g.x-aim)<=3
        if g.ground==id and not centered then graze=true end
        if g.ground==id then
            if level>1 then assert(math.abs(g.x-aim)<=b.w/2) end
            for _=1,8 do Peak.tick(g,Route.steer(g,aim),false,false,sound) end
            assert(Peak.hasFirefly(g,b.firefly) and g.last==id)
        end
        if Peak.hasFirefly(g,b.firefly) then
            assert(cues==1 and g.pick==b.firefly and g.ground==id)
            local hud=sprites(g)
            assert(hud.found==1 and hud.shine>=2 and (hud.missed or 0)==b.firefly-1)
            hits=hits+1
        else
            assert(cues==0)
        end
    end
    assert(hits>=3 and (level>1 or (brush and graze)),"takeoff coverage "..id)
    return hits
end

local function retry(id,b,long)
    local g=start(id-2)
    g.fireflies,g.passed=2^(b.firefly-1)-1,b.firefly
    local held=false
    local function frame(d,j)
        Peak.tick(g,d,j and not held,j,silent)
        held=j
    end
    local dir=b.x>160 and 1 or -1
    -- A short tap falls short. A late full jump overshoots the outside lip.
    if long then
        repeat frame(dir,false) until not g.ground
        for _=1,4 do frame(dir,false) end
    else
        for _=1,9 do frame(dir,false) end
    end
    for i=1,90 do
        frame(dir,i==1 or long and i<26)
        if g.ground then break end
    end
    assert(g.ground==id-(level==2 and 3 or 5) and g.last==g.ground,
        ("retry %d/%d long=%s landed %s"):format(level,id,tostring(long),tostring(g.ground)))
    assert(g.fireflies==2^(b.firefly-1)-1 and g.passed==b.firefly)
    for i=1,8 do frame(0,false) end
    Route.climb({game=g},frame,false,id-2)
    Route.climb({game=g},frame,true,id+1)
    assert(g.fireflies==2^b.firefly-1)
end

-- A standing edge jump used to reach every star. Even a running jump
-- must brake on the stone before a pickup or a save can stick.
local function coast(id,b)
    local p=ledges[id-2]
    local dir=b.x>160 and 1 or -1
    local touches=0
    for delay=-1,18 do
        local g=start(id-2,delay==-1 and (p.x+p.w/2+dir*p.w/2) or nil)
        for _=1,delay do Peak.tick(g,dir,false,false,silent) end
        if not g.ground then break end
        for i=1,60 do
            Peak.tick(g,dir,i==1,true,silent)
            if g.ground then break end
        end
        if g.ground==id then
            assert(delay>0 and g.x>=b.x and g.x<=b.x+b.w)
            touches=touches+1
            for _=1,8 do Peak.tick(g,dir,false,false,silent) end
            assert(not g.ground and g.fireflies==0 and g.last==id-2)
        end
    end
    assert(touches>=3)
end

-- A missed step must not slip through the seam above the bank.
local function bank(id,b)
    local launch=ledges[id-2]
    local catch=ledges[id-(level==2 and 3 or 5)]
    local edge=b.x<160 and launch.x or launch.x+launch.w
    assert(edge>=catch.x-8 and edge<=catch.x+catch.w+8)
    local g=start(id)
    for i=1,55 do
        Peak.tick(g,0,i==1,true,silent)
        if g.ground then break end
    end
    assert(g.ground==id,"vertical shortcut "..id)
end

-- Jump from the previous center. Release on touchdown or up to 100 ms early.
local function crossing(id,wait,flight,early)
    local p=ledges[id]
    local dir=p.x>ledges[id-1].x and 1 or -1
    local center=p.x+p.w/2
    local function jump()
        local g=start(id-1)
        for i=1,flight do
            local steer=i>wait and i<=flight-early
            Peak.tick(g,steer and dir or 0,i==1,true,silent)
            if g.ground then assert(i==flight) end
        end
        assert(g.ground==id and math.abs(g.x-center)<2 and g.vx*dir>1.65)
        return g
    end
    local g=jump()
    local x=g.x
    for i=1,45 do
        Peak.tick(g,0,false,false,silent)
        if not g.ground or g.vx==0 then break end
    end
    if level==1 then
        assert(g.ground==id and g.age-flight==5 and math.abs(g.x-x-5.2)<.01)
        return
    end
    assert(not g.ground and (g.x-x)*dir>p.w/2)
    for i=1,50 do
        Peak.tick(g,Route.steer(g,center),i==1,false,silent)
        if g.ground then break end
    end
    assert(g.ground==id)
    g=jump()
    for i=1,45 do Peak.tick(g,g.vx*dir>0 and -dir or 0,false,false,silent) end
    assert(g.ground==id and g.vx==0 and math.abs(g.x-x)<6)
end

for i=1,3 do
    level,ledges=i,Peak.routes[i].ledges
    if level==1 then crossing(3,9,42,0) end
    for early=0,6,3 do
        if level==2 then
            crossing(3,9,42,early)
            crossing(33,9,38,early)
        elseif level==3 then
            crossing(29,7,39,early)
        end
    end
    local total=0
    for id,b in ipairs(ledges) do
        if b.firefly then
            if level>1 then bank(id,b) coast(id,b) retry(id,b,true) retry(id,b,false) end
            local hits=checkFork(id,b)
            local attempts=drops(b)
            total=total+attempts
            print(("PASS firefly %d: %d moving takeoffs, %d failed drops"):format(b.firefly,hits,attempts))
        end
    end
    print("PASS blocked drops",level,total)
end

level,ledges=2,Peak.routes[2].ledges
local slip=start(79,147)
for n=1,60 do
    Peak.tick(slip,n<=7 and -1 or 0,false,false,silent)
    if slip.ground==78 then break end
end
assert(slip.ground==78)
local turn=start(15)
for _=1,16 do Peak.tick(turn,-1,false,false,silent) end
for i=1,60 do
    Peak.tick(turn,i<30 and -1 or 1,i==1,true,silent)
    if turn.ground then break end
end
assert(turn.ground==17 and turn.fireflies==1,"turn on touchdown")
level,ledges=1,Peak.routes[1].ledges
print("PASS stone stop, ice slide-off, jump recovery and braking on both climbs")

local function weather(direction)
    local p=Peak.routes[2].ledges[25]
    local x=p.x+p.w/2
    local g=Peak.new{level=2,id=25,x=x,passed=1,fireflies=0}
    for n=0,(direction==1 and 209 or 479) do
        Peak.tick(g,0,false,false,silent)
        assert(g.x==x and g.ground==25)
        if n%270>=150 and n%270<210 then
            assert(g.wind==0 and g.warning and sprites(g).forecast)
        end
    end
    assert(g.snow==direction and g.warning==1)
    Peak.tick(g,0,true,true,silent)
    assert(not g.warning and (g.x-x)*direction>.3 and sprites(g).gust)
end
weather(1) weather(-1)

local tilt=Peak.new{level=3,id=7,x=158,fireflies=0,passed=0}
for i=1,29 do
    Peak.tick(tilt,0,false,false,silent)
    if i==8 then assert(tilt.tilt==1 and sprites(tilt).pivot) end
end
assert(tilt.tilt==3 and tilt.x==158)
Peak.tick(tilt,0,false,false,silent)
assert(tilt.tilt==4 and tilt.x>158)
for i=1,30 do
    Peak.tick(tilt,0,false,false,silent)
    if not tilt.ground then break end
end
assert(tilt.x>195 and not tilt.tilt and not tilt.ground)
Peak.tick(tilt,-1,true,true,silent)
assert(tilt.vy<0)
for i=1,55 do
    Peak.tick(tilt,Route.steer(tilt,151),false,false,silent)
    if tilt.ground then break end
end
assert(tilt.ground==7 and not tilt.tilt)
print("PASS snow before both gusts, safe wait, weighted tilt, slipping, reset and recovery")

-- Same full-jump timing sweep on screen 45, with no wind.
for i,route in ipairs(Peak.routes) do
    local hits=0
    for id,p in ipairs(route.ledges) do
        if p.y==3661 then
            local t=route.ledges[id-1]
            local dir=p.x<t.x and -1 or 1
            for delay=0,20 do
                local g=Peak.new{level=i,id=t.id,x=t.x+t.w/2,passed=t.passed,fireflies=0}
                for n=1,delay do Peak.tick(g,dir,false,false,silent) end
                if not g.ground then break end
                for n=1,60 do
                    Peak.tick(g,dir,n==1,true,silent)
                    if g.ground then break end
                end
                if g.ground==id then hits=hits+1 end
            end
        end
    end
    if i==1 then assert(hits>=15) else assert(hits==7) end
    print("PASS screen 45 takeoff ticks",i,hits)
end

local function climb(g,id)
    local held=false
    Route.climb({game=g},function(d,j)
        Peak.tick(g,d,j and not held,j,silent)
        held=j
    end,false,id)
end

-- A second touch before collapse must not restart the warning.
local repeatJump=start(60)
climb(repeatJump,61)
for i=1,40 do Peak.tick(repeatJump,0,i==1,false,silent) end
assert(repeatJump.ground==61 and Peak.crackAge(repeatJump,ledges[61])==40)

local count=0
for id,p in ipairs(ledges) do
    if p.crack then
        count=count+1
        local g=start(id-1)
        assert(sprites(g).crack==1)
        climb(g,id)
        assert(g.last==id-1 and Peak.crackAge(g,p)==0)
        local duration=count==1 and 150 or 90
        for _=1,duration-20 do Peak.tick(g,0,false,false,silent) end
        assert(sprites(g).crack>=3)
        climb(g,id+1)
        assert(g.last==id+1 and Peak.crackAge(g,p)>=duration)

        g=start(id-1)
        climb(g,id)
        for _=1,duration-1 do Peak.tick(g,0,false,false,silent) end
        assert(g.ground==id)
        Peak.tick(g,0,false,false,silent)
        assert(not g.ground and g.y>p.y and g.last==id-1)
        local first
        for t=1,120 do
            Peak.tick(g,0,false,false,silent)
            if g.ground then first=first or g.ground end
            if t==110 and count==1 then assert(sprites(g).puff) end
            assert((g.cracks[id]==nil)==(t==120))
        end
        if count==1 then
            assert(first==id-2)
            climb(g,id)
            assert(Peak.crackAge(g,p)==0)
        end
    end
end
assert(count==6)
print("PASS six cracked stones, safe catch, full jump, collapse, two-second return and repeat")

-- Exercise pause and replay through the actual menu, during both phases.
local app=App.new(assert(arg[1]),silent)
local function tap(key)
    app.pad:button(key,true)
    app.pad:button(key,false)
    app:tick()
end
tap("A")
for _,wait in ipairs{30,180} do
    local g=app.game
    climb(g,61)
    for _=1,wait do app:tick() end
    local age=g.age
    tap("start")
    for _=1,300 do app:tick() end
    assert(g.age==age and g.cracks[61])
    tap("start")
    app:tick()
    assert(g.age==age+1)
    tap("start") tap("down") tap("A")
    assert(app.game.ground==1 and not next(app.game.cracks))
end

-- Pass through the missing stone and keep falling as it returns. A top
-- can catch feet crossing from above, never pull a hunter up from below.
local p=ledges[61]
for _,remaining in ipairs{1,2,30} do
    local g=start(60)
    climb(g,61)
    for _=1,p.crack+120-remaining do Peak.tick(g,0,false,false,silent) end
    g.ground,g.y,g.vy=nil,p.y-2,4
    Peak.tick(g,0,false,false,silent)
    if remaining==1 then assert(g.ground==61)
    else
        for _=1,remaining do Peak.tick(g,0,false,false,silent) end
        assert(g.y>p.y and g.ground~=61)
    end
end
local g=start(60)
climb(g,61)
for _=1,p.crack do Peak.tick(g,0,false,false,silent) end
for _=1,480 do Peak.tick(g,1,false,false,silent) end
assert(g.y>p.y+1000 and not g.cracks[61])
print("PASS pause, retry, absent crossing, reform above and below feet, long fall")
