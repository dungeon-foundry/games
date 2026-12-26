-- Provisional LÖVE 11.5 + LuaJIT host. The game and art use the Mac build's modules.
local ffi=require'ffi'
local game=require'game'
local ink=require'ink'
local frame,pixels,texture,g,input,controller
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
 input=game.input(g)
end
local keys={up='u',down='d',left='l',right='r',w='u',a='l',s='d',d='r',z='a',space='a',x='b',lshift='b',escape='start',['return']='start',m='mute'}
local pad={dpup='u',dpdown='d',dpleft='l',dpright='r',a='a',b='b',start='start',back='mute'}
function love.keypressed(_,code,again) if not again then input.button(keys[code],true) end end
function love.keyreleased(_,code) input.button(keys[code],false) end
function love.gamepadpressed(joy,code)
 controller=controller or joy
 if joy==controller then input.button(pad[code],true,true) end
end
function love.gamepadreleased(joy,code)
 if joy==controller then input.button(pad[code],false,true) end
end
function love.gamepadaxis(joy,axis,value)
 if axis~='leftx' and axis~='lefty' then return end
 if not controller and math.abs(value)>=.5 then controller=joy end
 if joy==controller then input.axis(axis=='lefty',value) end
end
function love.focus(has)
 if not has and g then input.reset() game.blur(g) end
end
function love.joystickremoved(joy)
 if joy==controller then controller=nil input.reset(true) game.blur(g) end
end
function love.quit()
 if not g or g.quit then return end
 input.reset()
 game.close(g)
 return not g.quit
end
local debt=0
function love.update(dt)
 debt=math.min(.1,debt+dt)
 while debt>=1/60 do
  input.tick()
  debt=debt-1/60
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
