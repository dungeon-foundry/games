local rooms=require 'rooms'
local board=require 'board'
local G={menu={'RESUME','RESTART','ROOMS','SAVE + EXIT'},leave={'CANCEL','LEAVE'}}
G.step=.115

local function start(g,n)
    g.n,g.b,g.history,g.path=n,board.parse(rooms[n]),{},{}
    g.s,g.panel,g.motion,g.previous=g.b.initial,nil,nil,nil
end

local function move(g,key)
    if board.won(g.b,g.s) then return false end
    local s,to=board.step(g.b,g.s,key)
    if not s then return false end
    g.history[#g.history+1],g.path[#g.path+1]=g.s,key
    g.s=s
    s.face=(key=='L' or key=='R') and board.delta[key] or g.history[#g.history].face
    s.to=to
    if not g.motion or g.motion.age>=G.step then
        g.motion={index=#g.history,age=0}
    end
    if board.won(g.b,s) then
        g.previous=g.best[g.n] or 0
        g.best[g.n]=math.max(g.previous,s.pushes<=g.b.par and 2 or 1)
    end
    return true
end

-- Draw rapid taps in order from the undo history. Catch up without cutting corners.
function G.update(g,dt)
    local m=g.motion
    if not m or g.panel then return end
    m.age=m.age+dt*(1+#g.history-m.index)
    while m.age>=G.step and m.index<#g.history do
        m.index,m.age=m.index+1,m.age-G.step
    end
end

function G.new(data)
    local g={best=data and data.best or {}}
    start(g,data and data.n or 1)
    if data then
        for key in data.path:gmatch('.') do if not move(g,key) then return end end
        g.motion=nil
    end
    return g
end

function G.pause(g)
    g.panel,g.cursor='pause',1
end

function G.confirmExit(g)
    g.exit,g.panel,g.cursor=false,'leave',1
end

function G.press(g,key)
    local before=g.s
    if g.panel=='leave' then
        if key=='U' or key=='D' then g.cursor=3-g.cursor
        elseif key=='ok' and g.cursor==2 then g.exit=true
        elseif key=='undo' or key=='pause' or key=='ok' then G.pause(g) end
        return
    elseif key=='pause' then
        if g.panel then g.panel=nil else G.pause(g) end
    elseif key=='restart' then start(g,g.n)
    elseif g.panel then
        if key=='undo' then
            if g.panel=='rooms' then G.pause(g) else g.panel=nil end
        elseif key=='ok' then
            if g.panel=='rooms' then start(g,g.cursor)
            elseif g.cursor==1 then g.panel=nil
            elseif g.cursor==2 then start(g,g.n)
            elseif g.cursor==3 then g.panel,g.cursor='rooms',g.n
            elseif g.readonly then G.confirmExit(g)
            else g.exit=true end
        elseif board.delta[key] then
            if g.panel=='rooms' then
                local last=math.min(#rooms,#g.best+1)
                local step=({U=-5,D=5,L=-1,R=1})[key]
                g.cursor=math.max(1,math.min(last,g.cursor+step))
            elseif key=='U' or key=='D' then
                g.cursor=(g.cursor+(key=='U' and -2 or 0))%#G.menu+1
            end
        end
    elseif key=='undo' then
        if #g.history==0 then return end
        if g.previous then
            g.best[g.n]=g.previous>0 and g.previous or nil
            g.previous=nil
        end
        g.s=table.remove(g.history)
        if g.motion and g.motion.index>#g.history then g.motion=nil end
        table.remove(g.path)
    elseif key=='ok' and board.won(g.b,g.s) then
        if g.n==#rooms then g.panel,g.cursor='rooms',g.n
        else start(g,g.n+1) end
    elseif board.delta[key] then return move(g,key)
    else return end
    return g.s~=before or g.exit
end
return G
