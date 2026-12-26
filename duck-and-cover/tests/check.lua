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
assert(g.player.hp==4 and g.fire[16] and g.tiles[46]=="." and g.items[46]=="range")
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
assert(g.fire[16] and p.shield>0 and p.hp==4)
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
        round.fire[round.player.cell]={life=15,dir=1}
        a:tick({},{})
        assert(a.screen=="result" and a.reward==9)
    end
    assert(Save.load(work.."/retry").waves==3)
end
print("PASS Survival hat and record on wave 3 break, exit and late hit")

-- Fresh campaign with only gameplay inputs. No state edits, skipped rooms,
-- cheats or simulated waits between stages. Exclude stationary ticks.
local active,total,moves,eggs=0,0,0,0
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
        assert(app.game.level==n and app.game.player.hp==4)
        for _=1,5 do app:tick({},{}) end
        total=total+5
        run=play(app,60*120)
    end
    assert(run.state=="won" and run:unlocked() and run.rescued>0,"stage "..n)
    assert(Save.load(work.."/progress").cleared==n)
end
assert(app.data.cleared==30 and app:unlocked(7))
print(("PASS 30 stages / 5 bosses in %.2fs of game time (%.2fs active)"):format(total/60,active/60))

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
assert(arcade("chaos",34,1,90).state=="lost")
local run=arcade("survival",17,1,1050)
assert(run.wave>=10)
local wave=run.wave
wait(run,60*120)
assert(run.state=="lost")
print(("PASS 1-3 rivals, Chaos win/loss, Survival wave %d and defeat"):format(wave))
print(("PASS %.2fs simulated / %.2fs moving / %d direction taps / %d egg inputs"):format(total/60,active/60,moves,eggs))
assert(active>=60*1800)
