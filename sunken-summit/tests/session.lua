local Peak=require "peak"
local H=require "desktop"
local Route=require "route"
local a=H.app
local tap,frame,set,axis=H.tap,H.frame,H.set,H.axis
local control,phase=arg[1],arg[2]
H.stick=control=="stick"
local function ticks(n)
    for _=1,n do love.update(1/60) end
end
local function dpad(key)
    set(key,true) set(key,false) ticks(1)
end
local function replay()
    if H.stick then axis(0,0) else set("left",false) set("right",false) end
    set("B",false)
    if a.mode=="play" then tap("start") end
    tap("down") tap("A")
    assert(a.mode=="play" and a.game.ground==1 and a.game.age==0)
end

local function resume(key)
    local g=a.game
    local x,y,age,last,safeX,fireflies=g.x,g.y,g.age,g.last,g.safeX,g.fireflies
    assert(a.mode=="pause" and (key~="A" or a.row==1),"resume would choose a different action")
    tap(key)
    assert(a.mode=="play" and a.game==g and g.x==x and g.y==y and g.age==age
        and g.last==last and g.safeX==safeX and g.fireflies==fireflies,"resume replaced or advanced the climb")
end

local function drift()
    -- Start with real progress, then keep the stick off center across screens.
    Route.climb(a,frame,true,6)
    frame(0,false) ticks(6)
    local g=a.game
    assert(g.ground==6 and g.fireflies==0 and g.vx==0)
    axis(0,.40) ticks(5)
    tap("start")
    dpad("down") assert(a.row==2,"idle .40 drift blocked D-pad in Pause")
    dpad("up") resume("A")
    dpad("left") assert(g.vx<0,"idle .40 drift blocked movement on resume")
    ticks(8) assert(g.vx==0)

    -- After a genuine deflection, a fresh D-pad press takes over from drift.
    axis(0,.8) ticks(1) axis(0,.4) ticks(2)
    assert(g.vx>.6,"engaged stick released too early")
    set("left",true) ticks(4) assert(g.vx<0)
    set("left",false) ticks(8)
    assert(g.vx==0,"drifting stick resumed after D-pad release")
    axis(0,.32) ticks(1)
    axis(0,.53) ticks(1) assert(g.vx>0)
    tap("start")
    axis(0,.4) ticks(1)
    dpad("down") assert(a.row==2,"drift kept the pause transition locked")
    dpad("up") resume("A")
    ticks(5) assert(g.vx==0)
    axis(0,0) ticks(1)
    tap("start")
    axis(1,.75) ticks(1) axis(1,.40) ticks(8)
    assert(a.row==2)
    dpad("down") assert(a.row==3,"D-pad could not take over a drifting menu gesture")
    dpad("down") assert(a.row==4)
    dpad("down") assert(a.row==1)
    axis(1,.76) ticks(1) assert(a.row==1,"old stick gesture rearmed without centering")
    axis(1,.40) resume("A")
    dpad("right") assert(g.vx>0)
    axis(1,0) ticks(5)
    axis(0,-.8) ticks(1) assert(g.vx<0)
    axis(0,0) ticks(5)
    -- Lose focus between input and update. The tap must not leak on return.
    set("B",true) axis(0,.9)
    love.focus(false) ticks(3) love.focus(true)
    set("B",false) axis(0,0)
    resume("start") ticks(2)
    assert(g.vx==0 and g.ground==6)
    set("left",true) set("B",true)
    H.detach() H.attach()
    axis(0,.40) ticks(3)
    resume("A") ticks(3)
    assert(g.vx==0 and a.game==g and g.ground==6 and g.fireflies==0)
    tap("B")
    assert(g.vy<0 and not g.ground and g.last==6,"fresh B lost after controller change")
    axis(0,0)
    print("PASS idle and active drift, D-pad takeover, focus, replacement controller, same climb and fresh B")
end

local function controls()
    assert(H.clips==8 and a.game.ground==1)
    H.capture("intro")
    for _,key in ipairs{"A","X","Y","B"} do
        set(key,true)
        assert(a.pad.tap[key] and a.pad.held[key],key)
        set(key,false)
        ticks(1)
        if key~="B" then assert(a.game.ground==1) end
    end
    assert(a.game.vy<0 and H.plays==1)
    H.detach()
    assert(a.mode=="pause" and not next(a.pad.held))
    H.attach()
    local y=a.game.y
    ticks(60)
    assert(a.game.y==y)
    resume("start")
    love.focus(false)
    assert(a.mode=="pause")
    love.focus(true)

    -- A sweep of either control across a diagonal gives just one choice.
    if H.stick then
        for _,v in ipairs{.18,-.31,.51,-.49,0} do axis(1,v) ticks(1) end
        assert(a.row==1)
        axis(1,.75) ticks(1)
        axis(0,.45) axis(1,.30) ticks(1)
        axis(0,0) axis(1,.64) ticks(1)
        assert(a.row==2,"X-first shallow roll repeated the menu choice")
        axis(1,.30) axis(0,.47) ticks(1)
        axis(1,.56) axis(0,0) ticks(1)
        assert(a.row==2,"Y-first shallow roll repeated the menu choice")
        axis(0,.94) ticks(1)
        axis(1,-.97) ticks(1)
        axis(0,0) axis(1,-.37) ticks(60)
        assert(a.row==2)
        axis(0,.32) axis(1,.32) ticks(1)
        axis(0,0) axis(1,.56) axis(0,.47) axis(1,.30) ticks(1)
        axis(1,.56) ticks(1)
        assert(a.row==3,"pending tap rearmed while off center")
        axis(0,0) axis(1,0) ticks(1)
        tap("up")
        assert(a.row==2)
    else
        set("down",true) set("right",true) ticks(1)
        set("down",false) set("up",true) ticks(60)
        assert(a.row==2)
        set("right",false) set("up",false)
    end
    tap("up")
    assert(a.row==1)
    tap("X")
    assert(a.meter)
    tap("Y") assert(a.data.mute)
    tap("Y") assert(not a.data.mute)
    resume("B")
    ticks(65)
    assert(a.meter.label:find("60 FPS") and a.meter.label:find("16.7 MS",1,true))
    love.update(.12)
    ticks(60)
    assert(a.meter.label:find("120 MAX"))
    tap("start") tap("X")
    assert(not a.meter)
    replay()

    -- Releasing one binding must leave the other active in either order.
    for _,other in ipairs{"dpright","d"} do
        local function hold(down)
            if other=="dpright" then set("right",down)
            elseif down then love.keypressed(nil,other,false)
            else love.keyreleased(nil,other) end
        end
        for _,first in ipairs{true,false} do
            hold(true)
            love.keypressed(nil,"right",false)
            ticks(1)
            if first then love.keyreleased(nil,"right") else hold(false) end
            assert(a.pad:move()==1,"release cancelled held Right")
            if first then hold(false) else love.keyreleased(nil,"right") end
            assert(a.pad:move()==0,"Right stuck after both releases")
        end
    end
    print("PASS Right, D-pad and D overlap in both release orders")
    replay()

    -- Engage both axes, reverse without centering, interrupt with the D-pad.
    local x=a.game.x
    axis(2,.97) axis(0,.5) ticks(15)
    assert(a.game.x==x)
    axis(0,.8) axis(1,-.95) ticks(8)
    assert(a.game.vx>0)
    set("left",true) ticks(7) assert(a.game.vx<0)
    set("left",false) ticks(7) assert(a.game.vx>0)
    axis(0,-.7) ticks(8) assert(a.game.vx<0)
    axis(1,0) axis(0,0) ticks(10)
    assert(a.game.vx==0)
    axis(0,.95) axis(0,0) ticks(1)
    assert(a.game.vx>0)
    axis(0,1) ticks(1)
    -- Still holding the horizontal stick: no choice may carry into pause.
    tap("start") tap("down") resume("A")
    axis(0,0) ticks(1)
    replay()
    drift()
    replay()
    print("PASS "..control.." ABXY, meter, sound, focus, detach/reconnect, dead zone, fast taps, D-pad takeover, diagonals")
end

local function routes()
    local g=a.game
    local start=g.age
    local screens=0
    local function climbFrame(dir,jump)
        frame(dir,jump)
        assert(g.kick==0 and g.y-g.camera>40 and g.y-g.camera<210)
        if g.last==g.route.top-1 and not g.ground and math.abs(g.vy)<.1 then
            H.capture("apex")
        end
        if g.pick==1 and g.age-g.pickAge==10 then H.capture("pickup") end
        if g.ground==141 and g.fireflies==15 then H.capture("gameplay") end
        local screen=math.floor((14400-g.y)/240)
        if screen>=screens and not g.ground and math.abs(g.vy)<.28 then
            screens=screens+1
            if g.fireflies==0 then H.capture("room"..screens)
            end
        end
    end
    Route.climb(a,climbFrame,false,g.route.top-3)
    H.capture("approach")
    Route.climb(a,climbFrame,false)
    assert(screens==60 and g.win==0 and g.fireflies==0)
    local ordinary=g.age-start
    frame(0,false) ticks(62)
    assert(g.win==63)
    tap("B")
    assert(a.game~=g and a.game.age==0 and a.game.fireflies==0)
    local plays=H.plays
    tap("select")
    assert(a.data.mute)
    g=a.game
    start=g.age
    screens=0
    Route.climb(a,climbFrame,true)
    local shortcut=g.age-start
    assert(g.win==0 and shortcut<ordinary)
    print(("PASS %s shore to beacon, ordinary %d ticks (%.2f s), shortcuts %d ticks (%.2f s)"):format(
        control,ordinary,ordinary/60,shortcut,shortcut/60))
    frame(0,true) ticks(74)
    assert(a.game==g and g.win==75 and g.fireflies==4095 and H.plays==plays,"held B replayed the climb")
    H.capture("beacon")
    set("B",false)
    tap("B")
    assert(a.data.mute and a.game.ground==1 and H.plays==plays)

    Route.climb(a,frame,true,g.route.top-1)
    g=a.game
    local fast=false
    local departure=g.age
    frame(1,true) -- jump away from the altar and miss the last pillar
    repeat
        frame(1,g.age-departure<25)
        if not fast and g.vy>=5.6 then
            fast=true
            tap("start") ticks(60) resume("start")
            frame(0,false)
        end
        assert(g.y-g.camera>=40 and g.y-g.camera<=206)
        assert(not g.ground or g.ground==g.route.top-1 or g.ground==1)
    until g.ground==1
    assert(fast and H.plays==plays)
    print(("PASS missed jump to shore in %d ticks"):format(g.age-departure))
    frame(-1,true)
    assert(g.vx<0 and g.vy<0)
    replay()
    print("PASS "..control.." 60 screens, replay, muted shortcuts, 12 fireflies, beacon, continuous fall")

    Route.climb(a,frame,false,3)
    for i=1,36 do
        frame(1,i==1)
        if a.game.wall and a.game.vy>0 then break end
    end
    assert(a.game.wall==1 and a.game.vy>0)
    H.capture("wall")
    for i=1,55 do
        frame(1,i<25)
        if i==1 then assert(a.game.vx<0 and a.game.kick>0) end
        if a.game.ground then break end
    end
    assert(a.game.ground==4)
    print("PASS "..control.." wall kick onto first pillar")
end

local function exit()
    replay()
    -- Pass the first firefly, then fall back below it and exit in midair.
    Route.climb(a,frame,false,18)
    repeat frame(1,false) until not a.game.ground
    repeat frame(-1,false) until a.game.ground
    assert(a.game.ground==15 and a.game.passed==1 and a.game.fireflies==0)
    H.capture("missed")
    frame(0,true)
    set("B",false)
    assert(a.game.last==15 and not a.game.ground)
    local dir=a.data.dir
    a.data.dir=dir.."/unavailable"
    tap("start") tap("up") tap("A")
    assert(a.mode=="failed" and not H.quit)
    H.capture("failed")
    axis(1,.75) ticks(1) axis(1,.40) ticks(1)
    assert(a.row==2)
    dpad("up") assert(a.row==1)
    axis(1,-.8) ticks(1)
    assert(a.row==1 and not H.quit,"old stick gesture selected discard")
    axis(1,0) ticks(1)
    tap("B")
    assert(a.mode=="pause" and a.row==4)
    resume("B")
    assert(a.game.last==15 and not a.game.ground and a.game.fireflies==0 and a.data.mute)
    tap("start") tap("up")
    tap("A")
    assert(a.mode=="failed")
    a.data.dir=dir
    tap("A")
    assert(H.quit and love.quit()==nil)
    print("PASS "..control.." failed write, cancel, retry, save and exit in midair")
end

local function choose()
    frame(0,false)
    tap("start") tap("down") tap("down") tap("A")
    assert(a.mode=="choose")
end

-- Ease off after six ticks of countersteering. The last four ticks of
-- descent used to erase the remaining speed before the ice took over.
local function iceLanding(from,dir,flight,hz)
    local function step(d,j) frame(d,j,hz) end
    Route.climb(a,step,false,from,hz)
    local g=a.game
    local function hold(d,n)
        for _=1,n*hz/60 do step(d,true) end
    end
    hold(0,8)
    hold(dir,flight-18)
    hold(-dir,6)
    local approach=g.vx*dir
    hold(0,4)
    assert(g.ground==from+1 and g.route.ledges[g.ground].kind=="ice")
    local x,v=g.x,g.vx*dir
    assert(v>0 and v<approach)
    tap("start") ticks(10) resume("start")
    assert(g.x==x and g.vx*dir==v)
    for _=1,hz/2 do step(0,false) end
    assert(g.ground==from+1 and g.vx==0 and (g.x-x)*dir>1)
    x=g.x
    hold(0,60)
    assert(g.ground==from+1 and g.vx==0 and g.x==x)
    replay()
end

local function climbs()
    -- Collect 1 and 2, bypass 3, then walk back down from 82.
    Route.climb(a,frame,true,49)
    Route.climb(a,frame,false,82)
    local g=a.game
    assert(g.passed==3 and g.fireflies==3)
    repeat frame(-1,false) until not g.ground
    repeat frame(1,false) until g.ground
    assert(g.ground==79)
    for i=1,20 do frame(Route.steer(g,169),false) end
    choose()
    tap("A")
    g=a.game
    assert(g.ground==79 and g.passed==3 and g.fireflies==3)
    repeat frame(Route.steer(g,259),true) until g.ground
    assert(g.ground==81 and g.x<256 and g.fireflies==7)
    local pickup=g.pickAge
    for i=1,25 do frame(Route.steer(g,259),false) end
    assert(math.abs(g.x-259)<1 and g.pickAge==pickup and g.fireflies==7)
    H.capture("third")
    choose()
    for i=2,3 do
        tap("right") tap("A")
        assert(a.data.level==i and a.game.ground==1 and a.game.fireflies==0)
        for _,hz in ipairs{30,60} do
            iceLanding(2,1,42,hz)
            if i==2 then iceLanding(32,-1,38,hz) end
        end
        for _,skip in ipairs{false,true} do
            local run=a.game
            Route.climb(a,frame,skip)
            assert(run.win==0 and run.fireflies==(skip and 4095 or 0))
            print("PASS",control,i,run.fireflies,run.age)
            if not skip then replay() end
        end
        choose()
    end
    H.capture("summits")
    assert(not love.quit())
end

-- Repeat in reverse order with two simulation ticks per input. The first
-- homecoming must work even when this run has rescued no fireflies.
local function journey()
    local function paired(dir,jump) H.frame(dir,jump,30) end
    for _,all in ipairs{false,true} do
        for level=3,1,-1 do
            tap("left") tap("A")
            assert(a.data.level==level and a.game.fireflies==0)
            if all then
                assert(a.data.lit and a.game.win)
                tap("B")
            else
                assert(not a.data.lit)
                H.capture("harbor"..level)
            end
            local g=a.game
            Route.climb(a,paired,all,nil,30)
            assert(g.win and a.data.lit and g.fireflies==(all and 4095 or 0))
            print("PASS 30 Hz",level,g.fireflies,g.age)
            for _=1,56 do paired(0,false) end
            local seen={}
            require("draw")(a,function(name) seen[name]=(seen[name] or 0)+1 end)
            assert(seen.signal==(all and 3 or 4-level) and (seen.heart~=nil)==(all or level==1))
            assert(seen.firefly==(all and 13 or 1)) -- includes tracker
            if level==1 and all then H.capture("home") end
            choose()
        end
    end
    for level=1,3 do assert(require("save").load(a.data.dir,level).lit) end
end

assert(a.mode=="choose")
if phase=="journey" then
    journey()
    H.detach() H.close()
    return
end
if phase=="restore" then
    local hz=tonumber(arg[3])
    webStatus=function() end -- Exercise browser autosave against disposable LS1 slots.
    axis(1,.65)
    for _,x in ipairs{.65,.30,.65} do
        axis(0,x) ticks(1)
        assert(a.data.level==2,"chooser repeated without neutral")
    end
    axis(0,0) axis(1,0) ticks(1)
    axis(0,-.65) ticks(1)
    axis(0,0) ticks(1)
    assert(a.data.id==81 and a.data.fireflies==3 and a.data.seq==1)
    set("A",true) set("A",false)
    love.update(1/hz)
    if hz==60 then
        for i=1,60 do
            frame(Route.steer(a.game,189),i<26)
            if a.game.ground then break end
        end
    end
    local saved=require("save").load(a.data.dir)
    assert(saved.id==(hz==60 and 82 or 81) and saved.fireflies==7 and a.game.fireflies==7)
    print("PASS chooser neutral and LS1 firefly restore at "..hz.." Hz")
    H.detach()
    H.close()
    return
end
H.capture("choose")
tap("A")
if phase=="climbs" then
    climbs()
elseif phase=="switch" then
    assert(a.game.ground==81 and a.game.fireflies==7)
    for i=2,3 do
        choose()
        tap("right") tap("A")
        assert(a.data.level==i and a.game.win and a.game.fireflies==4095)
    end
    print("PASS three independent climbs on relaunch")
elseif phase=="pictures" then
    tap("select") ticks(65)
    H.capture("intro")
    tap("start") H.capture("pause") tap("B")
    Route.climb(a,frame,true)
    frame(0,false) ticks(74)
    H.capture("beacon")
    tap("B")
    assert(a.game.ground==1 and H.plays==0)
    tap("start") tap("up") tap("A")
    assert(H.quit)
    print("PASS captions hidden, sound off, physical glyphs and positions, climb, replay, exit")
elseif phase=="resume" then
    local g=a.game
    assert(g.ground==15 and a.data.mute and g.fireflies==0 and g.passed==1)
    H.capture("reloaded")
    Route.climb(a,frame,true,18)
    assert(g.fireflies==1 and g.passed==1)
    H.capture("recovered")
    Route.climb(a,frame,false,49)
    assert(g.fireflies==1 and g.passed==2)
    tap("start") H.capture("pause") resume("B")
    Route.climb(a,frame,false)
    ticks(68)
    assert(a.game.win==68 and not love.quit() and a.quit)
    print("PASS "..control.." saved landing, fireflies, mute, completion after relaunch and host exit")
elseif phase=="won" then
    ticks(60)
    assert(a.game.win and a.data.mute and a.game.fireflies==1 and a.game.passed==12)
    H.capture("partial")
    tap("B")
    assert(a.game.ground==1 and a.game.fireflies==0 and a.game.passed==0)
    print("PASS "..control.." reloaded beacon and replay")
else
    controls()
    routes()
    exit()
end
H.detach()
H.close()
