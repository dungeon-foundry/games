local game = require 'game'
local controls = require 'input'
local pilot = require 'pilot'
local function driver(g,stick)
    local input=controls.new(g)
    local function step(frames)
        for _=1,frames or 1 do input.update(1/60) game.update(g,1/60) end
    end
    return input,step,pilot.new(g,{axis=input.axis,button=input.pad,tick=step},stick)
end
for _,stick in ipairs{false,true} do
    local sounds=0
    local g=game.new(function() sounds=sounds+1 end)
    local input,step,p=driver(g,stick)
    local tap,move=p.pad,p.move
    local function hold(x,y)
        if stick then input.axis('leftx',x*.82) input.axis('lefty',y*.82)
        else
            input.pad('dpright',x>0) input.pad('dpleft',x<0)
            input.pad('dpup',y<0) input.pad('dpdown',y>0)
        end
        step()
    end
    assert(g.cursor==6)
    input.axis('leftx',.47) input.axis('lefty',-.38) input.axis('rightx',1) step(60)
    assert(g.cursor==6)
    input.axis('leftx',0) input.axis('lefty',0) step()
    move(1,-1) assert(g.cursor==3)
    move(-1,1) assert(g.cursor==6)
    hold(1,0) step(15) assert(g.cursor==7)
    step(8) assert(g.cursor==8)
    hold(0,0) step(30) assert(g.cursor==8)
    move(-1,0) move(-1,0) assert(g.cursor==6)
    -- Same direction from two sources must keep moving when either lets go.
    input.pad('dpright',true) input.axis('leftx',.85) step()
    input.pad('dpright',false) input.axis('leftx',.39) step(25)
    assert(g.cursor==8)
    input.axis('leftx',.25)
    input.pad('dpleft',true) input.axis('leftx',-.85) step()
    input.axis('leftx',0) step(25) input.pad('dpleft',false)
    assert(g.cursor==6)
    hold(0,1) tap('start') step(50)
    assert(g.panel=='pause' and g.choice==1)
    hold(0,0) move(1,-1) assert(g.choice==5)
    move(-1,1) assert(g.choice==1)
    hold(0,1) step(35)
    hold(1,1) hold(1,0) hold(1,-1) hold(0,-1) step(60)
    assert(g.choice==2,'held menu diagonal must center before another selection')
    hold(0,0) move(0,-1) assert(g.choice==1)
    tap('a') assert(not g.panel)
    move(0,-1)
    tap('back') assert(g.mute)
    local before=sounds
    tap('x') step(30)
    assert(g.mode=='play' and g.leak and g.cursor==6 and g.head==1)
    tap('y') assert(g.piece==3 and not g.tiles[6])
    tap('a') assert(g.piece==6)
    input.pad('b',true) step(50) input.pad('b',false)
    assert(g.mode=='won' and g.head==2 and #g.history==1)
    tap('a')
    tap('y') assert(g.tiles[6]==3 and not g.flow.ready)
    tap('a') assert(g.mode=='run' and g.tiles[6]==6 and g.head==2)
    tap('x') tap('a')
    tap('a') assert(g.head==1 and not g.tiles[6])
    tap('b') step(5)
    local wet,time=g.wet,g.time
    tap('start') step(60) tap('x') tap('y')
    assert(g.wet==wet and g.time==time and g.mode=='run')
    tap('start') step(60)
    assert(g.mode=='won' and g.best[1]==1 and before==sounds)
    tap('a') p.solve(g.bed.long)
    assert(g.best[1]==3)
    tap('b') assert(g.number==2)
    tap('y') assert(g.mode=='run' and g.flow.ready)
    tap('start') move(0,1) move(0,1) tap('b')
    assert(g.panel=='retry' and g.choice==1)
    tap('a') tap('start') assert(g.flow.ready)
    tap('start') move(0,1) move(0,1) tap('b') move(0,1) tap('b')
    assert(not g.panel and not g.flow.ready and g.number==2)
    tap('y') tap('start') move(0,1) tap('b')
    assert(g.panel=='map' and g.pick==2)
    move(-1,0) tap('b') assert(g.panel=='change' and g.choice==1)
    move(0,1) tap('b') assert(g.number==1 and not g.panel)
    tap('b') tap('x')
    assert(g.mode=='won' and g.best[1]==3)
    tap('back') assert(not g.mute and sounds>before)
    tap('start') move(0,-1) tap('b') assert(g.quit)
    print('PASS '..(stick and 'stick' or 'D-pad')..' diagonals, neutral, hold, overlap, leak, undo, pause, replay, mute and exit')
end

-- Drift by itself must never own input. After a real stick gesture the
-- D-pad can take over, without a second selection from the drifting stick.
do
    local g=game.new(function() end)
    local input,step,p=driver(g,false)
    input.axis('leftx',.4) step()
    p.pad('start') p.move(0,1) p.move(0,1)
    assert(g.choice==3,'idle drift blocked D-pad in Pause')
    p.pad('start') p.move(1,0)
    assert(g.cursor==7,'idle drift blocked D-pad in play')
    input.axis('leftx',0) step()
    p.pad('start')
    input.axis('lefty',.75) step()
    input.axis('lefty',.4) step(45)
    assert(g.choice==2)
    p.move(0,1) p.move(0,1)
    assert(g.choice==4,'D-pad cannot take over after stick drift')
    input.axis('lefty',.6) step()
    assert(g.choice==4,'stick rearmed without centering')
    input.axis('lefty',.4) step()
    p.pad('start') step(50)
    assert(g.cursor==7,'drift carried into play')
    input.pad('dpleft',true) step(24)
    assert(g.cursor==5,'D-pad repeat after stick drift')
    input.pad('dpleft',false) step(30)
    assert(g.cursor==5,'cursor moved after D-pad release')
    input.axis('lefty',0) step()
    input.axis('lefty',-.8) step()
    assert(g.cursor==1,'centered stick did not rearm')
    input.axis('lefty',-.4) step()
    p.move(0,1) step(30)
    assert(g.cursor==5,'D-pad could not reverse a drifting stick in play')
end
print('PASS D-pad taps and repeat with idle drift and after stick use')

-- Neither a shallow roll nor opposing inputs are a return to center.
do
    local failed={read=function() end,write=function() return false end}
    local g=game.new(function() end,failed)
    local input,step,p=driver(g,false)
    local function axes(x,y)
        input.axis('leftx',x)
        input.axis('lefty',y)
    end
    p.pad('start')
    axes(0,.56) step()
    axes(.47,.30) step()
    axes(0,.56) step()
    assert(g.choice==2,'shallow roll repeated a menu step')
    input.axis('lefty',.30) input.axis('leftx',.47) step()
    input.axis('lefty',.56) input.axis('leftx',0) step()
    assert(g.choice==2,'Y-first roll repeated a menu step')
    -- Both axes at the release boundary. Roll before the next tap is consumed.
    axes(.32,.32) step()
    axes(0,.56) axes(.47,.30) step()
    input.axis('lefty',.56) step()
    assert(g.choice==3,'pending tap rearmed while off center')
    axes(0,0) step()
    input.pad('dpup',true) step()
    input.pad('dpdown',true) step()
    input.pad('dpup',false) step()
    assert(g.choice==2,'opposite D-pad buttons rearmed a menu')
    input.axis('lefty',-.8) step()
    input.pad('dpdown',false) step()
    assert(g.choice==2,'opposite stick and D-pad rearmed a menu')
    axes(0,0) step()
    p.pad('start')
    axes(0,.56) step()
    axes(.47,.30) step()
    axes(.56,0) step()
    assert(g.cursor==11,'gameplay must allow free turns')
    axes(0,0) step()
    p.pad('start')
    axes(0,-.56) step()
    assert(g.choice==5)
    axes(.47,-.30) step()
    p.pad('b')
    assert(g.panel=='error' and g.choice==1)
    input.axis('lefty',-.56) step()
    assert(g.choice==1,'failed save must stay on retry until centered')
    p.pad('b')
    assert(g.panel=='error' and not g.quit)
    axes(.4,0) step()
    p.move(0,1) assert(g.choice==2)
    p.move(0,-1) assert(g.choice==1)
    input.axis('lefty',.75) step()
    assert(g.choice==1,'old stick gesture selected discard after D-pad use')
    axes(0,0) step()
    p.move(0,1) p.pad('b')
    assert(g.quit,'explicit discard after centering')
end
print('PASS shallow rolls, pending taps, opposing directions, free turns and failed-save retry')

-- Only a newly connected route starts a pour. Count requests without audio.
do
    local starts,blooms=0,0
    local g=game.new(function(name)
        if name=='water' then starts=starts+1 end
        if name=='bloom' then blooms=blooms+1 end
    end)
    game.press(g,'rotate') -- Preview only.
    game.press(g,'put') -- Wrong bend.
    game.update(g,6)
    assert(g.mode=='play' and not g.flow.ready and starts==0 and not g.leak)
    game.press(g,'undo')
    game.press(g,'undo')
    game.press(g,'put')
    assert(g.mode=='run' and g.wet==0 and starts==1)
    game.update(g,.25)
    for _,action in ipairs{'put','rotate','undo'} do game.press(g,action) end
    assert(g.wet==2 and #g.history==1)
    game.update(g,1)
    game.press(g,'undo') -- Back from bloom, still connected.
    game.move(g,0,1)
    game.press(g,'put') -- Off the route.
    game.update(g,6)
    assert(g.mode=='play' and g.flow.ready and starts==1 and blooms==1)
    game.press(g,'water') -- Optional replay and skip.
    game.press(g,'water')
    game.update(g,0)
    assert(g.mode=='won' and starts==2 and blooms==2)
end
print('PASS invalid bend, single automatic pour, ignored edits, off-route edit and manual replay')

-- A slower display should show the same pour, within one frame. Exercise
-- the keyboard defaults here, independently of SDL's button names.
for _,hz in ipairs{15,30,60} do
    local g=game.new(function() end)
    local input=controls.new(g)
    local function key(k)
        input.key(k,true)
        input.key(k,false)
        input.update(0)
    end
    key('x') key('b') key('a')
    assert(g.flow.ready and #g.history==1 and g.mode=='run' and g.wet==0)
    local frames=0
    while g.mode=='run' and frames<hz do
        game.update(g,1/hz)
        frames=frames+1
    end
    assert(g.mode=='won' and frames==math.ceil(.6875*hz))
    key('escape') key('up') key('a')
    assert(g.quit)
end
print('PASS first pour at 15, 30 and 60 Hz, keyboard rotation, undo, placement and exit')

local g=game.new(function() end)
game.open(g,6)
g.cursor=assert(next(g.bed.rocks))
game.press(g,'put')
assert(g.bump>0 and not g.tiles[g.cursor] and g.head==1 and #g.history==0)
for _=1,20 do game.update(g,1/60) end
assert(g.bump==0)
print('PASS stone wiggle settles without using a piece or undo')
