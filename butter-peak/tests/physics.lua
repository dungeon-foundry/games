local Peak=require "peak"
local Save=require "save"
local App=require "app"
local function silent() end
local function start(id,x)
    return Peak.new({id=id,x=x,berries=0,passed=Peak.routes[1].ledges[id].passed})
end
local function step(g,dir,press,hold)
    Peak.tick(g,dir,press,hold,silent)
end

-- Tap (even press+release between ticks), graduated hold, braking and carry.
local function height(held)
    local g=start(1,27)
    local h=0
    for i=1,60 do
        step(g,0,i==1,i<=held)
        h=math.max(h,Peak.routes[1].ledges[1].y-g.y)
    end
    assert(g.ground==1)
    return h
end
local low,mid,high=height(0),height(4),height(30)
assert(low>23 and low<mid and mid<high and high>=59 and high<61)
local g=start(2,65)
for _=1,8 do step(g,1) end
assert(g.vx<2.65)
step(g,1)
assert(g.vx==2.65)
for _=1,5 do step(g,0) end
assert(g.vx==0)
for _=1,9 do step(g,1) end
step(g,0,true,true)
assert(g.vx>2.4 and g.vy<0)
for _=1,9 do step(g,-1,false,true) end
assert(g.vx<0)
print(("PASS height %.1f / %.1f / %.1f, 9-tick run, 5-tick brake, carry and air reversal"):format(low,mid,high))

local function walkOff()
    local state=start(2,121)
    repeat step(state,1) until not state.ground
    return state
end
g=walkOff()
for _=1,4 do step(g,1) end
step(g,1,true,true)
assert(g.vy< -4)
g=walkOff()
for _=1,7 do step(g,1) end
step(g,1,true,true)
assert(g.vy>0)
g=start(1,27)
step(g,0,true,true)
repeat step(g,0,false,true) until g.vy>0 and g.y>Peak.routes[1].ledges[1].y-13
step(g,0,true,true)
for _=1,5 do step(g,0,false,true) end
assert(g.vy<0)
for _=1,60 do step(g,0,false,true) end
assert(g.ground==1,"held jump auto-repeated")
print("PASS late press, expired grace, early press, no auto-repeat")

-- A tap comes up short. Slide, kick away, then steer back over the lip.
g=start(3,161)
for i=1,27 do step(g,1,i==1,false) end
assert(g.wall==1 and g.vy>0 and g.vy<=1.15)
step(g,1,true,true)
assert(g.vx<0 and g.vy<0 and g.kick>0)
for _=1,50 do
    step(g,1,false,true)
    if g.ground then break end
end
assert(g.ground==4)
print("PASS slide, kick and return to the pillar")

-- Changing direction during a long fall can still save the climb.
g=start(Peak.routes[1].top-1,244)
repeat step(g,1) until g.y>5000
repeat step(g,-1) until g.ground
assert(g.y<5300 and g.ground>1)
step(g,0,true,true)
assert(g.vy<0)
print("PASS mid-fall recovery and immediate jump")

-- Compare the same full jump from rest at the center and facing edge.
-- Keep simulating past the platform height so a late lip catch counts.
local narrow=0
for id,p in ipairs(Peak.routes[1].ledges) do
    if p.w<=24 and not p.berry then
        local from=id-1
        local t=Peak.routes[1].ledges[from]
        local x=t.x+t.w/2
        local dir=p.x+p.w/2>x and 1 or -1
        local function lands(state)
            for i=1,50 do
                step(state,dir,i==1,true)
                if state.ground then break end
            end
            return state.ground==id
        end
        assert(not lands(start(from,x)),"center jump reached "..id)
        assert(lands(start(from,x+dir*t.w/2)),"edge jump missed "..id)
        local hits=0
        for delay=1,20 do
            local state=start(from,x)
            for _=1,delay do step(state,dir) end
            if not state.ground then break end
            local hit=lands(state)
            if id==325 then assert(hit==(delay>=10 and delay<=17),"screen 51 lip catch") end
            if hit then hits=hits+1 end
        end
        assert(hits>=5,"tight takeoff at "..id)
        narrow=narrow+1
        assert(t.y-Peak.routes[1].ledges[id+1].y>high,"skippable stone "..id)
    end
end
assert(narrow==15)
print("PASS 15 narrow jumps from rest: center misses, edge lands, 5+ moving takeoffs")

-- Bound work independently of the length of the climb.
local function busiest(span)
    local max=0
    for y=0,14400 do
        local first=Peak.routes[1].near(y)
        local id=first
        while id<=#Peak.routes[1].terrain and Peak.routes[1].terrain[id].y>=y-span do id=id+1 end
        max=math.max(max,id-first)
    end
    return max
end
local collision,visible=busiest(66),busiest(394)
assert(collision<=6 and visible<=18)
print(("PASS at most %d collision and %d render candidates"):format(collision,visible))

local dir=assert(arg[1])
local data=Save.load(dir)
assert(not data.locked and data.id==1 and not data.mute)
local ref
for _,hz in ipairs{30,60,120} do
    local app=App.new(dir,silent)
    app.pad:button("A",true)
    app:tick()
    app.pad:button("right",true)
    app.pad:button("B",true)
    for _=1,hz/2 do app:update(1/hz) end
    ref=ref or app.game
    assert(app.game.age==30 and app.game.x==ref.x and app.game.y==ref.y)
end
for id,p in ipairs(Peak.routes[1].ledges) do
    for _,x in ipairs{p.x+6,p.x+math.floor(p.w/2),p.x+p.w-6} do
        -- Write the original id even for old saves on newly cracked stone.
        assert(Save.write(data,{last=id,safeX=x,berries=0,passed=p.passed}))
        local restored=Peak.new(Save.load(dir))
        assert(restored.ground==id and restored.y==p.y)
        if id==Peak.routes[1].top then assert(restored.win)
        else
            assert(restored.x==x)
            if p.crack then assert(restored.last==id-1 and Peak.crackAge(restored,p)==0) end
            step(restored,0,true,true)
            assert(restored.vy<0 and not restored.ground)
        end
    end
end
local oldCenters={30,269,287,273,270,47,32,40,256,273,38,34}
for id,p in ipairs(Peak.routes[1].ledges) do
    if p.berry then
        for offset=-2,2 do
            local x=oldCenters[p.berry]+offset
            assert(Save.write(data,{last=id,safeX=x,passed=12,berries=4095}))
            local old=Save.load(dir)
            assert(old.id==id and math.abs(old.x-p.x-8)<=2 and old.berries==4095 and old.passed==12)
        end
    end
end
print("PASS equal 30/60/120 Hz movement, center and both safe edges of every landmark")
data.mute=true
g=start(11,163)
g.berries=3
assert(Save.write(data,g))
step(g,1,true,true)
local reread=Save.load(dir)
assert(reread.mute and reread.berries==3 and reread.id==11 and reread.x==163)
assert(Save.write(data,start(17,30)))
assert(Save.load(dir).id==17)
local function damage(slot,s)
    local f=assert(io.open(dir.."/summit"..slot..".dat","wb"))
    assert(f:write(s))
    assert(f:close())
end
damage(data.seq%2,"BP3 2 17 260 0 1 11\n")
reread=Save.load(dir)
assert(reread.id==11 and not reread.locked)
assert(Save.write(reread,start(14,80)))
damage((reread.seq+1)%2,"BP4 3 21 245 0 1 0\n")
reread=Save.load(dir)
assert(reread.id==14 and reread.locked and not Save.write(reread,g))
damage(0,"")
damage(1,"BP3 3")
reread=Save.load(dir)
assert(reread.locked and not Save.write(reread,g))
local app=App.new(dir,silent)
app.pad:button("A",true)
app:tick()
app:pause()
app:exit()
assert(app.mode=="failed" and not app.quit)
for _,key in ipairs{"up","A"} do
    app.pad:button(key,true)
    app.pad:button(key,false)
    app:tick()
end
assert(app.quit)
print("PASS fresh, older slot recovery, damaged pair, unknown version, explicit unsaved exit")
