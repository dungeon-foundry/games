-- Launch the packaged entry point. The pilot observes the board and drives
-- normal LÖVE callbacks. No test hooks or fixture saves ship in the ZIP.
local lg,now=love.graphics,love.timer.getTime
local g,out
local function render()
    lg.clear()
    love.draw()
    lg.flushBatch()
end
local function capture(name)
    render()
    lg.captureScreenshot(function(image)
        assert(image:getWidth()==640 and image:getHeight()==480)
        local file=assert(io.open(out..'/'..name..'.png','wb'))
        assert(file:write(image:encode('png'):getString()))
        assert(file:close())
        image:release()
    end)
    lg.present()
end

-- A tap already advanced one 60 Hz frame. Finish the first half-pipe
-- and advance in half-pipe steps to match the browser reference frames.
local function pourFrame(name,steps)
    love.update(1/16-1/60)
    for _=2,steps do love.update(1/16) end
    capture(name)
end

local function bench(name,count)
    local update,draw,total={},{},{}
    local calls=0
    for i=1,count do
        if i%60==0 then love.event.pump() end
        local a=now()
        love.update(1/60)
        local b=now()
        render()
        local c=now()
        calls=math.max(calls,lg.getStats().drawcalls)
        local d=now()
        lg.present()
        update[i],draw[i],total[i]=(b-a)*1000,(c-b)*1000,(c-a+now()-d)*1000
    end
    local function stats(t)
        table.sort(t)
        return ('%.3f/%.3f/%.3f'):format(t[math.ceil(#t/2)],t[math.ceil(#t*.95)],t[#t])
    end
    print(('TIMING %s %d frames, p50/p95/max ms: update %s, draw %s, with present %s, calls <= %d'):format(
        name,count,stats(update),stats(draw),stats(total),calls))
end

local function run(args)
    local archive,tests=args[1],args[2]
    out=args[3]
    local mode=assert(os.getenv('SPROUT_TEST'))
    local f=assert(io.open(archive,'rb'))
    local zip=love.filesystem.newFileData(f:read('*a'),'game.love')
    f:close()
    assert(love.filesystem.mount(zip,'port',false))
    love.filesystem.setRequirePath('port/?.lua')
    local config={window={},modules={}}
    assert(love.filesystem.load('port/conf.lua'))()
    love.conf(config)
    assert(config.version=='11.5' and config.identity=='sprout-spout'
        and config.window.width==640 and config.window.height==480)
    if mode=='paced' then
        dofile(tests..'/engine/pace.lua')(tests)
        love.event.quit()
        return
    end
    local game=require 'game'
    local beds=require 'gardens'
    local new=game.new
    game.new=function(...) g=new(...) return g end
    local sound=require 'sound'
    local calls,play=0,sound.play
    sound.play=function(id) calls=calls+1 play(id) end
    local pixel=require 'pixel'
    local text=pixel.text
    local silent=mode=='silent' or mode=='resume-silent'
    local resume=mode=='resume' or mode=='resume-silent'
    if silent then
        pixel.text=function(label,...)
            if tostring(label):match('^[ABXY]$') then text(label,...) end
        end
    end
    assert(love.filesystem.load('port/main.lua'))()
    love.load()
    local pad=dofile(tests..'/engine/pad.lua')
    pad.attach()
    local tick,axis=pad.tick,pad.axis
    local player=dofile(tests..'/pilot.lua').new(g,pad,silent)
    local tap,move=player.pad,player.move
    local function exit()
        tap('start')
        if mode=='silent' then
            axis('lefty',-.56) tick()
            axis('leftx',.47) axis('lefty',-.30) tick()
        else move(0,-1) end
        assert(g.panel=='pause' and g.choice==5)
        if not resume then capture(mode..'-exit') end
        if mode=='silent' then
            -- Interrupt the save while still rolling the stick. The next
            -- confirmation must retry the save, never discard progress.
            local rename=os.rename
            os.rename=function() return nil,'interrupted' end
            tap('b')
            os.rename=rename
            axis('lefty',-.56) axis('leftx',0) tick()
            assert(g.panel=='error' and g.choice==1 and not g.quit)
            capture('no-words-save-error')
            axis('lefty',0) tick()
        end
        tap('b')
        assert(g.quit and not g.warning)
        pad.detach(true)
    end
    if resume then
        assert(g.round==2 and g.streak==1 and g.record==1 and #g.best==beds.count)
        for _,stars in ipairs(g.best) do assert(stars==(silent and 1 or 3)) end
        assert(not g.warning)
        assert(g.mute and #g.flow>0)
        exit()
        print('PASS '..mode..' in a new process, restored remix, streak, stars, hose, mute and quit')
        return
    end
    assert(not g.warning and g.number==1 and not g.best[1])
    if silent then
        tap('back') assert(g.mute)
        capture('no-words')
        tap('start') capture('no-words-pause')
        axis('lefty',.56) tick()
        axis('leftx',.47) axis('lefty',.30) tick()
        axis('leftx',0) axis('lefty',.56) tick()
        assert(g.choice==2)
        axis('lefty',0) tick()
        tap('b')
        assert(g.panel=='map' and g.pick==1)
        capture('no-words-beds')
        tap('b')
        tap('x')
        for _=1,30 do tick() end
        assert(g.leak and g.cursor==6)
        capture('no-words-gap')
        tap('b') assert(g.flow.ready)
        tap('start') move(0,1) move(0,1) tap('b')
        assert(g.panel=='retry' and g.choice==1)
        capture('no-words-retry')
        move(0,1) tap('b')
        assert(not g.panel and not g.flow.ready and not g.tiles[6])
        print('PASS muted stick shallow roll, map, gap, bend and retry with only button letters')
    else
        print('LÖVE',love.getVersion())
        print('GPU',lg.getRendererInfo())
        local start=now()
        render()
        print(('Cold draw %.3f ms'):format((now()-start)*1000))
        lg.present()
        for _=1,8 do tick() end
        capture('first-bend')
        bench('opening',360)
        tap('start') capture('controls')
        bench('pause',360)
        axis('leftx',.4)
        tap('dpdown') tap('dpdown')
        assert(g.choice==3,'drift blocked the D-pad')
        tap('a')
        axis('rightx',1) axis('lefty',.3) tick() assert(g.cursor==6)
        love.gamepadpressed(2,'b') tick() assert(not g.flow.ready)
        pad.detach() assert(g.panel=='pause')
        pad.attach()
        tap('start') love.focus(false) assert(g.panel=='pause')
        tap('a') tap('x')
        for _=1,30 do tick() end
        assert(g.leak and g.cursor==6 and not g.tiles[6])
        capture('leak')
        tap('b') assert(g.mode=='run')
        pourFrame('pour',1)
        tap('start') capture('paused')
        local wet=g.wet
        for _=1,60 do tick() end
        assert(g.mode=='run' and g.wet==wet)
        capture('still-paused')
        tap('start')
        pourFrame('resumed',2)
        for _=1,150 do tick() end
        assert(g.mode=='won' and g.best[1]==1)
        capture('bloom')
        for _=1,60 do tick() end
        capture('settled')
        tap('a')
        axis('leftx',.4)
        move(1,0) assert(g.cursor==7)
        move(-1,0) assert(g.cursor==6)
        axis('leftx',0)
    end

    local route=silent and 'short' or 'long'
    local peak=0
    for n=1,beds.count do
        assert(g.number==n,'progression')
        local start=now()
        render()
        peak=math.max(peak,(now()-start)*1000)
        lg.present()
        love.event.pump()
        local path=g.bed[route]
        local stress=mode=='gold' and n==72
        if stress then
            -- The longest legal route, beyond even the suggested detour.
            path=require('board').route(g.bed,'RRRDDRDLLUULDDDRRRDRRRRULLUUURDRUU')
        end
        for _,step in ipairs(path) do player.fit(step) end
        assert(g.mode=='run' and g.flow.ready and #g.flow==#path)
        if mode=='gold' and n==9 then pourFrame('gameplay',15) end
        if mode=='gold' and n==96 then pourFrame('moon',37) end
        if stress then
            tap('x') tap('a') -- Skip, then edit the solved bed before timing a replay.
            local filled=0
            for i=1,g.bed.w*g.bed.h do
                if not g.bed.rocks[i] then
                    if not g.tiles[i] then player.go(i) tap('b') end
                    filled=filled+1
                end
            end
            print('Stress bed',n,filled,'pieces',#g.flow,'wet')
            assert(g.flow.ready and #g.flow==34 and filled==37)
            capture('full')
            bench('full',360)
            tap('x') bench('pour',258)
            assert(g.mode=='won' and g.flow.stars==3)
            bench('bloom',90)
            tap('start') move(0,1) tap('b') capture('beds')
            bench('map',360) tap('start')
        else
            for _=1,300 do
                if g.mode=='won' then break end
                tick()
            end
        end
        assert(g.mode=='won' and not g.warning)
        assert(g.best[n]==(silent and 1 or 3))
        if mode=='gold' and (n==26 or n==96 or n==beds.count) then
            for _=1,33 do tick() end
            capture('garden-'..n)
        end
        render() lg.present()
        tap('b')
    end
    assert(g.panel=='finish')
    capture(mode..'-finish')
    tap('b')
    assert(g.number==beds.remix and g.round==1)
    player.solve(g.bed.long)
    tap('b')
    assert(g.round==2 and g.streak==1 and g.record==1)
    player.fit(g.bed.short[1])
    if mode=='gold' then
        assert(calls>0) tap('back')
    else assert(calls==0,'muted run requested audio') end
    exit()
    collectgarbage()
    local s=lg.getStats()
    print(('PASS %s, %d beds, remix, save and exit, %d audio requests, max entry draw %.3f ms'):format(
        mode,beds.count,calls,peak))
    print(('MEMORY %d texture bytes, %d canvases, %.0f KiB Lua after collection'):format(
        s.texturememory,s.canvases,collectgarbage('count')))
end

function love.load(args) run(args) end
function love.errorhandler(message)
    io.stderr:write(debug.traceback(tostring(message)),'\n')
    os.exit(1)
end
