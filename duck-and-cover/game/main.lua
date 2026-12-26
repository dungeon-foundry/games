local App=require "app"
local Save=require "save"
local draw=require "draw"
local app
local input=require "input"
local debt=0
function love.focus(has)
    if not has and app then
        input.clear()
        debt=0
        app:pauseGame()
    end
end
function love.joystickremoved() love.focus(false) end

function love.load()
    print("Duck & Cover graphics",love.graphics.getRendererInfo())
    io.stdout:flush()
    love.graphics.setDefaultFilter("nearest","nearest")
    require("art").init()
    love.filesystem.createDirectory("pond")
    local data=Save.load(love.filesystem.getSaveDirectory().."/pond")
    app=App.new(data,require("sound")(),os.time())
end

function love.update(dt)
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
        app:tick(input.held,input.tap)
        if screen~=app.screen then input.transition(app.screen)
        elseif next(input.tap) then input.tap={} end
        debt=debt-1/60
        if app.quit then love.event.quit() return end
    end
end

function love.quit()
    if not app or app.quit then return end
    love.focus(false)
    app:exit()
    return not app.quit
end

function love.draw() draw(app) end
