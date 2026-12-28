-- Provisional LÖVE 11.5 + LuaJIT host. The game and art use the Mac build's modules.
local ffi=not webStatus and require'ffi'
local game=require'game'
local ink=require'ink'
local g,input,controller
local room,sprites,showFPS
local redraw=true
local sources={}
local function sound(samples)
 if not love.audio then return end
 if not sources[samples] then
  local data=samples
  if ffi then
   data=love.sound.newSoundData(ffi.sizeof(samples)/2,22050,16,1)
   ffi.copy(data:getFFIPointer(),samples,ffi.sizeof(samples))
  end
  sources[samples]=love.audio.newSource(data,'static')
 end
 local source=sources[samples]
 source:stop()
 source:play()
end
function love.load()
 love.filesystem.createDirectory('trails')
 require('save').directory=love.filesystem.getSaveDirectory()..'/trails'
 g=game.new(sound)
 g.portable=true
 input=game.input(g)
end
local keys={up='u',down='d',left='l',right='r',w='u',a='l',s='d',d='r',z='a',space='a',x='b',lshift='b',rshift='b',escape='start',['return']='start',m='mute'}
local pad={dpup='u',dpdown='d',dpleft='l',dpright='r',a='a',b='b',start='start',back='mute'}
function love.keypressed(_,code,again)
 if again or love.keyboard.isScancodeDown('lctrl','rctrl','lalt','ralt','lgui','rgui') then return end
 input.key(keys[code],code,true)
end
function love.keyreleased(_,code) input.key(keys[code],code,false) end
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
function love.gamepadpressed(joy,code)
 if code=='guide' then return end
 if code=='start' and not webStatus then
  if start[joy] then return end
  start[joy]=true
  if menu[joy] then love.event.quit() return end
 end
 controller=controller or joy
 if joy~=controller then return end
 if code=='rightshoulder' and g.pause then showFPS=not showFPS redraw=true end
 input.button(pad[code],true)
end
function love.gamepadreleased(joy,code)
 if code=='start' then start[joy]=nil end
 if joy==controller then input.button(pad[code],false) end
end
function love.gamepadaxis(joy,axis,value)
 if axis~='leftx' and axis~='lefty' then return end
 if not controller and math.abs(value)>=.5 then controller=joy end
 if joy==controller then input.axis(axis=='lefty',value) end
end
function love.focus(has)
 if not has then menu,start={},{} end
 if not has and g then input.reset() game.blur(g) redraw=true end
end
function love.joystickremoved(joy)
 menu[joy],start[joy]=nil,nil
 if joy==controller then controller=nil input.reset(true) game.blur(g) redraw=true end
end
function love.quit()
 if not g or g.quit then return end
 input.reset()
 game.close(g)
 redraw=true
 return not g.quit
end
local debt=0
function love.update(dt)
 if webStatus then
  local controllerMode=webPad()
  if g.portable~=controllerMode then g.portable=controllerMode redraw=true end
  dt=math.min(.1,dt)
 end
 -- Catch up in fixed ticks even after a slow frame. Bound long suspend gaps.
 debt=debt+math.min(.25,dt)
 while debt>=1/60 do
  local _,press=input.state()
  if not g.pause or next(press) then redraw=true end
  input.tick()
  debt=debt-1/60
  if webStatus then webStatus(g.pause~=nil,g.swap==1,g.quit) end
  if g.quit then love.event.quit() return end
 end
end
function love.draw()
 if redraw or showFPS then
  room,sprites=ink.beginBatch()
  game.draw(g)
  if showFPS then
   ink.rect(274,23,46,11,0x141627)
   ink.text(love.timer.getFPS()..' FPS',297,25,0xfff4d2)
  end
  redraw=false
 end
 local w,h=love.graphics.getDimensions()
 local scale=math.min(w/320,h/240)
 local x,y=(w-320*scale)/2,(h-240*scale)/2
 love.graphics.setScissor(x,y,320*scale,240*scale)
 love.graphics.draw(room,x,y,0,scale,scale)
 love.graphics.draw(sprites,x,y,0,scale,scale)
 love.graphics.setScissor()
end
