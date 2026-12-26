local Peak=require "peak"
local Save=require "save"
local App=require "app"
local function silent() end
local function start(id,x)
    return Peak.new({id=id,x=x,berries=0})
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
        h=math.max(h,925-g.y)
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
repeat step(g,0,false,true) until g.vy>0 and g.y>912
step(g,0,true,true)
for _=1,5 do step(g,0,false,true) end
assert(g.vy<0)
for _=1,60 do step(g,0,false,true) end
assert(g.ground==1,"held jump auto-repeated")
print("PASS late press, expired grace, early press, no auto-repeat")

-- Steer back to a stick, ride the crust, then push B and steer back over it.
g=start(3,160)
for i=1,51 do step(g,i<=28 and 1 or -1,i==1,i<25) end
assert(g.ground==25)
for i=1,33 do step(g,1,i==1,i<25) end
assert(g.wall==1 and g.vy>0 and g.vy<=1.15)
step(g,1,true,true)
assert(g.vx<0 and g.vy<0 and g.kick>0)
for _=1,50 do
    step(g,1,false,true)
    if g.ground then break end
end
assert(g.ground==4)
-- A deliberately short jump only just reaches the lip on the way back.
g=start(3,150)
for i=1,66 do step(g,1,i==1 or i==38,i==1 or i>=38) end
assert(g.ground==4 and g.x<240)
print("PASS midair rescue, breadstick, slide, kick, outside-corner catch")

g=start(23,236)
local fall,fast=0,false
repeat
    step(g,1)
    assert(g.y-g.camera>=96 and g.y-g.camera<=206)
    fast=fast or g.vy>=5.6
    fall=fall+1
    assert(fall<180)
until g.ground~=23 and g.ground
assert(fast and g.ground==1)
step(g,-1,true,true)
assert(g.vx<0 and g.vy<0)
print(("PASS top roll to blanket, %d ticks, visible through terminal velocity, immediate jump"):format(fall))

local dir=assert(arg[1])
local data=Save.load(dir)
assert(not data.locked and data.id==1 and not data.mute)
local ref
for _,hz in ipairs{30,60,120} do
    local app=App.new(dir,silent)
    app.pad:button("right",true)
    app.pad:button("B",true)
    for _=1,hz/2 do app:update(1/hz) end
    ref=ref or app.game
    assert(app.game.age==30 and app.game.x==ref.x and app.game.y==ref.y)
end
for id,p in ipairs(Peak.ledges) do
    for _,x in ipairs{p.x+6,p.x+math.floor(p.w/2),p.x+p.w-6} do
        assert(Save.write(data,start(id,x)))
        local restored=App.new(dir,silent).game
        assert(restored.ground==id and restored.y==p.y)
        if id==Peak.top then assert(restored.win)
        else
            assert(restored.x==x)
            step(restored,0,true,true)
            assert(restored.vy<0 and not restored.ground)
        end
    end
end
print("PASS equal 30/60/120 Hz movement, center and both safe edges of every landmark")
data.mute=true
g=start(11,58)
g.berries=3
assert(Save.write(data,g))
step(g,1,true,true)
local reread=Save.load(dir)
assert(reread.mute and reread.berries==3 and reread.id==11 and reread.x==58)
assert(Save.write(data,start(17,260)))
assert(Save.load(dir).id==17)
local function damage(slot,s)
    local f=assert(io.open(dir.."/pat"..slot..".dat","wb"))
    assert(f:write(s))
    assert(f:close())
end
damage(0,"BP1 2 17 260 0 1 11\n")
reread=Save.load(dir)
assert(reread.id==11 and not reread.locked)
assert(Save.write(reread,start(14,150)))
damage(1,"BP2 3 21 245 0 1 0\n")
reread=Save.load(dir)
assert(reread.id==14 and reread.locked and not Save.write(reread,g))
damage(0,"")
damage(1,"BP1 3")
reread=Save.load(dir)
assert(reread.locked and not Save.write(reread,g))
local app=App.new(dir,silent)
app:pause()
app:exit()
assert(app.mode=="failed" and not app.quit)
for _,key in ipairs{"up","A"} do
    app.pad:button(key,true)
    app.pad:button(key,false)
    app:tick()
end
assert(app.quit)
print("PASS fresh, upgrade, older slot recovery, damaged pair, unknown version, explicit unsaved exit")
