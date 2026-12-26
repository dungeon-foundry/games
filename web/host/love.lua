-- Emscripten uses WASI ENOENT (44). The native readers deliberately lock
-- saves on every error other than a missing file (POSIX ENOENT is 2).
local open=io.open
function io.open(...)
    local file,err,code=open(...)
    return file,err,code==44 and 2 or code
end

local buttons={[0]='a','b','x','y',[8]='back',[9]='start',
               [12]='dpup',[13]='dpdown',[14]='dpleft',[15]='dpright'}
-- Duck polls both axes as well as handling motion events. Keep one virtual
-- standard controller, using the same samples as the browser's neutral gate.
local pad={leftx=0,lefty=0}
function pad:isGamepad() return true end
function pad:getGamepadAxis(axis) return self[axis] end
love.joystick={getJoysticks=function() return webPad() and {pad} or {} end}

function webInput(index,value)
    if index==-1 then
        -- A queued key (e.g. Shift in Shift+Tab) must not act on the pause menu.
        pad.leftx,pad.lefty=0,0
        love.event.clear()
        love.focus(false)
        love.focus(true)
    elseif index==-2 then love.joystickremoved(pad)
    elseif index>=16 then
        local axis=index==16 and 'leftx' or 'lefty'
        pad[axis]=value
        love.gamepadaxis(pad,axis,value)
    elseif value~=0 then love.gamepadpressed(pad,buttons[index])
    else love.gamepadreleased(pad,buttons[index]) end
end

-- requestAnimationFrame already paces the browser.
love.timer.sleep=function() end
-- SDL sends a focus loss when it first creates the WebGL surface. The host
-- forwards actual blur and visibility changes through webInput instead.
love.handlers.focus=function() end
function love.errorhandler(message)
    print("Game error: "..debug.traceback(message,2))
end

local positions={B=0,A=1,Y=2,X=3}
function webFace(key) return webLetter(positions[key]) end
