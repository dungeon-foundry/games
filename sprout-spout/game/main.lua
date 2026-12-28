local game = require 'game'
local view = require 'view'
local controls = require 'input'
local sound = require 'sound'
local save = require 'save'
local g,input,controller

function love.load()
    view.load()
    sound.load()
    love.filesystem.createDirectory('beds')
    g=game.new(sound.play,save.new(love.filesystem.getSaveDirectory()..'/beds'))
    input=controls.new(g)
end
function love.keypressed(k,_,again)
    if not again then input.key(k,true) end
end
function love.keyreleased(k) input.key(k,false) end
-- SDL2 can delay Guide-up. Use the mapped physical edges in queue order.
local menu,start={},{}
function love.joystickpressed(joy,index)
    if not joy.getGamepadMapping then return end
    local kind,id=joy:getGamepadMapping('guide')
    if kind=='button' and id==index then menu[joy]=index end
end
function love.joystickreleased(joy,index)
    if menu[joy]==index then menu[joy]=nil end
end
function love.gamepadpressed(joy,button)
    if button=='guide' then return end
    if button=='start' and not webStatus then
        if start[joy] then return end
        start[joy]=true
        if menu[joy] then love.event.quit() return end
    end
    controller=controller or joy
    if controller==joy then input.pad(button,true) end
end
function love.gamepadreleased(joy,button)
    if button=='start' then start[joy]=nil end
    if controller==joy then input.pad(button,false) end
end
function love.gamepadaxis(joy,axis,value)
    if axis~='leftx' and axis~='lefty' then return end
    if not controller and math.abs(value)>=.52 then controller=joy end
    if controller==joy then input.axis(axis,value) end
end
function love.focus(has)
    if not has then menu,start={},{} end
    if not has and g then input.reset() game.pause(g) end
end
function love.joystickremoved(joy)
    menu[joy],start[joy]=nil,nil
    if controller==joy then controller=nil love.focus(false) end
end
function love.update(dt)
    dt=math.min(.1,dt)
    local cursor=g.cursor
    input.update(dt)
    game.update(g,dt)
    if webStatus then
        if g.dirty or g.cursor~=cursor then game.checkpoint(g) end
        webStatus(g.panel~=nil,false,g.quit)
    end
    if g.quit then love.event.quit() end
end
function love.draw() view.draw(g) end
function love.quit()
    if not g or g.quit then return end
    game.exit(g)
    return not g.quit
end
