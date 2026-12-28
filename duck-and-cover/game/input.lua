-- LÖVE uses SDL positions. KNULLI prints A on the right, B on the bottom.
local pad={dpup="up",dpdown="down",dpleft="left",dpright="right",
           b="egg",a="kick",x="remote",start="pause",back="mute"}
local keys={up="up",down="down",left="left",right="right",w="up",a="left",s="down",d="right",
            z="egg",space="egg",x="kick",backspace="kick",v="remote",
            escape="pause",["return"]="pause",m="mute"}
local input={held={},tap={}}
local devices={}
local previousStick
local function source(id)
    if not devices[id] then devices[id]={buttons={},x=0,y=0} end
    return devices[id]
end

-- Merge duplicate sources before generating edges. Digital directions take
-- priority. Releasing one control never presses another held menu button.
local function sync(new)
    local down={}
    for _,device in pairs(devices) do
        for _,k in pairs(device.buttons) do if k then down[k]=true end end
    end
    if down.left or down.right or down.up or down.down then
        -- Don't hand control back to a drifting stick after a D-pad turn.
        if input.playing then
            input.tap.stick=nil
            for _,s in pairs(devices) do if s.dir then s.wait=true end end
        end
    else
        for _,device in pairs(devices) do
            if device.dir and not device.wait then
                down[device.dir]=true
                if input.playing then down.stick=device.dir end
            end
        end
    end
    if new and down[new] and not input.held[new] then
        if new==down.stick then
            -- A quick flick must start from a neutral simulation tick.
            -- Intermediate zeros during a release don't count as rest.
            if not previousStick then input.tap.stick=new end
        else input.tap[new]=true end
    end
    input.held=down
end

local function button(id,code,action)
    local buttons=source(id).buttons
    if action and buttons[code]~=nil then return end
    buttons[code]=action
    sync(action)
end
function love.keypressed(_,code,again)
    if keys[code] and not again then button("keyboard",code,keys[code]) end
end
function love.keyreleased(_,code) button("keyboard",code,nil) end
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
function love.gamepadpressed(joy,buttonName)
    if buttonName=='guide' then return end
    if buttonName=='start' and not webStatus then
        if start[joy] then return end
        start[joy]=true
        if menu[joy] then love.event.quit() return end
    end
    button(joy,buttonName,pad[buttonName])
end
function love.gamepadreleased(joy,buttonName)
    if buttonName=='start' then start[joy]=nil end
    button(joy,buttonName,nil)
end

local function stick(s,x,y)
    s.x,s.y=x,y
    x,y=math.abs(x),math.abs(y)
    -- One menu choice per deflection, even if the dominant axis changes.
    -- A held stick must also center after switching screens.
    if math.max(x,y)<.35 then s.wait=false
    elseif s.wait or (s.dir and not input.playing) then return end
    -- Release earlier in play. Keep a small lead for diagonal jitter.
    local horizontal=x>=y
    if s.dir and math.abs(x-y)<.12 then
        horizontal=s.dir=="left" or s.dir=="right"
    end
    local dir=horizontal and (s.x>0 and "right" or "left") or (s.y>0 and "down" or "up")
    if (horizontal and x or y)<(dir==s.dir and .45 or .55) then dir=nil end
    if dir==s.dir then return end
    s.dir=dir
    sync(dir)
end

function love.gamepadaxis(id,axis,value)
    local s=source(id)
    if axis=="leftx" then stick(s,value,s.y)
    elseif axis=="lefty" then stick(s,s.x,value) end
end

local function sample(id,s)
    stick(s,id:getGamepadAxis("leftx"),id:getGamepadAxis("lefty"))
end
function love.joystickadded(id)
    if id:isGamepad() then
        local s=source(id)
        s.wait=true
        sample(id,s)
    end
end
function input.poll()
    -- A missing axis event must not keep walking. Read both axes together.
    for id,s in pairs(devices) do
        if id~="keyboard" and id:isGamepad() then sample(id,s) end
    end
end

function input.consume()
    previousStick=input.held.stick
    local tap=input.tap
    if next(tap) then input.tap={} end
    return input.held,tap
end

function input.transition(screen)
    previousStick=nil
    input.playing=screen=="play"
    for _,device in pairs(devices) do
        for code in pairs(device.buttons) do device.buttons[code]=false end
        device.wait=device.wait or device.dir~=nil
    end
    input.held,input.tap={},{}
end
function input.clear()
    menu,start={},{}
    devices={}
    input.transition()
    for _,id in ipairs(love.joystick.getJoysticks()) do love.joystickadded(id) end
end
return input
