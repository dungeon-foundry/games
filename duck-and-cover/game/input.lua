-- LÖVE uses SDL positions. KNULLI prints A on the right, B on the bottom.
local pad={dpup="up",dpdown="down",dpleft="left",dpright="right",
           b="egg",a="kick",y="quack",x="remote",start="pause",back="mute"}
local keys={up="up",down="down",left="left",right="right",w="up",a="left",s="down",d="right",
            z="egg",space="egg",x="kick",backspace="kick",c="quack",v="remote",
            escape="pause",["return"]="pause",m="mute"}
local input={held={},tap={}}
local devices={}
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
    if not (down.left or down.right or down.up or down.down) then
        for _,device in pairs(devices) do
            if device.dir and not device.wait then down[device.dir]=true end
        end
    end
    if new and down[new] and not input.held[new] then input.tap[new]=true end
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
function love.gamepadpressed(id,code) button(id,code,pad[code]) end
function love.gamepadreleased(id,code) button(id,code,nil) end

function love.gamepadaxis(id,axis,value)
    if axis~="leftx" and axis~="lefty" then return end
    local s=source(id)
    if axis=="leftx" then s.x=value else s.y=value end
    local x,y=math.abs(s.x),math.abs(s.y)
    -- One menu choice per deflection, even if the dominant axis changes.
    -- A held stick must also center after switching screens.
    if s.dir and (s.wait or not input.playing) and math.max(x,y)>=.35 then return end
    -- Engage at 55%, release below 35%. Diagonal jitter keeps the current
    -- axis until the other direction has a definite lead.
    local horizontal=x>=y
    if s.dir and math.abs(x-y)<.12 then
        horizontal=s.dir=="left" or s.dir=="right"
    end
    local dir=horizontal and (s.x>0 and "right" or "left") or (s.y>0 and "down" or "up")
    if (horizontal and x or y)<(dir==s.dir and .35 or .55) then dir=nil end
    if dir==s.dir then return end
    s.dir=dir
    if not dir then s.wait=false end
    sync(dir)
end

function input.transition(screen)
    input.playing=screen=="play"
    for _,device in pairs(devices) do
        for code in pairs(device.buttons) do device.buttons[code]=false end
        device.wait=device.dir~=nil
    end
    input.held,input.tap={},{}
end
function input.clear()
    devices={}
    input.transition()
end
return input
