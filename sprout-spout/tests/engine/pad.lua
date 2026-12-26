-- SDL virtual game controller, local to this test process. Drive the same
-- gamepad events as the runtime and ignore input from any other source.
local ffi=require 'ffi'
ffi.cdef[[
int SDL_JoystickAttachVirtual(int type, int axes, int buttons, int hats);
int SDL_JoystickDetachVirtual(int index);
void *SDL_JoystickOpen(int index);
int SDL_JoystickInstanceID(void *pad);
int SDL_JoystickSetVirtualAxis(void *pad, int axis, short value);
int SDL_JoystickSetVirtualButton(void *pad, int button, unsigned char down);
void SDL_JoystickClose(void *pad);
]]
local sdl=ffi.C
local buttons={a=0,b=1,x=2,y=3,back=4,start=6,dpup=11,dpdown=12,dpleft=13,dpright=14}
local axes={leftx=0,lefty=1,rightx=2}
local index,pad,controller
local host={}

local function pump()
    love.event.pump()
    for event,joy,k,v in love.event.poll() do
        if event=='joystickadded' then
            local _,id=joy:getID()
            -- LÖVE numbers SDL instances starting at one.
            if id==sdl.SDL_JoystickInstanceID(pad)+1 then
                assert(joy:isGamepad())
                controller=joy
            end
        elseif controller and joy==controller and (event=='joystickremoved' or
                event=='gamepadaxis' or event=='gamepadpressed' or event=='gamepadreleased') then
            love[event](joy,k,v)
        end
    end
end
function host.attach()
    index=sdl.SDL_JoystickAttachVirtual(1,6,15,0)
    assert(index>=0)
    pad=sdl.SDL_JoystickOpen(index)
    assert(pad~=nil)
    pump()
    assert(controller,'virtual pad not mapped')
end
function host.detach(quitting)
    sdl.SDL_JoystickClose(pad)
    assert(sdl.SDL_JoystickDetachVirtual(index)==0)
    if not quitting then pump() end
    controller=nil
end
function host.button(name,down)
    assert(sdl.SDL_JoystickSetVirtualButton(pad,buttons[name],down and 1 or 0)==0)
    pump()
end
function host.axis(name,value)
    assert(sdl.SDL_JoystickSetVirtualAxis(pad,axes[name],value*32767)==0)
    pump()
end
function host.tick() love.update(1/60) end
return host
