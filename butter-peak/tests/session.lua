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
    local x,y,age,last,safeX,berries=g.x,g.y,g.age,g.last,g.safeX,g.berries
    assert(a.mode=="pause" and (key~="A" or a.row==1),"resume would choose a different action")
    tap(key)
    assert(a.mode=="play" and a.game==g and g.x==x and g.y==y and g.age==age
        and g.last==last and g.safeX==safeX and g.berries==berries,"resume replaced or advanced the climb")
end

local function drift()
    -- Start with real progress, then keep the stick off center across screens.
    Route.climb(a,frame,true,6)
    frame(0,false) ticks(6)
    local g=a.game
    assert(g.ground==6 and g.berries==0 and g.vx==0)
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
    assert(g.vx==0 and a.game==g and g.ground==6 and g.berries==0)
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
        if g.last==Peak.top-1 and not g.ground and math.abs(g.vy)<.1 then
            H.capture("apex")
        end
        local screen=math.floor((14400-g.y)/240)
        if screen>=screens and not g.ground and math.abs(g.vy)<.28 then
            screens=screens+1
            if g.berries==0 then H.capture("room"..screens)
            elseif screens==24 then H.capture("gameplay") end
        end
    end
    Route.climb(a,climbFrame,false,Peak.top-3)
    H.capture("approach")
    Route.climb(a,climbFrame,false)
    assert(screens==60 and g.win==0 and g.berries==0)
    local ordinary=g.age-start
    frame(0,false) ticks(62)
    assert(g.win==63)
    tap("B")
    assert(a.game~=g and a.game.age==0 and a.game.berries==0)
    local plays=H.plays
    tap("select")
    assert(a.data.mute)
    g=a.game
    start=g.age
    screens=0
    Route.climb(a,climbFrame,true)
    local shortcut=g.age-start
    assert(g.win==0 and shortcut<ordinary)
    print(("PASS %s shore to sun, ordinary %d ticks (%.2f s), shortcuts %d ticks (%.2f s)"):format(
        control,ordinary,ordinary/60,shortcut,shortcut/60))
    frame(0,true) ticks(74)
    assert(a.game==g and g.win==75 and g.berries==4095 and H.plays==plays,"held B replayed the climb")
    H.capture("smile")
    set("B",false)
    tap("B")
    assert(a.data.mute and a.game.ground==1 and H.plays==plays)

    Route.climb(a,frame,true,Peak.top-1)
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
        assert(not g.ground or g.ground==Peak.top-1 or g.ground==1)
    until g.ground==1
    assert(fast and H.plays==plays)
    print(("PASS missed jump to shore in %d ticks"):format(g.age-departure))
    frame(-1,true)
    assert(g.vx<0 and g.vy<0)
    replay()
    print("PASS "..control.." 60 screens, replay, muted shortcuts, 12 berries, smile, continuous fall")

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
    -- Pass the first berry, then fall back below it and exit in midair.
    Route.climb(a,frame,false,18)
    repeat frame(1,false) until not a.game.ground
    repeat frame(-1,false) until a.game.ground
    assert(a.game.ground==15 and a.game.passed==1 and a.game.berries==0)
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
    assert(a.mode=="pause" and a.row==3)
    resume("B")
    assert(a.game.last==15 and not a.game.ground and a.game.berries==0 and a.data.mute)
    tap("start") tap("up")
    tap("A")
    assert(a.mode=="failed")
    a.data.dir=dir
    tap("A")
    assert(H.quit and love.quit()==nil)
    print("PASS "..control.." failed write, cancel, retry, save and exit in midair")
end

if phase=="pictures" then
    tap("select") ticks(65)
    H.capture("intro")
    tap("start") H.capture("pause") tap("B")
    Route.climb(a,frame,true)
    frame(0,false) ticks(74)
    H.capture("smile")
    tap("B")
    assert(a.game.ground==1 and H.plays==0)
    tap("start") tap("up") tap("A")
    assert(H.quit)
    print("PASS captions hidden, sound off, physical glyphs and positions, climb, replay, exit")
elseif phase=="resume" then
    local g=a.game
    assert(g.ground==15 and a.data.mute and g.berries==0 and g.passed==1)
    H.capture("reloaded")
    Route.climb(a,frame,true,18)
    assert(g.berries==1 and g.passed==1)
    H.capture("recovered")
    Route.climb(a,frame,false,49)
    assert(g.berries==1 and g.passed==2)
    tap("start") H.capture("pause") resume("B")
    Route.climb(a,frame,false)
    ticks(68)
    assert(a.game.win==68 and not love.quit() and a.quit)
    print("PASS "..control.." saved landing, berries, mute, completion after relaunch and host exit")
elseif phase=="won" then
    ticks(60)
    assert(a.game.win and a.data.mute and a.game.berries==1 and a.game.passed==12)
    H.capture("partial")
    tap("B")
    assert(a.game.ground==1 and a.game.berries==0 and a.game.passed==0)
    print("PASS "..control.." reloaded smile and replay")
else
    controls()
    routes()
    exit()
end
H.detach()
H.close()
