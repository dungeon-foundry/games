-- Provisional LÖVE 11.5 + LuaJIT host. The game and art use the Mac build's modules.
local ffi=require'ffi'
local game=require'game'
local ink=require'ink'
local frame,pixels,texture,g
local sources={}
local function sound(samples)
 if not love.audio then return end
 if not sources[samples] then
  local data=love.sound.newSoundData(ffi.sizeof(samples)/2,22050,16,1)
  ffi.copy(data:getFFIPointer(),samples,ffi.sizeof(samples))
  sources[samples]=love.audio.newSource(data,'static')
 end
 local source=sources[samples]
 source:stop()
 source:play()
end
function love.load()
 love.filesystem.createDirectory('trails')
 require('save').directory=love.filesystem.getSaveDirectory()..'/trails'
 frame=love.image.newImageData(320,240,'rgba8')
 pixels=ffi.cast('uint8_t *',frame:getFFIPointer())
 texture=love.graphics.newImage(frame)
 texture:setFilter('nearest','nearest')
 g=game.new(sound)
 g.portable=true
end
local keys={up='u',down='d',left='l',right='r',w='u',a='l',s='d',d='r',z='a',space='a',x='b',lshift='b',escape='start',['return']='start',m='mute'}
local pad={dpup='u',dpdown='d',dpleft='l',dpright='r',a='a',b='b',start='start',back='mute'}
local held,press={},{}
local function button(k,down,controller)
 if not k then return end
 if controller and g.swap==1 then
  if k=='a' then k='b' elseif k=='b' then k='a' end
 end
 if down and not held[k] then press[k]=true end
 held[k]=down
end
function love.keypressed(_,code,again) if not again then button(keys[code],true) end end
function love.keyreleased(_,code) button(keys[code],false) end
function love.gamepadpressed(_,code) button(pad[code],true,true) end
function love.gamepadreleased(_,code) button(pad[code],false,true) end
function love.focus(has)
 if not has and g then held={} press={} game.blur(g) end
end
function love.joystickremoved() love.focus(false) end
function love.quit()
 if not g or g.quit then return end
 held={} press={}
 game.close(g)
 return not g.quit
end
local debt=0
function love.update(dt)
 debt=math.min(.1,debt+dt)
 while debt>=1/60 do
  local swap=g.swap
  -- Keep taps that began and ended between two fixed updates.
  local active=held
  if next(press) then
   active={}
   for k,v in pairs(held) do active[k]=v or press[k] end
  end
  game.tick(g,active,press)
  if g.swap~=swap then held={} end
  press={} debt=debt-1/60
  if g.quit then love.event.quit() return end
 end
end
function love.draw()
 game.draw(g)
 for i=0,320*240-1 do
  local c=ink.pixels[i]
  pixels[i*4]=bit.rshift(c,16)
  pixels[i*4+1]=bit.rshift(c,8)
  pixels[i*4+2]=c
  pixels[i*4+3]=255
 end
 texture:replacePixels(frame)
 local w,h=love.graphics.getDimensions()
 local scale=math.min(w/320,h/240)
 love.graphics.draw(texture,(w-320*scale)/2,(h-240*scale)/2,0,scale,scale)
end
