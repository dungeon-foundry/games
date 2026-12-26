local board = require 'board'
local gardens = require 'gardens'
local G = {}

function G.next(g,offset)
    local queue=g.bed.queue
    return queue[(g.head-1+offset)%#queue+1]
end

local function refresh(g)
    g.flow=board.trace(g.bed,g.tiles)
    g.leak,g.idle=nil,0
end

local function water(g)
    g.mode,g.wet,g.leak='run',0,nil
    g.sound('water')
end

local function firstGap(g,route)
    for j,step in ipairs(route) do
        if g.tiles[step.i]~=step.tile then return j,step end
    end
end

-- Keep following a child's detour if it matches more of the gold route.
function G.hint(g)
    if g.flow.ready and (not g.chasing or g.flow.stars==3) then return nil,'Y' end
    local a,step=firstGap(g,g.bed.short)
    local b,gold=firstGap(g,g.bed.long)
    if g.chasing or b>a then step=gold end
    local tile=g.tiles[step.i] or g.piece
    local turn=tile~=step.tile and (tile<=2)==(step.tile<=2)
    return step.i,turn and 'X' or 'A'
end

function G.open(g,n)
    g.number,g.bed=n,gardens.bed(n,g.round)
    g.tiles,g.history={},{}
    g.resumed,g.bump,g.chasing=false,0,false
    for i,tile in pairs(g.bed.start) do g.tiles[i]=tile end
    g.head,g.mode,g.time,g.pop,g.panel=1,'play',0,1,nil
    g.piece=G.next(g,0)
    refresh(g)
    local _,step=firstGap(g,g.bed.short)
    g.cursor=step.i
end

function G.new(sound,save)
    local g={best={},round=1,streak=0,record=0,save=save}
    g.sound=function(name) if not g.mute then sound(name) end end
    local data
    if save then data,g.warning=save.read() end
    if data then
        g.best,g.round,g.streak,g.record,g.mute=data.best,data.round,data.streak,data.record,data.mute
        G.open(g,data.number)
        g.tiles,g.head,g.piece,g.cursor=data.tiles,data.head,data.piece,data.cursor
        refresh(g)
        if data.won then g.mode,g.bloom='won',2
        elseif g.flow.ready and data.pending then water(g)
        elseif g.flow.ready then g.chasing=g.flow.stars<3 end
        g.resumed=true
    else G.open(g,1) end
    return g
end

function G.checkpoint(g)
    g.dirty=nil
    if g.save then g.warning=not g.save.write(g) end
    return not g.warning
end

function G.exit(g)
    if G.checkpoint(g) then g.quit=true
    else g.panel,g.choice='error',1 end
end

function G.unlocked(g)
    -- Scores are contiguous. The last bloom unlocks Mix.
    return #g.best+1
end

function G.move(g,dx,dy)
    if g.panel=='map' then
        g.pick=(g.pick-1+dx+4*dy)%G.unlocked(g)+1
    elseif g.panel then
        if dy==0 or g.panel=='finish' then return end
        local count=g.panel=='pause' and 5 or 2
        g.choice=(g.choice-1+dy)%count+1
    elseif g.mode=='play' then
        local x,y=board.xy(g.bed,g.cursor)
        local to=board.index(g.bed,x+dx,y+dy)
        if not to and dx~=0 and dy~=0 then
            to=board.index(g.bed,x+dx,y) or board.index(g.bed,x,y+dy)
        end
        if not to then return end
        g.cursor,g.idle,g.pop=to,0,1
    else return end
    g.sound('move')
end

local function edit(g,action)
    local i,history=g.cursor,g.history
    if action=='undo' then
        local step=table.remove(history)
        if not step then return end
        g.cursor,g.head,g.piece=step.i,step.head,step.piece
        g.tiles[step.i]=step.old
    else
        if g.bed.rocks[i] then g.bump=.25 return end
        history[#history+1]={i=i,old=g.tiles[i],head=g.head,piece=g.piece}
        if #history>128 then table.remove(history,1) end
        if action=='put' then
            g.tiles[i]=g.piece
            g.head=g.head%#g.bed.queue+1
            g.piece=G.next(g,0)
        elseif g.tiles[i] then
            g.tiles[i]=board.turn[g.tiles[i]]
        else
            g.piece=board.turn[g.piece]
        end
    end
    local ready=g.flow.ready
    refresh(g)
    g.dirty,g.pop=true,0
    g.sound(action)
    if g.flow.ready and not ready then water(g) end
end

function G.pause(g)
    if not g.panel then g.panel,g.choice='pause',1 end
end

local function startBed(g,n)
    G.open(g,n)
    G.checkpoint(g)
end

local function mute(g)
    g.mute=not g.mute
    g.dirty,g.idle=true,0
end

local function menu(g,action)
    local panel,choice=g.panel,g.choice
    if action=='undo' then
        if panel=='finish' then g.panel,g.pick='map',gardens.remix
        elseif panel=='map' then g.panel,g.choice='pause',2
        elseif panel=='retry' then g.panel,g.choice='pause',3
        else g.panel=nil end
    elseif action=='put' then
        if panel=='pause' then
            if choice==1 then g.panel=nil
            elseif choice==2 then g.panel,g.pick='map',g.number
            elseif choice==3 then g.panel,g.choice='retry',1
            elseif choice==4 then mute(g)
            else G.exit(g) end
        elseif panel=='map' then
            if g.pick==g.number and g.mode~='won' then g.panel=nil
            elseif g.mode~='won' and (#g.history>0 or g.resumed) then
                g.panel,g.choice='change',1
            else startBed(g,g.pick) end
        elseif panel=='change' or panel=='retry' then
            if choice==2 then startBed(g,panel=='change' and g.pick or g.number)
            else g.panel=nil end
        elseif panel=='error' then
            if choice==1 then G.exit(g) else g.quit=true end
        elseif panel=='finish' then startBed(g,gardens.remix) end
    else return end
    g.sound('menu')
end

local function nextBed(g)
    if g.number==gardens.remix then
        g.streak=g.flow.stars==3 and g.streak+1 or 0
        g.record=math.max(g.record,g.streak)
        g.round=g.round+1
        startBed(g,gardens.remix)
    elseif g.number==gardens.count then g.panel='finish'
    else startBed(g,g.number+1) end
end

function G.press(g,action)
    if action=='start' then
        if g.panel then g.panel=nil else G.pause(g) end
        g.sound('menu')
    elseif action=='mute' then
        mute(g)
        g.sound('menu')
    elseif g.panel then menu(g,action)
    elseif g.mode=='won' then
        if action=='put' then nextBed(g)
        elseif action=='undo' then g.mode,g.idle,g.chasing,g.dirty='play',0,g.flow.stars<3,true end
    elseif g.mode=='play' then
        if action=='water' then
            if g.flow.ready then g.dirty=true end
            water(g)
        else edit(g,action) end
    elseif action=='water' then g.wet=#g.flow+1 end
end

function G.update(g,dt)
    if g.panel then return end
    g.time,g.idle,g.pop=g.time+dt,g.idle+dt,g.pop+dt
    if g.bump>0 then g.bump=math.max(0,g.bump-dt) end
    if g.mode=='run' then
        g.wet=g.wet+dt*8
        if g.wet>=#g.flow+.5 then
            g.idle=0
            if g.flow.ready then
                g.mode,g.bloom='won',0
                if g.number~=gardens.remix then
                    g.best[g.number]=math.max(g.best[g.number] or 0,g.flow.stars)
                end
                G.checkpoint(g)
                g.sound('bloom')
            else
                g.mode,g.leak,g.cursor='play',true,g.flow.gap
                g.sound('leak')
            end
        end
    elseif g.mode=='won' then g.bloom=g.bloom+dt end
    if g.dirty and g.idle>=1.5 then G.checkpoint(g) end
end

return G
