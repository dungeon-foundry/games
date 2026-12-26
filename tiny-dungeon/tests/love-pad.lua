-- Run inside the extracted LÖVE archive. Only the host services are stubbed.
package.path='./?.lua'
local game=require'game'
local root=assert(arg[1])
local g,quit
local new=game.new
function game.new(sound) g=new(sound) return g end
love={
 filesystem={createDirectory=function() end,getSaveDirectory=function() return root end},
 event={quit=function() quit=true end}
}
dofile('main.lua')
love.load()
assert(not g.seq and not g.failed,'use a fresh test save')
local function frame(n) for _=1,n or 1 do love.update(1/60) end end
local function down(k) love.gamepadpressed(1,k) end
local function up(k) love.gamepadreleased(1,k) end
local function tap(k) down(k) up(k) frame() end
local function tilt(axis,value) love.gamepadaxis(1,axis,value) frame() end
local x,y=g.p.x,g.p.y
love.update(1/120)
love.update(.2)
love.update(1/120)
assert(g.time==13,'a slow frame lost simulation ticks')
assert(not g.key and not g.heldKey and not g.open,'the vines are not a pickup')
tilt('rightx',1) tilt('lefty',-.39) tilt('leftx',.18)
assert(g.p.x==x and g.p.y==y,'drift or right stick moved the hero')
tilt('leftx',.8) tilt('lefty',-.7)
assert(g.p.x>x and g.p.y<y,'left diagonal')
down('dpright') tilt('leftx',0) tilt('lefty',0)
x,y=g.p.x,g.p.y
frame()
assert(g.p.x>x and g.p.y==y,'stick release cleared D-pad')
tilt('leftx',.8) up('dpright') x=g.p.x tilt('leftx',.4)
assert(g.p.x>x,'D-pad release cleared stick')
tilt('leftx',.2) assert(not g.walk)
love.gamepadaxis(1,'leftx',-.9) love.gamepadaxis(1,'leftx',0) frame()
assert(g.walk and g.p.dx<0,'short stick tap')
frame() assert(not g.walk)
tilt('lefty',.9) tap('start') tilt('lefty',.85)
assert(g.pause==1)
tilt('lefty',0) tilt('lefty',.7) tilt('leftx',.7) tap('dpdown')
assert(g.pause==2,'diagonal or D-pad overlap repeated a menu step')
love.joystickremoved(1) tap('start') frame()
assert(not g.pause and not g.walk)
tilt('leftx',-.8) assert(g.walk) love.focus(false) tap('start') frame()
assert(not g.walk) tilt('leftx',0)
x,y=g.p.x,g.p.y
down('dpright') down('dpup') up('dpright') up('dpup') frame()
assert(g.p.x>x and g.p.y<y,'quick diagonal lost')
x,y=g.p.x,g.p.y
frame(2)
assert(g.p.x==x and g.p.y==y)
down('dpleft') down('dpdown') frame(4)
assert(g.p.x<x and g.p.y>y)
love.joystickremoved(1)
assert(g.pause)
tap('start')
assert(not g.pause)
frame()
assert(not g.walk)
tap('b')
assert(g.dash>0)
tap('start')
for i=1,3 do tap('dpdown') end
tap('a')
assert(g.confirm=='restart' and not g.accept)
tap('b')
assert(g.pause==4 and not g.confirm)
tap('a') tilt('lefty',.9) tilt('lefty',0) tap('a')
assert(not g.pause and g.dash==0 and g.clean==0)
down('a') frame(60) up('a')
assert(g.open)
tap('start') tap('dpdown') tap('dpdown') tap('a')
assert(g.swap==1)
tap('b')
assert(g.swap==0)
tap('start') tap('back')
assert(g.mute)

-- Follow the normal drop path with both movement sources. Do not edit the
-- player, foes, objectives or checkpoint to put a key within reach.
local function direction(k,pressed) if pressed then down(k) else up(k) end end
local function walk(target,stick,done)
 for _=1,240 do
  if done() then break end
  local dx,dy=target.x-g.p.x,target.y-g.p.y
  if stick then
   love.gamepadaxis(1,'leftx',dx>1 and .8 or dx< -1 and -.8 or 0)
   love.gamepadaxis(1,'lefty',dy>1 and .8 or dy< -1 and -.8 or 0)
  else
   direction('dpright',dx>1) direction('dpleft',dx< -1)
   direction('dpdown',dy>1) direction('dpup',dy< -1)
  end
  frame()
 end
 love.gamepadaxis(1,'leftx',0) love.gamepadaxis(1,'lefty',0)
 up('dpup') up('dpdown') up('dpleft') up('dpright')
 frame()
 assert(done(),'target not reached')
end
local function clearWaves()
 down('a')
 for _=1,2400 do
  frame()
  if #g.foes==0 then break end
 end
 up('a')
 assert(g.key and not g.open,'expected a loose key')
end
walk(g.gate,false,function() return g.room==1 end)
assert(g.chest and not g.heldKey)
walk(g.chest,true,function() return g.mode=='weapon' end)
tap('a')
clearWaves()
walk(g.key,true,function() return g.open end)
assert(g.heldKey and not g.key)
walk(g.gate,false,function() return g.room==2 end)
assert(not g.heldKey and not g.open)
clearWaves()
walk(g.key,false,function() return g.heldKey end)
assert(not g.key and not g.open and #g.pads==3,'seals block the gate, not pickup')
walk(g.gate,true,function() return math.abs(g.p.x-g.gate.x)<2 and math.abs(g.p.y-g.gate.y)<2 end)
assert(g.room==2 and not g.open and #g.pads==3,'wrong number or locked gate accepted')
for n=1,3 do
 local pad=g.pads[1]
 walk(pad,n~=2,function() return g.pads[1]~=pad end)
 assert(g.heldKey and g.open==(n==3))
end
walk(g.gate,true,function() return g.room==3 end)
assert(not g.heldKey and not g.open and g.mode=='charm')
print('PASS vines, chest, stick and D-pad pickup, ordered seals and automatic unlock')
tap('start') tilt('lefty',-.9) tilt('lefty',0) tap('a')
assert(quit and g.quit and not g.failed and require('save').read().muteFlag==1)
print('PASS LÖVE left stick + D-pad, drift, taps, diagonals, release, disconnect, dash, restart, attack, swap and saved exit')
