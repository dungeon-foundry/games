-- Headless real-time replay of the archived logic, controller and storage.
-- Budget two player decisions per second, advancing the game at 60 Hz.
local game = require 'game'
local gardens = require 'gardens'
local input = require 'input'
local save = require 'save'

return function(tests)
    assert(love.filesystem.createDirectory('beds'))
    local store=save.new(love.filesystem.getSaveDirectory()..'/beds')
    local g=game.new(function() end,store)
    assert(not g.warning and not g.best[1])
    local controls=input.new(g)
    local now=love.timer.getTime
    local start,frames,peak=now(),0,0
    local function tick()
        local count=g.mode=='play' and not g.panel and 30 or 1
        for _=1,count do
            frames=frames+1
            local wait=start+frames/60-now()
            if wait>0 then love.timer.sleep(wait) end
            local t=now()
            controls.update(1/60)
            game.update(g,1/60)
            peak=math.max(peak,now()-t)
        end
    end
    local player=dofile(tests..'/pilot.lua').new(g,{button=controls.pad,axis=controls.axis,tick=tick},true)
    print('Paced replay starting on a fresh save, quick routes, left stick')
    io.flush()
    for n=1,gardens.count do
        assert(g.number==n)
        player.solve(g.bed.short)
        assert(g.mode=='won' and g.best[n]==1 and not g.warning)
        if n%gardens.page==0 then
            print(('Bed %d, %d steps, %d edits, %.1f s wall'):format(n,player.steps,player.edits,now()-start))
            io.flush()
        end
        player.pad('b')
    end
    assert(g.panel=='finish')
    player.pad('b')
    assert(g.number==gardens.remix)
    player.pad('start') player.move(0,-1) player.pad('b')
    assert(g.quit and not g.warning and store.read().number==gardens.remix)
    local elapsed=now()-start
    local budget=(player.steps+player.edits)/2
    assert(elapsed>=budget and budget>=1800)
    print(('PASS paced campaign, %.2f s wall, %.1f s at two moves/edits per second, %d ticks, %.3f ms max update'):format(
        elapsed,budget,frames,peak*1000))
end
