package.path='game/?.lua'
local ffi=require'ffi'
ffi.cdef[[
int SDL_Init(unsigned int); void SDL_Quit(void); const char *SDL_GetError(void);
void *SDL_CreateWindow(const char*,int,int,int,int,unsigned);
void *SDL_CreateRenderer(void*,int,unsigned); int SDL_RenderSetLogicalSize(void*,int,int);
void *SDL_CreateTexture(void*,unsigned,int,int,int);
int SDL_UpdateTexture(void*,void*,const void*,int); int SDL_RenderClear(void*);
int SDL_RenderCopy(void*,void*,void*,void*); void SDL_RenderPresent(void*);
int SDL_PollEvent(void*); int SDL_PushEvent(void*); void SDL_Delay(unsigned);
uint64_t SDL_GetPerformanceCounter(void); uint64_t SDL_GetPerformanceFrequency(void);
void *SDL_GameControllerOpen(int); int SDL_NumJoysticks(void); void SDL_GameControllerClose(void*);
typedef struct {int freq; uint16_t format; uint8_t channels,silence; uint16_t samples,padding; uint32_t size; void *callback,*userdata;} Audio;
unsigned SDL_OpenAudioDevice(const char*,int,const Audio*,Audio*,int);
void SDL_PauseAudioDevice(unsigned,int); int SDL_QueueAudio(unsigned,const void*,unsigned); unsigned SDL_GetQueuedAudioSize(unsigned);
]]
local s=ffi.load('../Frameworks/libSDL2.dylib')
local function check(x) if x==nil or x==-1 then error(ffi.string(s.SDL_GetError())) end return x end
local driver=rawget(_G,'playback')
check(s.SDL_Init(0x20))
local padOK=not driver and s.SDL_Init(0x2000)==0
local audioOK=s.SDL_Init(0x10)==0
local window=check(s.SDL_CreateWindow("Tiny Dungeon",0x2fff0000,0x2fff0000,640,480,driver and 8 or 36))
local screen=check(s.SDL_CreateRenderer(window,-1,driver and 1 or 0))
check(s.SDL_RenderSetLogicalSize(screen,320,240))
local tex=check(s.SDL_CreateTexture(screen,0x16362004,1,320,240))
local audio=ffi.new('Audio',{22050,0x8010,1,0,512})
local device=audioOK and s.SDL_OpenAudioDevice(nil,0,audio,nil,0) or 0
if device~=0 then s.SDL_PauseAudioDevice(device,0) end
local keys={[82]='u',[81]='d',[80]='l',[79]='r',[26]='u',[22]='d',[4]='l',[7]='r',[29]='a',[44]='a',[27]='b',[225]='b',[40]='start',[41]='start',[16]='mute'}
local pad={[0]='a',[1]='b',[6]='start',[11]='u',[12]='d',[13]='l',[14]='r',[4]='mute'}
local controller
local function connect(id) if controller==nil then controller=s.SDL_GameControllerOpen(id) end end
if padOK then for i=0,s.SDL_NumJoysticks()-1 do connect(i) end end
local ev=ffi.new('uint32_t[16]')
local bytes=ffi.cast('uint8_t*',ev)
local held,press={},{}
local freq=tonumber(s.SDL_GetPerformanceFrequency())
local function clock() return tonumber(s.SDL_GetPerformanceCounter())/freq end
local ink=require'ink'
local game=require'game'
local function play(a)
 if driver then driver.sample(a) end
 if device~=0 and s.SDL_GetQueuedAudioSize(device)<4500 then if s.SDL_QueueAudio(device,a,ffi.sizeof(a))<0 then device=0 end end
end
local g=game.new(play)
g.silent=device==0
if driver then driver.begin(g,s,keys,pad,clock,device) end
local old=clock()
local debt=1/60
while not g.quit do
 if driver and not driver.pending then driver.input(g) driver.pending=true end
 while s.SDL_PollEvent(ev)~=0 do
  local t=ev[0]
  if t==256 then held={} press={} game.close(g)
  elseif t==512 and bytes[12]==13 then held={} press={} game.blur(g)
  elseif t==0x653 then connect(ev[2])
  elseif t==0x654 then
   if controller~=nil then s.SDL_GameControllerClose(controller) controller=nil end
   held={} game.blur(g)
  elseif t==768 or t==769 or t==0x651 or t==0x652 then
   local k
   if t<800 then k=keys[ev[4]] else k=pad[bytes[12]] end
   if k then
    if t>800 and g.swap==1 then
     if k=='a' then k='b' elseif k=='b' then k='a' end
    end
    local down=t==768 or t==0x651
    if down and not held[k] and (t~=768 or bytes[13]==0) then press[k]=true end
    held[k]=down
   end
  end
 end
 local now=clock()
 if driver and driver.fast then debt=1/60 else debt=math.min(.1,debt+now-old) end
 old=now
 if g.quit then break end
 if debt>=1/60 then
  repeat
   if driver then driver.step(g,held,press) end
   local swap=g.swap
   game.tick(g,held,press)
   if swap~=g.swap then held={} end
   press={}
   debt=debt-1/60
  until debt<1/60 or g.quit
  game.draw(g)
  check(s.SDL_UpdateTexture(tex,nil,ink.pixels,1280))
  check(s.SDL_RenderClear(screen))
  check(s.SDL_RenderCopy(screen,tex,nil,nil))
  s.SDL_RenderPresent(screen)
  if driver then driver.frame(g,ink,clock) driver.pending=false end
 else s.SDL_Delay(1) end
end
if driver then driver.finish(g) end
s.SDL_Quit()
