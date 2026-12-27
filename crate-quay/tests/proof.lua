-- Run from a fresh unpacked cartridge. Only graphics and filesystem location
-- are stubbed. Drive main.lua through the same callbacks as the handheld.
local tests,dir=arg[1],arg[2]
local solve=dofile(tests..'/solve.lua')
local B=require 'board'
local rooms=require 'rooms'
local G=require 'game'
local g
package.loaded.view={load=function() end,draw=function(state) g=state end}
local quit=false
love={filesystem={createDirectory=function() end,getSaveDirectory=function() return dir end},
      event={quit=function() quit=true end}}
require 'main'
local function tick()
    love.update(.016)
    love.draw()
end
local function launch()
    love.load()
    tick()
end
local pad={}
local directions={U='dpup',D='dpdown',L='dpleft',R='dpright'}
local function press(k)
    k=directions[k] or k
    love.gamepadpressed(pad,k)
    love.gamepadreleased(pad,k)
    tick()
end
local function state()
    local t={g.s.player,g.s.pushes,g.s.face or 1,table.concat(g.best),tostring(B.open(g.b,g.s)),tostring(B.won(g.b,g.s)),table.concat(g.path)}
    for i=17,122 do
        if g.s.boxes[i] then t[#t+1]='b'..i end
        if g.s.filled[i] then t[#t+1]='f'..i end
    end
    return table.concat(t,',')
end
local function count(t)
    local n=0
    for _ in pairs(t) do n=n+1 end
    return n
end
assert(not solve(B.parse{'$@.'}))
local _,spare=solve(B.parse{'.--#-','--$-#','@-$--','-#--o'})
assert(spare==5)
print('PASS surplus crate minimum 5')
-- Passage requires pushing cargo off the gate, not just opening it.
local function passed(b,old,new)
    return b.gate and old.boxes[b.gate] and new.player==b.gate
end
local unused=B.parse{'@$!-.','----|'}
local test=unused.initial
local opened,crossed=false,false
for key in ('RRR'):gmatch('.') do
    local nextState=B.step(unused,test,key)
    opened=opened or B.open(unused,nextState)
    crossed=crossed or passed(unused,test,nextState)
    test=nextState
end
assert(opened and not crossed and B.won(unused,test))
dofile(tests..'/recovery.lua')(dir..'/recovery')
assert(not pcall(B.parse,{'@@$.'}))
assert(not pcall(B.parse,{'@$.','-'}))
local chain=B.parse{'@$$..'}
assert(not B.step(chain,chain.initial,'R'))
local gate=B.parse{'@$!|-.'}
local s=gate.initial
for k in ('RRRR'):gmatch('.') do
    s=assert(B.step(gate,s,k))
    assert(B.open(gate,s)==(s.player~=21))
end
assert(not B.walk(gate,s,20))
assert(count(rooms)==20)
local seen={}
launch()
do
    -- Sample the real renderer's puffin translation, crate outline and result screen.
    local x,y,cargo,done
    local function noop() end
    love.timer={getTime=function() return 0 end}
    love.graphics={draw=noop,push=noop,pop=noop,scale=noop,setColor=noop,rectangle=noop,
        translate=function(u,v) if u~=0 and not x then x,y=u,v end end}
    package.loaded.pixel={bake=noop,blit=noop,rect=noop,line=noop,oval=noop,
        box=function(u,v,w,h) if w==25 and h==26 then assert(not cargo) cargo=u+12 end end,
        text=function(t) if tostring(t):find('DONE') then done=true end end}
    local view=dofile('view.lua')
    local function frame(dt,px,py,cx,won)
        love.update(dt)
        x,y,cargo,done=nil,nil,nil,false
        view.draw(g)
        assert(x==px and y==py and cargo==cx and done==(won or false))
    end
    local half=G.step/2
    G.press(g,'L')
    frame(half,147,121,186)
    G.press(g,'U')
    frame(0,147,121,186)
    frame(half/2,134,121,186)
    frame(half,134,108,186)
    assert(not G.press(g,'U')) -- blocked at the edge
    assert(#g.path==2)
    frame(G.step,134,95,186)
    press('y')
    G.press(g,'R')
    frame(half,173,121,199)
    press('start')
    frame(1,173,121,199)
    press('start')
    press('a')
    frame(G.step,160,121,186)
    assert(g.s.pushes==0 and not g.best[1])
    love.gamepadaxis(pad,'leftx',1)
    love.gamepadpressed(pad,'b') -- too early, and held through landing
    frame(G.step,186,121,212,true)
    love.gamepadaxis(pad,'leftx',-1)
    for i=1,60 do tick() end
    love.gamepadreleased(pad,'b')
    assert(g.n==1 and not g.retry and g.best[1]==3)
    love.gamepadaxis(pad,'leftx',0)
    press('L')
    assert(g.retry)
    press('R')
    assert(not g.retry)
    press('a')
    print('PASS walk, rapid turn, blocked step, push, pause, mid-push undo and landing')
end
love.keypressed('a')
love.keyreleased('a')
love.keypressed('z')
love.keyreleased('z')
assert(#g.history==0)
love.gamepadpressed(pad,'dpleft')
for i=1,20 do tick() end
love.gamepadreleased(pad,'dpleft')
assert(#g.history==2)
press('y')
press('L')
press('L')
press('L')
assert(#g.history==2)
press('a')
assert(#g.history==1)
press('y')
assert(#g.history==0)
love.gamepadaxis(pad,'leftx',.29)
tick()
assert(#g.path==0)
love.gamepadaxis(pad,'leftx',-.9)
for i=1,20 do tick() end
assert(#g.path==2)
press('start')
love.gamepadaxis(pad,'leftx',0)
love.gamepadaxis(pad,'lefty',1)
love.gamepadaxis(pad,'leftx',1)
love.gamepadaxis(pad,'lefty',0)
assert(g.cursor==2)
press('b')
love.gamepadaxis(pad,'leftx',0)
assert(not g.panel and #g.path==0)
love.joystickremoved(pad)
assert(g.panel)
pad={}
press('a')
-- Block either pit to bound the best possible one-bridge finish.
-- Room 16 has no ice, so a missing pit cannot change a slide.
local alternative
for i,tile in pairs(B.parse(rooms[16])) do
    if tile=='o' then
        local b=B.parse(rooms[16])
        b[i]='#'
        local path,n=solve(b)
        if path then
            assert(n>rooms[16].par)
            alternative=path
        end
    end
end
local slow=G.new{n=16,best={},path=assert(alternative)}
assert(slow.best[16]==2 and count(slow.s.filled)==1)
print('PASS room 16 one-bridge finish',slow.s.pushes)
G.press(slow,'ok')
assert(slow.n==17)
local routes=assert(io.open(dir..'/routes','w'))
for i=1,20 do
    local rows=assert(rooms[i])
    local layout=table.concat(rows,'/'):gsub('@','-')
    assert(not seen[layout],'duplicate room '..i)
    seen[layout]=true
    local path,minimum,states=solve(B.parse(rows))
    assert(path and minimum==rows.par,'unsolved or incorrect par '..i)
    assert(g.n==i and #g.history==0 and not g.panel)
    local allowance=minimum<12 and 2 or minimum<20 and 4 or 6
    for extra=0,allowance+1 do
        local score,target=G.score(minimum,minimum+extra)
        if extra==0 then assert(score==3 and not target)
        elseif extra<=allowance then assert(score==2 and target==minimum)
        else assert(score==1 and target==minimum+allowance) end
    end
    assert(G.score(minimum,100000)==1)
    if i==2 then
        local function replay(route,pushes,score,best)
            for k in route:gmatch('.') do press(k) end
            assert(g.s.pushes==pushes and B.won(g.b,g.s))
            launch()
            assert(g.best[2]==best and G.score(g.b.par,g.s.pushes)==score and not g.retry)
            press('L')
            press('b')
            assert(g.n==2 and #g.path==0 and g.best[2]==best)
        end
        local long='RRDRULUURDLDDRULUURDLDDRUULUR'
        replay(long,8,1,1)
        replay('RRDRULUURDLDDRUULUR',6,2,2)
        replay(long,8,1,2)
        print('PASS one and two stars, retry, worse replay and reload')
    end
    local original=state()
    local events={}
    for k in path:gmatch('.') do
        local before=state()
        local old=g.s
        press(k)
        assert(old~=g.s)
        local after=state()
        if g.s.to and g.s.to~=g.s.player+B.delta[k] then events.slide=true end
        if old.filled~=g.s.filled then events.bridge=true end
        if passed(g.b,old,g.s) then events.gate=true end
        local pushed=g.s.to
        press('a')
        if pushed then launch() end
        assert(state()==before)
        press(k)
        assert(state()==after)
    end
    assert(not g.b.plate or events.gate,'unused gate '..i)
    if i==16 then assert(count(g.s.filled)==2) print('PASS room 16 gold fills both pits') end
    assert(not layout:find('o') or events.bridge)
    assert(not layout:find('~') or events.slide,'unused ice '..i)
    assert(B.won(g.b,g.s) and g.s.pushes==minimum and g.best[i]==3)
    local victory=state()
    press('start')
    press('U')
    press('b')
    assert(quit)
    quit=false
    launch()
    assert(state()==victory and g.best[i]==3)
    for j=1,#path do press('a') end
    assert(state()==original)
    for k in path:gmatch('.') do
        local axis=(k=='L' or k=='R') and 'leftx' or 'lefty'
        love.gamepadaxis(pad,axis,B.delta[k]>0 and 1 or -1)
        tick()
        love.gamepadaxis(pad,axis,0)
        tick()
    end
    assert(state()==victory)
    for j=1,60 do tick() end
    assert(not g.retry and g.motion.age>=G.step)
    routes:write(i,' ',minimum,' ',path,'\n')
    print(string.format('%02d  %2d pushes  gold  PASS  %d states',i,minimum,states))
    press('b')
    if i<20 then
        launch() -- Power loss immediately after advancing, without love.quit.
        assert(g.n==i+1 and #g.history==0 and g.best[i]==3)
    end
end
routes:close()
assert(g.panel=='rooms' and g.cursor==20)
press('L')
press('b')
assert(g.n==19 and #g.history==0)
press('start')
press('D')
press('D')
press('b')
assert(g.panel=='rooms')
press('a')
press('a')
assert(not g.panel)
local function contents(file)
    local f=assert(io.open(file,'rb'))
    local data=f:read('*a')
    f:close()
    return data
end
local zero,one=dir..'/pier/quay0.sav',dir..'/pier/quay1.sav'
local a,b=contents(zero),contents(one)
press('L')
press('a')
assert(contents(zero)==a and contents(one)==b,'walk and undo should not rotate saves')
local function replace(raw)
    local f=assert(io.open(one,'wb'))
    f:write(raw)
    f:close()
end
replace('damaged')
launch()
assert(g.readonly and g.n>=19)
assert(os.remove(zero))
local future='CQ3 1 0 0 1  #1646645292\n' -- Valid checksum, unknown version.
-- Real CQ1 layout with checksums. Gold becomes three, ordinary clears
-- retain one unless the saved route proves a near-par result.
replace('CQ1 1 1 2 1 21 R#116129434\n')
launch()
assert(not g.readonly and g.previous==3 and table.concat(g.best)=='31')
press('a')
launch()
assert(#g.path==0 and table.concat(g.best)=='31' and contents(zero):match('^CQ2 '))
assert(os.remove(zero))
replace('CQ1 2 6 1 2 21 RRDRULUURDLDDRUULUR#1885939781\n')
launch()
assert(not g.readonly and g.previous==1 and table.concat(g.best)=='32')
press('a')
launch()
assert(g.s.pushes==5 and table.concat(g.best)=='31')
assert(os.remove(zero))
print('PASS CQ1 upgrade, saved result and undo')
for _,raw in ipairs{'damaged','unknown',future,'CQ1 1 0 0 2 31 #1180879489\n'} do
    replace(raw)
    launch()
    assert(g.readonly and g.warning)
    press('R')
    press('start')
    press('U')
    press('b')
    assert(g.panel=='leave' and g.cursor==1 and not quit)
    press('b')
    assert(g.panel=='pause' and not quit)
    assert(love.quit() and g.panel=='leave')
    press('D')
    press('b')
    assert(quit and not love.quit() and contents(one)==raw and not io.open(zero))
    quit=false
end
love.filesystem.getSaveDirectory=function() return dir..'/unreadable' end
launch()
assert(g.readonly and love.quit() and not quit)
press('a')
assert(g.panel=='pause')
press('U')
press('b')
assert(g.panel=='leave' and not quit)
press('D')
press('b')
assert(quit and not love.quit())
local store=require('save').new(dir..'/missing')
assert(not store.write(g))
print('PASS spare crate, gate passage, both pits at par, longer finish, undo, power loss, saves and exit')
