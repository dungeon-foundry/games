local App = require "app"
local Input = require "input"
local draw = require "draw"
local G = love.graphics
local app, sheet, quads
local height=require("ink").height

function love.load()
    print("Sunken Summit graphics",G.getRendererInfo())
    io.stdout:flush()
    G.setDefaultFilter("nearest","nearest")
    local rgba
    rgba,quads=require("art")()
    sheet=G.newImage(love.image.newImageData(1024,height,"rgba8",rgba))
    for key,p in pairs(quads) do
        quads[key]=G.newQuad(p.x,p.y,p.w,p.h,1024,height)
    end
    love.filesystem.createDirectory("climb")
    app=App.new(love.filesystem.getSaveDirectory().."/climb",require("sound")())
end

local function sprite(key,x,y,flip,alpha)
    local quad=quads[key]
    G.setColor(1,1,1,alpha or 1)
    if flip then
        local _,_,width=quad:getViewport()
        G.draw(sheet,quad,x+width,y,0,-1,1)
    else
        G.draw(sheet,quad,x,y)
    end
end

function love.draw()
    G.push()
    G.scale(2,2)
    draw(app,sprite)
    G.pop()
end

function love.update(dt)
    local g,mute=app.game,app.data.mute
    local last,x,fireflies,passed
    if g then last,x,fireflies,passed=g.last,g.safeX,g.fireflies,g.passed end
    app:update(dt)
    if webStatus then
        g=app.game
        -- A slow frame can both choose a climb and collect on its first tick.
        if g and ((fireflies or app.data.fireflies)~=g.fireflies or
            last and (last~=g.last or x~=g.safeX or passed~=g.passed or mute~=app.data.mute)) then
            -- The browser warns on autosave failure. Only Save + Exit can offer to quit.
            require("save").write(app.data,g)
        end
        webStatus(app.mode~="play",false,app.quit,app.mode=="choose")
    end
    if app.quit then love.event.quit() end
end

function love.keypressed(_,key,repeatKey)
    if not repeatKey then app.pad:button(Input.keys[key],true,key) end
end
function love.keyreleased(_,key) app.pad:button(Input.keys[key],false,key) end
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
function love.gamepadpressed(joy,key)
    if key=='guide' then return end
    if key=='start' and not webStatus then
        if start[joy] then return end
        start[joy]=true
        if menu[joy] then love.event.quit() return end
    end
    app.pad:button(Input.pad[key],true,joy)
end
function love.gamepadreleased(joy,key)
    if key=='start' then start[joy]=nil end
    app.pad:button(Input.pad[key],false,joy)
end
function love.gamepadaxis(_,name,value) app.pad:axis(name,value) end
function love.focus(active)
    if not active then menu,start={},{} end
    if app and not active then app:pause() end
end
function love.joystickremoved() love.focus(false) end

function love.quit()
    if app and not app.quit then
        if webStatus then app:pause() else app.pad=Input.new() end
        app:exit()
        return not app.quit
    end
end
