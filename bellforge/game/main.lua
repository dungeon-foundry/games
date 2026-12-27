local game=require 'game'
local controls=require 'input'
local view=require 'view'
local sound=require 'sound'
local g,input,controller,save

function love.load()
    love.filesystem.createDirectory('forge')
    save=require('save').new(love.filesystem.getSaveDirectory()..'/forge')
    local restored,bad=save.read()
    g=game.new(restored)
    g.readonly,g.warning=bad,bad
    input,controller=controls.new(g),nil
    view.load()
    sound.load()
end

local function checkpoint()
    if not g.dirty then return end
    g.dirty=false
    g.warning=g.readonly or not save.write(g)
    if g.exit and g.warning then game.confirmExit(g) end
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
    if not controller and (axis=='leftx' or axis=='lefty') then
        if math.abs(value)>=.52 then controller=joy
        elseif input.stickActive() then input.axis(axis,value) end
    end
    if controller==joy then input.axis(axis,value) end
end
function love.focus(has)
    if not has and g then
        input=controls.new(g,input.stickActive())
        game.pause(g)
        checkpoint()
    end
end
function love.joystickadded(joy)
    if g and not controller and joy:isGamepad() then
        local x,y=joy:getGamepadAxis('leftx'),joy:getGamepadAxis('lefty')
        input=controls.new(g,math.max(math.abs(x),math.abs(y))>.32)
    end
end
function love.joystickremoved(joy)
    if controller==joy then controller=nil love.focus(false) end
end
function love.update(dt)
    input.update()
    game.update(g,math.min(.1,dt))
    checkpoint()
    if webStatus then webStatus(g.panel=='pause',false,g.exit) end
    if g.exit then love.event.quit() end
end
function love.draw() view.draw(g) end
function love.quit()
    if g and (not g.exit or g.dirty) then
        g.exit,g.dirty=true,true
        checkpoint()
        return not g.exit
    end
end
