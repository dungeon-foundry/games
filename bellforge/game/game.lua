local rooms=require 'rooms'
local combat=require 'combat'
local sound=require 'sound'
local G={}
local function menu(g,name)
    -- A sword swing can open these menus. Require a direction before A.
    g.panel=name
    g.cursor=(name=='treasure' or name=='victory') and 0 or 1
    g.roll,g.slash,g.hold=false,0,false
end

function G.options(g)
    if g.panel=='title' then
        if g.s.seed==0 then return {'PLAY','EXIT'} end
        return {g.s.depth==4 and 'ENDING' or 'CONTINUE','NEW RUN','SAVE AND EXIT'}
    elseif g.panel=='pause' then return {'RESUME','RETRY DESCENT','NEW RUN','SAVE AND EXIT'}
    elseif g.panel=='lost' then return {'TRY ROOM','RETRY DESCENT','SAVE AND EXIT'}
    elseif g.panel=='new' then return {'CANCEL','NEW RUN'}
    elseif g.panel=='leave' then return {'CANCEL','LEAVE UNSAVED'}
    elseif g.panel=='victory' then return {'NEW RUN','SAVE AND EXIT'}
    elseif g.panel=='bell' then return {'DESCEND'}
    elseif g.panel=='treasure' then
        local names={'','SWORD','HEART','ROLL'}
        return {names[g.room.offers[1]],names[g.room.offers[2]]}
    end
end

local function count(str,key)
    local _,n=str:gsub(key,'')
    return n
end
function G.maxHearts(items)
    return 4+count(items,'3')
end
local function equip(g)
    local items=g.s.base..g.s.marks
    local h=g.hero
    h.max=G.maxHearts(items)
    h.power=2+count(items,'2')
    h.reach=30
    h.rollPower=1+count(items,'4')
end
local function enter(g,id,entry)
    local s=g.s
    s.room,s.entry=id,entry
    g.room=g.map[id]
    local door=rooms.doors[entry]
    local x,y=48,129
    if door then
        x=door[1]+(entry==4 and 16 or entry==2 and -16 or 0)
        y=door[2]+(entry==1 and 16 or entry==3 and -16 or 0)
    end
    g.hero={x=x,y=y,r=6,hp=s.hp,face=math.atan2(129-y,160-x),
        safe=.65,rollCD=0,roll=0,flash=0,reload=0,swing=0,serial=0}
    equip(g)
    g.t,g.shake,g.freeze,g.wave=0,0,0,0
    g.enemies,g.fx,g.bullets,g.blasts={},{},{},{}
    g.nextWave,g.reveal=nil,0
    g.clear=s.marks:sub(id,id)~='0'
    if not g.clear and not g.room.treasure then combat.wave(g) end
    menu(g,nil)
end
local function descent(g)
    local s=g.s
    g.map=rooms.generate(s.seed,s.depth)
    s.marks=string.rep('0',#g.map)
    s.hp=G.maxHearts(s.base)
    enter(g,1,0)
    g.dirty=true
end
local function start(g)
    local s=g.s
    local seed=(os.time()+math.floor(g.clock*1000)+s.seed*48271)%2147483646+1
    s.depth,s.seed,s.base=1,seed,'-'
    descent(g)
end
function G.new(saved)
    local g={s=saved or {seed=0,depth=1,mute=false,base='-'},dx=0,dy=0,clock=0}
    if not saved then
        descent(g)
        g.dirty=false
    elseif saved.depth<=3 then
        g.map=rooms.generate(saved.seed,saved.depth)
        enter(g,saved.room,saved.entry)
    end
    menu(g,'title')
    return g
end

local function mark(g,value)
    local s=g.s
    s.marks=s.marks:sub(1,s.room-1)..value..s.marks:sub(s.room+1)
    g.clear=true
    equip(g)
    local heal=(value==1 or value==3) and 1 or 0
    s.hp=math.min(g.hero.max,g.hero.hp+heal)
    g.hero.hp=s.hp
    g.dirty=true
    combat.sparks(g,g.hero,0x68ffbe,16)
    sound.play(g,'pick')
end
local function ring(g)
    local s=g.s
    s.base=s.base..s.marks:gsub('[01]','')
    s.depth=s.depth+1
    if s.depth==4 then
        s.room,s.entry,s.marks=1,0,'0'
        menu(g,'victory')
    else
        descent(g)
        menu(g,'bell')
    end
    sound.play(g,'ring')
    g.dirty=true
end

function G.pause(g)
    if not g.panel then menu(g,'pause') end
end
function G.confirmExit(g)
    g.exit=false
    if g.panel~='leave' then g.beforeExit=g.panel or 'pause' end
    menu(g,'leave')
end

local function choose(g)
    local p,i=g.panel,g.cursor
    local action=G.options(g)[i]
    if p=='treasure' then
        mark(g,g.room.offers[i])
        menu(g,nil)
    elseif action=='NEW RUN' and p~='new' then
        g.beforeNew=p
        menu(g,'new')
    elseif action=='PLAY' or action=='NEW RUN' then start(g)
    elseif action=='EXIT' or action=='SAVE AND EXIT' then g.exit,g.dirty=true,true
    elseif action=='LEAVE UNSAVED' then g.exit=true
    elseif action=='CANCEL' then menu(g,p=='leave' and g.beforeExit or g.beforeNew)
    elseif action=='RETRY DESCENT' then descent(g)
    elseif action=='TRY ROOM' then
        g.s.hp=g.hero.max
        enter(g,g.s.room,g.s.entry)
        g.dirty=true
    elseif action=='ENDING' then menu(g,'victory')
    else menu(g,nil) end
end

function G.canRing(g)
    local h=g.hero
    return g.room.boss and g.clear and g.t>=g.reveal and (h.x-160)^2+(h.y-129)^2<36^2
end

function G.press(g,k)
    if k=='mute' then
        g.s.mute,g.dirty=not g.s.mute,true
        if g.s.mute then sound.quiet() else sound.play(g,'pick') end
    elseif g.panel then
        if k=='up' or k=='left' or k=='down' or k=='right' then
            local delta=(k=='up' or k=='left') and -1 or 1
            local count=#G.options(g)
            if g.cursor==0 then g.cursor=delta==1 and 1 or count
            else g.cursor=(g.cursor-1+delta)%count+1 end
            sound.play(g,'pick')
        elseif k=='slash' and g.cursor>0 then choose(g)
        elseif k=='roll' or k=='pause' then
            if g.panel=='pause' then menu(g,nil)
            elseif g.panel=='new' then menu(g,g.beforeNew)
            elseif g.panel=='leave' then menu(g,g.beforeExit) end
        end
    elseif k=='pause' then G.pause(g)
    elseif k=='roll' then g.roll=true
    elseif k=='slash' then
        if G.canRing(g) then ring(g) else g.slash=.14 end
    end
end

local function tick(g,dt)
    combat.tick(g,dt)
    local h,r=g.hero,g.room
    if h.hp<=0 then menu(g,'lost') return end
    if not g.clear and not r.treasure and #g.enemies==0 then
        g.bullets,g.blasts={},{}
        if g.wave<#r.waves then
            g.nextWave=(g.nextWave or .76)-dt
            if g.nextWave<=0 then g.nextWave=nil combat.wave(g) end
        else
            mark(g,1)
            if r.boss then
                -- Let the bell appear before another swing can ring it.
                g.reveal=g.t+.65
                combat.sparks(g,{x=160,y=129},0xffbd47,24)
            end
        end
    end
    if r.treasure and not g.clear and (h.x-160)^2+(h.y-129)^2<36^2 and h.swing>0 then
        -- The opening strike ends at the chest, including its recovery.
        h.swing,h.reload=0,0
        menu(g,'treasure')
    elseif g.clear then
        for d,id in pairs(r.links) do
            local door=rooms.doors[d]
            local outward=(door[1]-160)*g.dx+(door[2]-129)*g.dy
            if outward>0 and math.abs(h.x-door[1])<=(d%2==0 and 1 or 17)
                and math.abs(h.y-door[2])<=(d%2==1 and 1 or 17) then
                g.s.hp=h.hp
                enter(g,id,rooms.opposite(d))
                g.dirty=true
                return
            end
        end
    end
end

function G.update(g,dt)
    g.clock=g.clock+dt
    while dt>0 and not g.panel and not g.exit do
        local step=math.min(dt,1/60)
        tick(g,step)
        dt=dt-step
    end
end
return G
