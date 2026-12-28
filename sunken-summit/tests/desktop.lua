-- Isolated fallback host for the unmodified game's callbacks. SDL2 software
-- rasterization, virtual gamepad, dummy audio. No window and no LÖVE runtime.
local ffi=require "ffi"
ffi.cdef[[
typedef struct { int x,y,w,h; } Rect;
typedef struct { uint32_t type, time; int id; uint8_t key,state,pad1,pad2; int16_t value; uint8_t pad[46]; } Event;
typedef struct { int freq; uint16_t format; uint8_t channels, silence; uint16_t samples, padding; uint32_t size; void *callback, *userdata; } AudioSpec;
int SDL_Init(uint32_t);
const char *SDL_GetError(void);
void SDL_Quit(void);
void *SDL_CreateRGBSurfaceWithFormat(uint32_t,int,int,int,uint32_t);
void *SDL_CreateSoftwareRenderer(void *);
void *SDL_CreateTexture(void *,uint32_t,int,int,int);
int SDL_UpdateTexture(void *,const Rect *,const void *,int);
int SDL_SetTextureBlendMode(void *,int);
int SDL_SetTextureAlphaMod(void *,uint8_t);
int SDL_RenderCopyEx(void *,void *,const Rect *,const Rect *,double,const void *,int);
int SDL_RenderReadPixels(void *,const Rect *,uint32_t,void *,int);
void SDL_RenderPresent(void *);
void SDL_DestroyRenderer(void *);
void SDL_FreeSurface(void *);
void *SDL_RWFromFile(const char *,const char *);
int SDL_SaveBMP_RW(void *,void *,int);
int SDL_JoystickAttachVirtual(int,int,int,int);
int SDL_JoystickDetachVirtual(int);
void *SDL_GameControllerOpen(int);
void *SDL_GameControllerGetJoystick(void *);
void SDL_GameControllerClose(void *);
int SDL_JoystickInstanceID(void *);
int SDL_JoystickSetVirtualAxis(void *,int,int16_t);
int SDL_JoystickSetVirtualButton(void *,int,uint8_t);
const char *SDL_GameControllerGetStringForButton(int);
const char *SDL_GameControllerGetStringForAxis(int);
int SDL_PollEvent(Event *);
const char *SDL_GetCurrentAudioDriver(void);
uint32_t SDL_OpenAudioDevice(const char *,int,const AudioSpec *,AudioSpec *,int);
int SDL_QueueAudio(uint32_t,const void *,uint32_t);
void SDL_ClearQueuedAudio(uint32_t);
uint32_t SDL_GetQueuedAudioSize(uint32_t);
void SDL_CloseAudioDevice(uint32_t);
uint64_t SDL_GetPerformanceFrequency(void);
uint64_t SDL_GetPerformanceCounter(void);
]]
local sdl=ffi.load(os.getenv("SDL2_LIB") or "/opt/homebrew/lib/libSDL2.dylib")
local function check(ok)
    if not ok then error(ffi.string(sdl.SDL_GetError()),2) end
end
local home=assert(os.getenv("SUMMIT_HOME"))
assert(os.getenv("SDL_AUDIODRIVER")=="dummy")
check(sdl.SDL_Init(0x2000+0x10)==0)
local Host={draws=0,plays=0,clips=0}
local G={}
love={graphics=G,image={},sound={},audio={},filesystem={},event={}}
function love.filesystem.getSaveDirectory() return home end
function love.filesystem.createDirectory(path) assert(path=="climb") end
function love.event.quit() Host.quit=true end

local hz=tonumber(sdl.SDL_GetPerformanceFrequency())
function Host.now() return tonumber(sdl.SDL_GetPerformanceCounter())/hz end

local rgba=0x16762004
local surface=sdl.SDL_CreateRGBSurfaceWithFormat(0,640,480,32,rgba)
check(surface~=nil)
local renderer=sdl.SDL_CreateSoftwareRenderer(surface)
check(renderer~=nil)
local dst,alpha=ffi.new("Rect"),255
function G.getRendererInfo() return "SDL2 offscreen fallback" end
function G.setDefaultFilter(a,b) assert(a=="nearest" and b=="nearest") end
function love.image.newImageData(w,h,fmt,bytes)
    assert(w==1024 and h==1280 and fmt=="rgba8" and #bytes==4*w*h)
    return bytes
end
function G.newImage(bytes)
    local texture=sdl.SDL_CreateTexture(renderer,rgba,0,1024,1280)
    check(texture~=nil)
    check(sdl.SDL_UpdateTexture(texture,nil,bytes,4096)==0)
    check(sdl.SDL_SetTextureBlendMode(texture,1)==0)
    return texture
end
local function viewport(q) return q.r.x,q.r.y,q.r.w,q.r.h end
local regions={}
function G.newQuad(x,y,w,h,sw,sh)
    assert(x>=0 and y>=0 and x+w<=sw and y+h<=sh)
    for _,q in ipairs(regions) do
        assert(x+w<=q.x or q.x+q.w<=x or y+h<=q.y or q.y+q.h<=y,"overlapping sprites")
    end
    local r=ffi.new("Rect",x,y,w,h)
    regions[#regions+1]=r
    return {r=r,getViewport=viewport}
end
function G.push() Host.draws=0 end
function G.pop() sdl.SDL_RenderPresent(renderer) end
function G.scale(x,y) assert(x==2 and y==2) end
function G.setColor(r,g,b,a)
    assert(r==1 and g==1 and b==1 and a>=0 and a<=1)
    alpha=math.floor(a*255+.5)
end
function G.draw(tex,q,x,y,angle,sx)
    local flip=sx==-1
    dst.x,dst.y=(x-(flip and q.r.w or 0))*2,y*2
    dst.w,dst.h=q.r.w*2,q.r.h*2
    check(sdl.SDL_SetTextureAlphaMod(tex,alpha)==0)
    check(sdl.SDL_RenderCopyEx(renderer,tex,q.r,dst,0,nil,flip and 1 or 0)==0)
    Host.draws=Host.draws+1
end
-- Check the actual 640 x 480 composite. Each cap has a dark five-column
-- glyph, plus an unlit dot opposite it in the four-button diamond.
local letters={A={126,9,9,9,126},B={127,73,73,73,54},X={99,20,8,20,99},Y={3,4,120,4,3}}
local function labels(name)
    local pixels=ffi.new("uint8_t[?]",640*480*4)
    check(sdl.SDL_RenderReadPixels(renderer,nil,rgba,pixels,640*4)==0)
    local function rgb(x,y)
        local k=(y*2*640+x*2)*4
        return pixels[k]*65536+pixels[k+1]*256+pixels[k+2]
    end
    local function cap(s,x,y,dx,dy)
        assert(rgb(x+dx,y+dy)==0x857699,"position of "..s)
        for i,col in ipairs(letters[s]) do
            for j=0,6 do
                assert((rgb(x+i-3,y+j-3)==0x17142e)==(math.floor(col/2^j)%2==1),"glyph "..s)
            end
        end
    end
    -- Sample the leafy cap, red fruit and a seed on the rendered counter.
    if name=="intro" or name=="pause" then
        local x,y=132,8
        if name=="pause" then x,y=84,208 end
        assert(rgb(x+5,y+1)==0x44b67c and rgb(x+8,y+7)==0xff5151
            and rgb(x+9,y+7)==0xffec94,"strawberry counter")
    end
    if name:match("^harbor") then
        -- The old opaque sky replaced nearly every pixel along this row.
        local flat=0
        for x=0,319 do
            if rgb(x,121)==rgb(0,121) then flat=flat+1 end
        end
        assert(flat<160,"harbor cuts across the scenery")
        local level=Host.app.game.route.level
        for _,y in ipairs{198,239} do
            local water=rgb(210,y)
            assert((math.floor(water/65536)>water%256)==(level==3),"harbor palette")
        end
        -- Rock below the right-hand pines and basalt, above the village.
        if level>1 then
            assert(rgb(292,116)==(level==2 and 0x142344 or 0x321732),"unsupported cliff")
        end
    elseif name=="pause" or name=="failed" then
        cap("A",93,163,-12,0)
        cap("B",178,166,0,-12)
        if name=="pause" then cap("X",90,182,0,12) cap("Y",175,185,12,0) end
    elseif name=="apex" then
        -- The headlamp must survive compositing the HUD at the final apex.
        local g=Host.app.game
        local x,y=math.floor(g.x+.5),math.floor(g.y+.5)-35
        for u=x-10,x+10 do
            if rgb(u,y)==0x79f6fc then return end
        end
        error("hidden hunter at final apex")
    elseif name=="approach" then
        -- The lighthouse sits behind the last three walkable stones.
        local peak=require "peak"
        local cam=math.floor(Host.app.game.camera+.5)
        for id=peak.routes[1].top-3,peak.routes[1].top-1 do
            local p=peak.routes[1].ledges[id]
            for x=p.x+3,p.x+p.w-4 do
                assert(rgb(x,p.y+2-cam)==0xfff6b0,"hidden summit stone "..id)
            end
        end
    elseif name=="intro" then cap("B",53,157,0,-12)
    elseif name=="beacon" then cap("B",134,208,0,-12) end
end
function Host.capture(name)
    love.draw()
    labels(name)
    local file=sdl.SDL_RWFromFile(home.."/"..name..".bmp","wb")
    check(file~=nil and sdl.SDL_SaveBMP_RW(surface,file,1)==0)
end

-- Keep the dummy queue paused. Validate the actual generated PCM and count
-- submissions even when the simulation runs many times faster than real time.
assert(ffi.string(sdl.SDL_GetCurrentAudioDriver())=="dummy")
local audio=sdl.SDL_OpenAudioDevice(nil,0,ffi.new("AudioSpec",22050,0x8010,1,0,512),nil,0)
check(audio~=0)
function love.sound.newSoundData(n,rate,bits,channels)
    assert(n>0 and rate==22050 and bits==16 and channels==1)
    local pcm,peak=ffi.new("short[?]",n),0
    return {pcm=pcm,n=n,setSample=function(_,i,v)
        assert(i>=0 and i<n and v>=-1 and v<=1)
        pcm[i]=v*32767
        peak=math.max(peak,math.abs(v))
        if i==n-1 then assert(peak>.025 and peak<.8 and pcm[0]==0 and pcm[i]==0) end
    end}
end
function love.audio.stop() sdl.SDL_ClearQueuedAudio(audio) end
function love.audio.newSource(d,mode)
    assert(mode=="static")
    Host.clips=Host.clips+1
    return {stop=love.audio.stop,play=function()
        check(sdl.SDL_QueueAudio(audio,d.pcm,d.n*2)==0)
        assert(sdl.SDL_GetQueuedAudioSize(audio)>0)
        Host.plays=Host.plays+1
    end}
end

local index,controller,pad,id
local event=ffi.new("Event")
local function pump()
    while sdl.SDL_PollEvent(event)~=0 do
        if event.id==id then
            local t=event.type
            if t==0x650 then
                love.gamepadaxis(id,ffi.string(sdl.SDL_GameControllerGetStringForAxis(event.key)),event.value/32767)
            elseif t==0x651 or t==0x652 then
                local fn=t==0x651 and love.gamepadpressed or love.gamepadreleased
                fn(id,ffi.string(sdl.SDL_GameControllerGetStringForButton(event.key)))
            elseif t==0x654 then love.joystickremoved(id) end
        end
    end
end
function Host.attach()
    index=sdl.SDL_JoystickAttachVirtual(1,6,15,0)
    check(index>=0)
    controller=sdl.SDL_GameControllerOpen(index)
    check(controller~=nil)
    pad=sdl.SDL_GameControllerGetJoystick(controller)
    id=sdl.SDL_JoystickInstanceID(pad)
    pump()
end
function Host.detach()
    sdl.SDL_GameControllerClose(controller)
    check(sdl.SDL_JoystickDetachVirtual(index)==0)
    pump()
end
local button={B=0,A=1,Y=2,X=3,select=4,start=6,up=11,down=12,left=13,right=14}
function Host.set(key,down)
    check(sdl.SDL_JoystickSetVirtualButton(pad,button[key],down and 1 or 0)==0)
    pump()
end
function Host.axis(n,v)
    check(sdl.SDL_JoystickSetVirtualAxis(pad,n,v*32767)==0)
    pump()
end
function Host.frame(dir,jump,hz)
    if Host.stick then Host.axis(0,dir)
    else Host.set("left",dir<0) Host.set("right",dir>0) end
    Host.set("B",jump)
    love.update(1/(hz or 60))
end
function Host.tap(key)
    if Host.stick and (key=="up" or key=="down") then
        Host.axis(1,key=="up" and -1 or 1)
        Host.axis(1,0)
    else
        Host.set(key,true)
        Host.set(key,false)
    end
    love.update(1/60)
end
function Host.close()
    sdl.SDL_CloseAudioDevice(audio)
    sdl.SDL_DestroyRenderer(renderer)
    sdl.SDL_FreeSurface(surface)
    sdl.SDL_Quit()
end

local App=require "app"
local new=App.new
function App.new(...)
    Host.app=new(...)
    return Host.app
end
require "main"
require "conf"
local config={window={},modules={}}
love.conf(config)
assert(config.identity=="sunken-summit" and config.version=="11.5")
assert(config.window.title=="Sunken Summit")
assert(config.window.width==640 and config.window.height==480 and config.window.vsync==1)
love.load()
Host.attach()
return Host
