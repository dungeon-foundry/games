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
function love.mousepressed(x,y,button,touch)
    if touch then return end
    if button==1 and g.previous and not g.panel then
        input.click(view.resultAction(x/2,y/2))
    elseif button==1 then input.click('undo')
    elseif button==2 then input.click('ok') end
end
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
    if not controller and math.abs(value)>=.52 and (axis=='leftx' or axis=='lefty') then controller=joy end
    if controller==joy then input.axis(axis,value) end
end
function love.focus(has)
    if not has then menu,start={},{} end
    if not has and g then
        input=controls.new(g)
        game.pause(g)
        checkpoint()
    end
end
function love.joystickremoved(joy)
    menu[joy],start[joy]=nil,nil
    if controller==joy then controller=nil love.focus(false) end
end
function love.update(dt)
    input.update(math.min(.1,dt))
    game.update(g,dt)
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
