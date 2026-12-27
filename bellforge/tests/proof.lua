assert(os.getenv('ALSOFT_DRIVERS')=='null' and os.getenv('SDL_AUDIODRIVER')=='dummy')
local root,limit=arg[1],tonumber(arg[2])
local G,R,combat=require 'game',require 'rooms',require 'combat'
local layouts,encounters={},{}
local totals={0,0,0}
local function distinct(t)
    local n=0
    for _ in pairs(t) do n=n+1 end
    return n
end

for seed=1,limit do
    for depth=1,3 do
        local map=R.generate(seed*5179,depth)
        local seen,roster,path={},{},{}
        local function walk(id)
            if seen[id] then return end
            seen[id]=true
            local r=map[id]
            for d,n in pairs(r.links) do
                local b=map[n]
                assert(b.links[R.opposite(d)]==id and math.abs(b.x-r.x)+math.abs(b.y-r.y)==1)
                walk(n)
            end
        end
        walk(1)
        local chest=0
        for id,r in ipairs(map) do
            assert(seen[id])
            path[id]=r.x..r.y
            if r.treasure then
                chest=chest+1
                local a,b=unpack(r.offers)
                assert(#r.offers==2 and a~=b and a>=2 and a<=4 and b>=2 and b<=4)
            end
            if r.boss then assert(r.waves[1][1]==R.bosses[depth]) end
            for _,p in ipairs(r.blocks) do
                assert(math.abs(p.x-160)>22 and math.abs(p.y-129)>18)
            end
            for _,wave in ipairs(r.waves) do
                roster[#roster+1]=table.concat(wave)
                totals[depth]=totals[depth]+#wave
            end
            for d in pairs(r.links) do
                local pos=R.doors[d]
                local h={x=pos[1]+(d==4 and 16 or d==2 and -16 or 0),
                    y=pos[2]+(d==1 and 16 or d==3 and -16 or 0)}
                local sim={s={seed=seed,depth=depth},t=0,room=r,hero=h,wave=0,fx={}}
                for _=1,#r.waves do
                    sim.enemies={}
                    combat.wave(sim)
                    for _,e in ipairs(sim.enemies) do
                        assert((e.x-h.x)^2+(e.y-h.y)^2>70^2)
                        for _,b in ipairs(r.blocks) do
                            assert(math.abs(e.x-b.x)>16 or math.abs(e.y-b.y)>15)
                        end
                    end
                end
            end
        end
        assert(chest==depth+1 and map[map.goal].boss)
        layouts[table.concat(path)]=true
        encounters[table.concat(roster,'/')]=true
    end
end
assert(distinct(layouts)>=limit*2 and distinct(encounters)>=limit*2)
assert(totals[1]<totals[2] and totals[2]<totals[3])
print('maps',limit*3,'layouts',distinct(layouts),'encounters',distinct(encounters),'enemies',unpack(totals))

-- Observe state through draw, with no audio module or real save directory.
local g,dir,quit
package.loaded.view={load=function() end,draw=function(state) g=state end}
love={filesystem={createDirectory=function() end,getSaveDirectory=function() return dir end},
    event={quit=function() quit=true end}}
require 'main'
local pad={}
local function tick(dt)
    love.update(dt or 1/30)
    love.draw()
end
local function launch(name)
    dir=root..'/'..name
    quit=false
    love.load()
    tick()
    assert(g.panel=='title')
end
local function button(k,down)
    if down then love.gamepadpressed(pad,k) else love.gamepadreleased(pad,k) end
end
local function tap(k) button(k,true) button(k,false) end
local function axis(x,y)
    love.gamepadaxis(pad,'leftx',x)
    love.gamepadaxis(pad,'lefty',y)
end

-- Drive both full expeditions with only the corresponding LÖVE callbacks.
local function play(mode,run)
    local stick=mode=='stick'
    local sx,sy=0,0
    local function steer(x,y)
        if sx==x and sy==y then return end
        if stick then axis(x,y)
        else
            if sx~=x then
                if sx~=0 then button(sx<0 and 'dpleft' or 'dpright',false) end
                if x~=0 then button(x<0 and 'dpleft' or 'dpright',true) end
            end
            if sy~=y then
                if sy~=0 then button(sy<0 and 'dpup' or 'dpdown',false) end
                if y~=0 then button(y<0 and 'dpup' or 'dpdown',true) end
            end
        end
        sx,sy=x,y
    end
    local function selectStep(delta) steer(0,delta) steer(0,0) end
    launch(mode..run)
    if stick then
        axis(.31,0) tick() assert(g.cursor==1)
        axis(.83,0) axis(.83,1) axis(0,1) assert(g.cursor==2)
        axis(0,0) axis(0,-1) axis(0,0) assert(g.cursor==1)
    end
    tap('b') tick()
    assert(not g.panel and not g.warning and g.hero.swing<=0)
    tap('back') tick() assert(g.s.mute)
    steer(1,0) steer(0,0) tick()
    assert(g.hero.x>48)
    steer(1,1) tick() assert(g.dx==1 and g.dy==1)
    steer(0,-1) tick() assert(g.dx==0 and g.dy==-1)
    steer(0,0) tap('a') tick() assert(g.hero.roll>0 and g.hero.safe>0)
    tap('start') tick()
    local t=g.t
    for _=1,20 do tick() end
    assert(g.panel=='pause' and g.t==t)
    if not stick then
        -- Touch sends left, then down, and can release before the next tick.
        steer(-1,1) steer(0,0) tick()
        assert(G.options(g)[g.cursor]=='RETRY DESCENT')
        selectStep(-1)
    end
    steer(-1,-1) tick()
    assert(G.options(g)[g.cursor]=='SAVE AND EXIT')
    steer(0,0)
    tap('a') tick()
    love.joystickremoved(pad) tick()
    assert(g.panel=='pause')
    pad={isGamepad=function() return true end,
        getGamepadAxis=function(_,name) return name=='leftx' and .85 or 0 end}
    love.joystickadded(pad)
    if stick then
        axis(.85,0) tick() assert(g.cursor==1)
        axis(0,0)
    end
    selectStep(1) tap('b') tick()
    assert(g.s.room==1 and not g.panel)
    for _=1,2800 do
        tick()
        if g.panel then break end
    end
    assert(g.panel=='lost')
    tap('b') tick()
    assert(g.hero.hp==g.hero.max and not g.panel)
    local pattern={}
    local slashing=false
    local function hold(v)
        if slashing~=v then button('b',v) slashing=v end
    end
    local function sign(v) return math.abs(v)<1.5 and 0 or v>0 and 1 or -1 end
    local last,stall,reloads,retries,rolls=0,0,0,0,0
    for frame=1,108000 do
        if g.panel then
            steer(0,0) hold(false)
            if g.panel=='victory' then
                assert(g.s.depth==4 and reloads==3 and rolls>0)
                for _,boss in ipairs(R.bosses) do assert(distinct(pattern[boss])>=2,boss) end
                print(mode,'victory seconds',math.floor(frame/30),'retries',retries,'rolls',rolls)
                for _=1,5 do tap('b') tick() end
                assert(g.panel=='victory' and g.s.depth==4)
                selectStep(-1) tap('b') tick() assert(quit)
                launch(mode..run) tap('b') tick() assert(g.panel=='victory')
                selectStep(1) tap('b') tick() assert(g.panel=='new')
                tap('b') tick() assert(g.panel=='victory')
                selectStep(1) tap('b') tick() selectStep(1) tap('b') tick()
                assert(g.s.depth==1 and g.s.room==1 and g.s.mute)
                return frame/30
            end
            if g.panel=='lost' then retries=retries+1 end
            if g.panel=='bell' then assert(g.hero.hp==g.hero.max) end
            if g.panel=='treasure' then
                local marks=g.s.marks
                for _=1,5 do tap('b') tick() end
                assert(g.panel=='treasure' and g.s.marks==marks)
                selectStep(g.room.offers[2]==2 and -1 or 1)
            end
            tap('b')
        else
            local h,r=g.hero,g.room
            if g.s.room==2 and reloads<g.s.depth then
                steer(0,0) hold(false)
                local seed,depth,marks=g.s.seed,g.s.depth,g.s.marks
                tap('start') tick() selectStep(-1) tap('b') tick() assert(quit)
                launch(mode..run)
                assert(not g.warning and g.s.room==2 and g.s.seed==seed and g.s.depth==depth and g.s.mute and g.s.marks==marks)
                tap('b') tick()
                reloads=reloads+1
                if depth==2 then
                    local base=g.s.base
                    tap('start') tick() selectStep(1) tap('b') tick()
                    assert(g.s.seed==seed and g.s.room==1 and g.s.depth==2 and g.s.base==base)
                    assert(g.hero.hp==g.hero.max and not g.s.marks:find('[^0]'))
                end
                h,r=g.hero,g.room
            end
            local tx,ty=160,129
            local near=1e6
            for _,e in ipairs(g.enemies) do
                local dist=(e.x-h.x)^2+(e.y-h.y)^2
                if dist<near then near,tx,ty=dist,e.x,e.y end
                if e.big and e.wind then
                    pattern[e.kind]=pattern[e.kind] or {}
                    pattern[e.kind][e.action]=true
                    if e.wind<.13 and h.rollCD<=0 then tap('a') rolls=rolls+1 end
                end
            end
            hold(not g.clear)
            if r.boss and g.clear and g.t>=g.reveal and (h.x-160)^2+(h.y-129)^2<30^2 then tap('b') end
            if g.clear and not r.boss then
                local nextId=r.id+1
                for _,id in pairs(r.links) do
                    if r.treasure or g.map[id].treasure and g.s.marks:sub(id,id)=='0' then nextId=id break end
                end
                for d,id in pairs(r.links) do
                    if id==nextId then
                        local door=R.doors[d]
                        if d%2==0 and math.abs(h.y-129)<8 or d%2==1 and math.abs(h.x-160)<8 then
                            tx,ty=door[1]*1.1-16,door[2]*1.1-12.9
                        end
                    end
                end
            elseif near<25^2 then tx,ty=h.x,h.y end
            local dx,dy=sign(tx-h.x),sign(ty-h.y)
            if g.s.room~=last then last,stall=g.s.room,0 else stall=stall+1 end
            -- Vary the approach to ranged enemies behind pillars.
            if stall%180>130 then dx,dy=sign(160-h.x),sign(129-h.y)
            elseif near<1e6 and stall%360>=180 and math.abs(tx-h.x)>8 then dy=0 end
            assert(stall<4500,table.concat({mode,g.s.seed,g.s.depth,g.s.room,h.x,h.y,tx,ty,#g.enemies,retries},' '))
            steer(dx,dy)
        end
        tick()
        assert(not g.warning)
    end
    error('victory timed out')
end
-- A roll hits both overlapping targets once, misses a bystander and
-- becomes eligible again on the next roll. A swing has its own hit ID.
local function damage(base,sword,hearts,roll)
    local state=G.new()
    G.press(state,'slash')
    local h=state.hero
    assert(h.hp==4 and h.max==4)
    state.s.base=base
    G.pause(state)
    G.press(state,'down')
    G.press(state,'slash')
    h=state.hero
    assert(h.hp==hearts and h.max==hearts and h.power==sword and h.rollPower==roll)
    local a,b=unpack(state.enemies)
    a.x,a.y,b.x,b.y=68,129,80,129
    a.hp,b.hp,a.cd,b.cd=100,100,10,10
    local c={x=75,y=149,r=7,hp=100,stun=10,flash=0,cd=10}
    state.enemies[3]=c
    h.face=0
    G.press(state,'roll')
    G.update(state,.3)
    assert(a.hp==100-roll and b.hp==100-roll and c.hp==100 and h.x>85)
    G.update(state,.45)
    h.face=math.pi
    G.press(state,'roll')
    G.update(state,.3)
    assert(a.hp==100-2*roll and b.hp==a.hp and c.hp==100)
    h.face=math.pi
    G.press(state,'slash')
    G.update(state,.25)
    assert(a.hp==100-2*roll-sword and h.reach==30)
end
damage('-',2,4,1)
damage('-234',3,5,2)
damage('-222222222',11,4,1)
damage('-333333333',2,13,1)
damage('-444444444',2,4,10)

-- A fight rewards only the final wave. Check missing hearts, full
-- health and reloading the same cleared room.
for _,hp in ipairs{1,3,4} do
    local state=G.new{depth=1,seed=1,room=2,entry=4,hp=hp,mute=true,
        base='-',marks='100000000000'}
    G.press(state,'slash')
    while not state.clear do
        assert(state.hero.hp==hp)
        state.enemies={}
        G.update(state,.8)
    end
    local expected=math.min(4,hp+1)
    assert(state.hero.hp==expected and state.s.hp==expected)
    state=G.new(state.s)
    G.press(state,'slash')
    G.update(state,1)
    assert(state.clear and state.hero.hp==expected)
end

-- Gifts preserve existing wounds, including at a single remaining heart.
for _,case in ipairs{
    {1,'dpdown',3,4,1,'tap'}, {1,'dpup',2,5,1,'hold'},
    {2,'dpdown',2,4,2,'pad'}, {1,'dpdown',3,4,1,'mixed'},
} do
    local seed,step,power,max,roll,mode=unpack(case)
    local map=R.generate(seed,1)
    local store=require('save').new(root..'/gift/forge')
    store.read()
    assert(store.write({s={depth=1,seed=seed,room=#map,entry=next(map[#map].links),hp=1,mute=true,
        base='-',marks=string.rep('1',map.goal-1)..'000'}}))
    launch('gift')
    tap('b') tick()
    local h=g.hero
    h.x,h.y=160,129
    love.keypressed('c') tick()
    assert(g.panel=='treasure' and g.cursor==0 and h.serial==1)
    -- In the mixed case, confirm on the pad with C still held before the next update.
    if mode~='mixed' then love.keyreleased('c') tick() end
    tap(step)
    local other={}
    love.gamepadpressed(other,'b') love.gamepadreleased(other,'b')
    -- The launcher maps zero-based button 3 to b. LÖVE raw buttons start at 1.
    if love.joystickpressed then love.joystickpressed(pad,4) end
    assert(g.panel=='treasure')
    local mapped=mode=='pad' or mode=='mixed'
    local function confirm(down)
        if mapped then button('b',down)
        elseif down then love.keypressed('c') else love.keyreleased('c') end
    end
    confirm(true)
    if mode=='tap' then confirm(false) end
    assert(g.clear and not g.panel)
    assert(h.power==power and h.max==max and h.rollPower==roll)
    assert(h.hp==max-3 and g.s.hp==h.hp)
    local function idle()
        assert(h.swing<=0 and h.serial==1 and g.slash<=0 and not g.hold and not g.roll,mode)
    end
    idle()
    if mode~='tap' then
        confirm(true)
        if love.joystickpressed then love.joystickpressed(pad,4) end
        for _=1,24 do tick() idle() end
        tap('start') tick() assert(g.panel=='pause')
        tap('start') tick() assert(not g.panel) idle()
        confirm(false)
        if mode=='mixed' then love.keyreleased('c') end
    end
    if love.joystickreleased then love.joystickreleased(pad,4) end
    tick() idle()
    confirm(true) tick()
    assert(h.swing>0 and h.serial==2)
    for _=1,12 do tick() end
    assert(h.serial==3)
    confirm(false)
    launch('gift')
    tap('b') tap('b') tick(.1)
    assert(not g.warning and g.clear and not g.panel and g.hero.hp==h.hp)
end
print('one-time fight healing, depleted gifts, confirmation and held attack passed')

-- A dormant vent must give a new warning before dealing damage.
local ventRoom=G.new{depth=2,seed=12,room=2,entry=4,hp=4,mute=true,
    base='-',marks='1'..string.rep('0',#R.generate(12,2)-1)}
G.press(ventRoom,'slash')
local vent=ventRoom.room.vents[1]
ventRoom.hero.x,ventRoom.hero.y=vent.x,vent.y
ventRoom.t,ventRoom.enemies=1.6,{}
while ventRoom.wave==1 do G.update(ventRoom,1/60) end
local warned=0
for _=1,180 do
    G.update(ventRoom,1/60)
    if vent.phase>2.65 then break end
    if vent.phase>1.85 then warned=warned+1 end
end
assert(warned>=40 and vent.phase>2.65 and ventRoom.hero.hp==3)

-- End a wave during active flames and inspect the first frame of the next.
local restart=G.new{depth=2,seed=2,room=2,entry=4,hp=4,mute=true,
    base='-',marks='1'..string.rep('0',#R.generate(2,2)-1)}
G.press(restart,'slash')
restart.t=2.8
G.update(restart,1/60)
assert(restart.room.vents[1].phase>2.65)
restart.enemies={}
combat.wave(restart)
assert(restart.room.vents[1].phase<1.85)

-- Clearing a guardian at the gate shouldn't move an idle knight. Walk out
-- deliberately, then check that reloading doesn't repeat the reward.
local map=R.generate(49,3)
local cleared=G.new{depth=3,seed=49,room=map.goal,entry=4,hp=1,mute=true,
    base='-',marks=string.rep('1',map.goal-1)..string.rep('0',#map-map.goal+1)}
G.press(cleared,'slash')
cleared.enemies={}
cleared.hero.x=22
G.update(cleared,.3)
assert(cleared.clear and cleared.room.boss)
cleared.hero.x=160
assert(not G.canRing(cleared))
G.press(cleared,'slash')
assert(cleared.s.depth==3)
G.update(cleared,.5)
assert(G.canRing(cleared))
cleared.hero.x=22
cleared.dx=-1
G.update(cleared,.3)
assert(cleared.s.room==map.goal-1 and cleared.hero.hp==2)
local checkpoint=require('save').new(root..'/return/forge')
assert(checkpoint.write(cleared))
local saved,bad=require('save').new(root..'/return/forge').read()
assert(saved and not bad)
local restored=G.new(saved)
G.press(restored,'slash')
restored.dx=1
G.update(restored,.3)
assert(restored.room.boss and restored.clear and #restored.enemies==0 and restored.hero.hp==2)
print('vent warning and guardian backtracking passed')

-- Force the full pattern cycle in each guardian arena. The knight stands
-- still for this check, so keeping the shield up isolates attack timing.
for d,boss in ipairs(R.bosses) do
    local map=R.generate(125,d)
    local room=map[map.goal]
    local state=G.new{depth=d,room=room.id,entry=4,marks=string.rep('0',#map),
        base='-',hp=4,seed=125,mute=true}
    G.press(state,'slash')
    local enemy=state.enemies[1]
    local actions={}
    state.hero.safe=20
    for _=1,900 do
        G.update(state,1/60)
        if enemy.wind then actions[enemy.action]=true end
    end
    assert(enemy.kind==boss and state.hero.hp==4)
    if d==1 then assert(actions.rush and actions.slam and actions.fan)
    elseif d==2 then assert(actions.fan and actions.rain and actions.nova and actions.rush)
    else assert(actions.slam and actions.nova and actions.rain and actions.rush) end
end
local function impact(roll)
    local state=G.new()
    G.press(state,'slash')
    state.hero.safe=0
    state.blasts={{x=state.hero.x,y=state.hero.y,r=43,t=.08}}
    if roll then G.press(state,'roll') end
    G.update(state,.05)
    assert(state.hero.hp==4)
    G.update(state,.05)
    return state.hero.hp
end
assert(impact(false)==3 and impact(true)==4)
print('guardian cycles, damage delay and roll immunity passed')
local realTime=os.time
for i,mode in ipairs{'pad','stick'} do
    local elapsed=0
    for run=1,4 do
        os.time=function() return (i==1 and 19031224 or 12251988)+7117*(run-1) end
        elapsed=elapsed+play(mode,run)
    end
    print(mode,'simulated seconds',math.floor(elapsed))
end
os.time=realTime

-- Keep every byte of the valid fallback and the suspect slot. Exercise
-- failures both on explicit save-and-exit and via the window close callback.
local function bytes(path)
    local f=assert(io.open(path,'rb'))
    local data=f:read('*a')
    f:close()
    return data
end
local function write(path,raw)
    local f=assert(io.open(path,'wb'))
    assert(f:write(raw))
    assert(f:close())
end
local function key(k)
    love.keypressed(k,nil,false)
    love.keyreleased(k)
    tick()
end
-- Frozen pre-upgrade records with gifts on previous and current floors.
local first=root..'/legacy/forge/bell1.sav'
local second=root..'/legacy/forge/bell0.sav'
write(first,'BF1 1 3 1 42 1 0 1 85 -234 111111111111111111114342#480999501\n')
launch('legacy')
assert(not g.warning and g.hero.hp==1)
local legacy='BF1 1 3 1 42 1 0 9 85 -234 111111111111111111114342#967920471\n'
write(first,legacy)
launch('legacy')
assert(not g.warning and g.s.mute and g.s.depth==3 and g.s.seed==42)
assert(g.hero.hp==5 and g.hero.max==6 and g.hero.power==4 and g.hero.rollPower==4)
key('m')
assert(bytes(first)==legacy and bytes(second):match('^BF2 2 '))
launch('legacy')
assert(not g.warning and not g.s.mute and g.hero.hp==5 and g.s.base=='-234')
write(first,'BF1 1 3 1 42 1 0 20 85 -234 111111111111111111114342#1476144289\n')
launch('legacy')
assert(g.readonly and g.s.seed==42)

launch('backup')
key('return')
first=dir..'/forge/bell1.sav'
second=dir..'/forge/bell0.sav'
local fallback=bytes(first)
assert(fallback:match('^BF2 '))
local seed=g.s.seed
key('m')
local latest=bytes(second)
assert(g.s.mute)
write(first..'.tmp','unfinished')
launch('backup')
assert(g.s.seed==seed and g.s.mute and not g.warning)
key('c')
key('d') assert(g.hero.x>48)
key('space') assert(g.hero.swing>0)
key('z') assert(g.hero.roll>0)
key('escape') assert(g.panel=='pause')
key('up') key('c') assert(quit and not g.warning)
write(first,fallback)
for _,bad in ipairs{latest:sub(1,-5),'BF2 4 3 0#11\n','',string.rep('1',400)} do
    write(second,bad)
    launch('backup')
    assert(g.warning and g.readonly and g.s.seed==seed and not g.s.mute)
    tap('b') tick()
    assert(love.quit() and not quit and g.panel=='leave')
    tap('a') tick() assert(g.panel=='pause')
    tap('dpup') tap('b') tick() assert(g.panel=='leave' and not quit)
    tap('dpdown') tap('b') tick() assert(quit)
    assert(bytes(first)==fallback and bytes(second)==bad)
end
launch('unreadable')
assert(g.readonly and g.warning)
launch('failure')
tap('b') tick()
assert(g.warning and not g.readonly)
tap('start') tap('dpup') tap('b')
love.focus(false)
tick()
assert(not quit and g.panel=='leave')
tap('a') tick()
tap('dpup') tap('b')
assert(love.quit() and not quit and g.panel=='leave')
tap('a') tick()
assert(g.panel=='pause')
assert(os.remove(dir..'/forge/bell1.sav.tmp'))
tap('dpup') tap('b') tick()
assert(quit and not g.warning)
launch('failure')
assert(g.s.seed>0 and not g.warning)
print('keyboard, backup, temporary file, malformed and unreadable slots, failed write and retry passed')
