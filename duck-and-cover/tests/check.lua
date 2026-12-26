local work=assert(arg[1])
package.path=work.."/cart/?.lua;duck-and-cover/tests/?.lua"
local Game,App,Save=require "game",require "app",require "save"
local maps,pilot=require "worlds",require "pilot"
local function silent() end
local function start() return Game.new("adventure",1,2,silent,131) end
local function wait(g,n) for _=1,n do g:tick({},{}) end end

-- Plant and turn with taps shorter than a simulation tick.
local g=start()
g:tick({},{egg=true,right=true})
wait(g,11)
assert(g.player.cell==17 and g.eggs[16])
g:tick({},{left=true})
assert(not g.player.to)
g:tick({},{right=true})
g:tick({},{down=true})
wait(g,22)
assert(g.player.cell==33)
wait(g,96)
assert(g.player.hp==2 and g.fire[16] and g.tiles[46]=="." and g.items[46]=="range")
g=start()
g:tick({},{egg=true,kick=true})
wait(g,10)
assert(g.eggs[18] and not g.eggs[16])
g.player.punch,g.player.cell=true,25
wait(g,3)
g:tick({},{kick=true})
assert(g.tiles[26]==".")
print("PASS buffered turn, leave egg, blocked re-entry, kick, punch and cover")

-- Breaking cover during a charge must not extend the marked danger lane.
g=start()
g.enemies={}
g:spawn(16,"c")
local crab=g.enemies[1]
crab.cd,g.player.cell=0,18
wait(g,1)
assert(crab.marks[17] and crab.marks[18] and not crab.marks[19])
g.player.cell=33
g:breakCrate(19)
wait(g,47)
assert(crab.cell==18 and not crab.to)

-- An L-shaped chain stops at intact stone and at the first crate.
g=start()
local p=g.player
for j=1,9 do for i=1,13 do g.tiles[j*15+i]="." end end
g.tiles[84],g.tiles[98]="#","+"
p.range,p.max,p.rainbow=4,3,true
for _,i in ipairs{81,83,53} do p.cell=i g:lay(p) end
p.cell=16
g.eggs[81].fuse=1
local danger=g:danger()
assert(danger[53]==1 and not danger[84] and not danger[85])
wait(g,1)
assert(g.chain==3 and p.laid==0 and not next(g.eggs))
assert(g.fire[67] and not g.fire[85] and not g.fire[128] and g.tiles[98]==".")
g=start()
for _,item in ipairs{"egg","range","speed","punch","remote","freeze","rainbow","ghost"} do
    g.items[16]=item
    wait(g,1)
end
p=g.player
assert(p.max==2 and p.range==3 and p.speed==10 and p.punch and p.remote and p.rainbow)
assert(g.frozen>0 and p.ghost>0 and g:open(46,p) and not g:open(32,p))
g:tick({},{egg=true,quack=true,remote=true})
assert(g.fire[16] and p.shield>0 and p.hp==2 and g.blocked==g.time)
p.cell,p.ghost=26,1
wait(g,1)
assert(p.ghost>0)
print("PASS chain, diagonal rays, all eight powers, shield and safe ghost expiry")

local function write(file,s)
    local f=assert(io.open(file,"wb"))
    assert(f:write(s)) assert(f:close())
end
local pond=work.."/pond"
local data=Save.load(pond)
assert(not data.locked and data.stage==1 and data.seq==0)
data.cleared,data.stage,data.hat,data.mute=6,7,3,1
assert(Save.write(data))
data.stage=4
assert(Save.write(data) and Save.load(pond).stage==4)
write(pond.."/nest0.dat","torn")
data=Save.load(pond)
assert(data.recovered and data.stage==7 and data.mute==1 and data.hat==3)
assert(Save.write(data))
write(pond.."/nest1.dat","DC2 7")
assert(Save.load(pond).locked)
write(pond.."/nest1.dat","torn")
write(pond.."/nest0.dat","")
assert(Save.load(pond).locked and not Save.write(Save.load(pond)))
local app=App.new(Save.load(work.."/missing"),silent,17)
app:exit()
assert(app.screen=="failure" and not app.quit)
app:tick({},{kick=true})
assert(app.screen=="home")
app:exit()
app.data.dir=work.."/retry"
app:tick({},{egg=true})
assert(app.quit)
print("PASS two generations, torn save, future format, locked saves and failed write retry")

-- A fresh, muted run. Let both of our eggs burn all the way down, with
-- enough time between them to see the shield-free recovery period end.
for _,mode in ipairs(App.modes) do
    local a=App.new(Save.load(work.."/retry"),function() error("sound while muted") end,130)
    a.mode,a.data.mute,a.data.rivals=mode,1,1
    a:start()
    local run=a.game
    for hit=1,2 do
        assert(run.player.hp==3-hit and run.player.safe==0 and run.player.shield==0)
        a:tick({},{egg=true})
        for _=1,131 do a:tick({},{}) end
        assert(run.fire[run.player.cell] and run.hits==hit and run.player.hp==2-hit)
        if hit==1 then
            assert(run.player.safe==150)
            for _=1,150 do a:tick({},{}) end
        end
    end
    assert(a.screen=="result" and run.state=="lost")
    a:tick({},{egg=true})
    assert(a.screen=="play" and a.game.mode==mode and a.game.player.hp==2 and a.game.hits==0)
end
print("PASS all modes, muted own eggs 2 -> 1 -> loss, 150 ticks of grace and one-button retry")

local function armChain(g)
    local duck=g.player
    duck.max=2
    g:lay(duck)
    duck.cell=18
    g:lay(duck)
    g.eggs[16].fuse=1
end

-- Both the overlap at 18 and the secondary-only ray at 33 cost one
-- heart. A rescued follower is never a damage target.
for _,cell in ipairs{18,33} do
    g=start()
    g.items[16]="nest"
    wait(g,1)
    assert(g.rescued==1)
    armChain(g)
    g.player.cell=cell
    wait(g,25)
    assert(g.chain==2 and g.fire[cell] and g.player.hp==1 and g.hits==1 and g.rescued==1)
end

-- A bubble on its last tick still absorbs a chain, including the next
-- tile's fire. It must not extend protection to a separate explosion.
g=start()
p=g.player
armChain(g)
p.shield=2
g:tick({},{left=true})
assert(g.blocked==g.time and p.hp==2 and g.chain==2)
wait(g,24)
assert(p.cell==17 and p.shield==0 and g.hits==0)
wait(g,1)
g:lay(p)
g.eggs[17].fuse=1
wait(g,1)
assert(g.hits==1 and p.hp==1)

-- In Chaos, independent eggs at 16 and 33 both reach 18. Pop both with
-- Y, or lay one at tick 900 so it pops one tick before the other.
local function crossing(early,stay)
    local round=Game.new("chaos",1,2,silent,1)
    local taps={
        [970]={quack=true,egg=early~=16,right=true}, [980]={right=true},
        [1010]={left=not stay}, [1032]={remote=true},
    }
    if early==33 then
        taps[870],taps[880],taps[890]={right=true},{right=true},{down=true}
        taps[900],taps[910],taps[920]={egg=true,up=true},{left=true},{left=true}
    else
        if early==16 then taps[900]={egg=true} end
        taps[990],taps[1000]={down=true},{egg=true,up=true}
    end
    for t=1,1032 do round:tick({},taps[t] or {}) end
    assert(round.player.shield==1 and round.blocked and round.hits==0)
    assert(round.fire[16] and round.fire[18] and round.fire[33])
    return round
end
for _,early in ipairs{false,16,33} do
    g=crossing(early)
    g:tick({},{right=true})
    assert(Game.at(g.player)==17 and g.player.shield==0 and g.hits==0)
    wait(g,4)
    assert(Game.at(g.player)==18 and g.player.hp==1 and g.player.safe==150)
    wait(g,20)
    assert(g.hits==1 and not g.fire[18])
end
g=crossing(33)
wait(g,19)
g:tick({},{right=true})
wait(g,4)
assert(Game.at(g.player)==18 and g.fire[18] and not g.fire[33] and g.hits==0)
g=crossing(nil,true) -- Shield both at the intersection, then leave it.
g:tick({},{down=true})
wait(g,24)
assert(g.player.cell==33 and g.hits==0)
print("PASS independent blasts at a crossing, both orders, shield and separate expiry")

g=start()
g:spawn(16,"b")
local bean=g.enemies[#g.enemies]
bean.wait=200
wait(g,1)
assert(g.player.hp==1 and g.hits==1 and bean.stun==80)
wait(g,149)
assert(g.player.hp==1 and g.player.safe==1)
wait(g,1)
assert(g.state=="lost" and g.hits==2)
for _,kind in ipairs{"b","c","m","f","B"} do
    g=start()
    g:spawn(16,kind)
    g.frozen=2
    wait(g,1)
    assert(g.hits==0)
    wait(g,1)
    assert(g.hits==1 and g.player.hp==1)
end
print("PASS chain, rescued peep, hostile contact, freeze, stun and grace expiry")

g=start()
for _,hp in ipairs{4,5,5} do
    g.items[16]="heart"
    wait(g,1)
    assert(g.player.hp==hp)
end
g=Game.new("survival",1,2,silent,131)
for _,hp in ipairs{3,4,5,5} do
    g.enemies={}
    wait(g,96)
    assert(g.player.hp==hp)
end
print("PASS two-heart pickups and one-heart Survival breaks restore up to five")

-- A break still has live fuses. Credit the clear before a hit or save + exit.
for _,ending in ipairs{"pause","hit"} do
    local a=App.new(Save.load(work.."/retry"),silent,17)
    a.mode,a.data.waves="survival",2
    a:start()
    local round=a.game
    round.wave,round.enemies=3,{}
    a:tick({},{})
    assert(round.interlude and a.reward==9 and a:unlocked(9))
    if ending=="pause" then
        a:tick({},{pause=true}) a:tick({},{up=true}) a:tick({},{egg=true})
        assert(a.quit)
    else
        round.player.hp=1
        round:lay(round.player)
        round.eggs[round.player.cell].fuse=1
        a:tick({},{})
        assert(a.screen=="result" and a.reward==9)
    end
    assert(Save.load(work.."/retry").waves==3)
end
print("PASS Survival hat and record on wave 3 break, exit and late hit")

-- Fresh campaign with only gameplay inputs. No state edits, skipped rooms,
-- cheats or simulated waits between stages. Exclude stationary ticks.
local active,total,moves,eggs,retries=0,0,0,0,0
local function play(a,limit)
    local run=a.game
    for _=1,limit do
        local tap=pilot(run)
        local x,y=run.position(run.player)
        if tap.left or tap.right or tap.up or tap.down then moves=moves+1 end
        if tap.egg then eggs=eggs+1 end
        a:tick({},tap)
        local u,v=run.position(run.player)
        if x~=u or y~=v then active=active+1 end
        total=total+1
        if a.screen=="result" then break end
    end
    return run
end
app=App.new(Save.load(work.."/progress"),silent,123)
for n,map in ipairs(maps) do
    assert(#map==10)
    for j=2,10 do assert(#map[j]==13) end
    app:tick({},{egg=true})
    assert(app.game.level==n and (app.game.boss~=nil)==(n%6==0))
    local run=play(app,60*120)
    if run.state=="lost" then
        app:tick({},{egg=true})
        assert(app.game.level==n and app.game.player.hp==2)
        -- Let foes walk ahead by two duck steps before taking the route again.
        local delay=2*app.game.player.speed
        for _=1,delay do app:tick({},{}) end
        total,retries=total+delay,retries+1
        run=play(app,60*120)
    end
    assert(run.state=="won" and run:unlocked() and run.rescued>0,"stage "..n)
    assert(Save.load(work.."/progress").cleared==n)
end
assert(app.data.cleared==30 and app:unlocked(7))
print(("PASS 30 stages / 5 bosses / %d retries in %.2fs of game time (%.2fs active)"):format(retries,total/60,active/60))

for rivals=1,3 do
    local battle=Game.new("battle",rivals,1,silent,17)
    assert(#battle.enemies==rivals)
    wait(battle,900)
    assert(battle.enemies[1].cell~=148 and battle.time==900)
    -- The rivals must reach and defeat a stationary player before the flood.
    wait(battle,2699)
    assert(battle.state=="lost" and battle.time<3600)
end
local function arcade(mode,seed,rivals,seconds)
    local a=App.new(Save.load(work.."/progress"),silent,seed-1)
    a.mode=mode
    a.data.rivals=rivals
    a:start()
    return play(a,60*seconds)
end
for n=1,3 do assert(arcade("battle",34,n,120).state=="won") end
assert(arcade("battle",17,3,120).state=="lost")
assert(arcade("chaos",17,1,90).state=="won")
local timeout=arcade("chaos",102,1,90)
assert(timeout.state=="lost" and timeout.time==5400 and timeout.player.hp>0)
local run=arcade("survival",17,1,1050)
assert(run.wave>=10)
local wave=run.wave
wait(run,60*120)
assert(run.state=="lost")
print(("PASS 1-3 rivals, Chaos win/loss, Survival wave %d and defeat"):format(wave))
print(("PASS %.2fs simulated / %.2fs moving / %d direction taps / %d egg inputs"):format(total/60,active/60,moves,eggs))
assert(active>=60*1800)
