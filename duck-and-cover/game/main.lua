local App=require "app"
local Save=require "save"
local draw=require "draw"
local app
local input=require "input"
local debt,focused=0,true
local function suspend()
    if app then
        input.clear()
        debt=0
        app:pauseGame()
    end
end
love.joystickremoved=suspend
function love.focus(has)
    if focused==has then return end
    focused=has
    if not has then suspend()
    else input.clear() end
end

function love.load()
    print("Duck & Cover graphics",love.graphics.getRendererInfo())
    io.stdout:flush()
    love.graphics.setDefaultFilter("nearest","nearest")
    require("art").init()
    love.filesystem.createDirectory("pond")
    local data=Save.load(love.filesystem.getSaveDirectory().."/pond")
    app=App.new(data,require("sound")(),os.time())
    input.clear()
end

function love.update(dt)
    if not focused then return end
    input.poll()
    -- Measure delivered frames before limiting simulation catch-up. Ignore
    -- menu time and keep the worst interval until the meter is reset.
    local m=app.meter
    if m and app.screen=="play" then
        m.frames,m.seconds=m.frames+1,m.seconds+dt
        m.peak=math.max(m.peak,dt)
        if m.seconds>=1 then
            m.label=("%.0f FPS %.1f MS %.0f MAX"):format(m.frames/m.seconds,1000*m.seconds/m.frames,1000*m.peak)
            m.frames,m.seconds=0,0
        end
    end
    debt=math.min(debt+dt,0.1)
    while debt>=1/60 do
        local screen=app.screen
        local d=app.data
        local seq,mute,stage,rivals,waves=d.seq,d.mute,d.stage,d.rivals,d.waves
        app:tick(input.consume())
        if webStatus then
            -- A completed stage or explicit save already rotated the backup.
            if d.seq==seq and (mute~=d.mute or stage~=d.stage or rivals~=d.rivals or waves~=d.waves) then
                app:save()
            end
            webStatus(app.screen=="pause",false,app.quit,app.screen=="home")
        end
        if screen~=app.screen then input.transition(app.screen) end
        debt=debt-1/60
        if app.quit then love.event.quit() return end
    end
end

function love.quit()
    if not app or app.quit then return end
    if webStatus then suspend()
    else
        -- A failed save can be retried with Start while Menu stays held.
        input.transition()
        debt=0
    end
    app:exit()
    return not app.quit
end

function love.draw() draw(app) end
