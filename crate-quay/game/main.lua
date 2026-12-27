local game=require 'game'
local controls=require 'input'
local view=require 'view'
local g,input,controller,save

function love.load()
    love.filesystem.createDirectory('pier')
    save=require('save').new(love.filesystem.getSaveDirectory()..'/pier')
    local restored,bad=save.read()
    g=restored or game.new()
    g.readonly,g.warning=bad,bad
    input=controls.new(g)
    view.load()
end

local function checkpoint()
    if not g.dirty then return true end
    g.dirty,g.commit=false,false
    g.warning=g.readonly or not save.write(g)
    return not g.warning
end

function love.keypressed(k,_,again) if not again then input.key(k,true) end end
function love.keyreleased(k) input.key(k,false) end
function love.gamepadpressed(joy,button)
    controller=controller or joy
    if controller==joy then input.pad(button,true) end
end
function love.gamepadreleased(joy,button)
    if controller==joy then input.pad(button,false) end
end
function love.gamepadaxis(joy,axis,value)
    if not controller and math.abs(value)>=.52 and (axis=='leftx' or axis=='lefty') then controller=joy end
    if controller==joy then input.axis(axis,value) end
end
function love.focus(has)
    if not has and g then
        input=controls.new(g)
        game.pause(g)
        checkpoint()
    end
end
function love.joystickremoved(joy)
    if controller==joy then controller=nil love.focus(false) end
end
function love.update(dt)
    input.update(math.min(.1,dt))
    if g.motion and not g.panel then g.motion.age=g.motion.age+dt end
    -- Coalesce plain walking on the handheld. Browser tabs may close at any tick.
    if g.dirty and (webStatus or g.panel or g.commit) then
        if not checkpoint() and g.exit then game.confirmExit(g) end
    end
    if webStatus then webStatus(g.panel~=nil,false,g.exit) end
    if g.exit then love.event.quit() end
end
function love.draw() view.draw(g) end
function love.quit()
    if g and not g.exit then
        g.dirty=true
        if not checkpoint() then game.confirmExit(g) return true end
    end
end
