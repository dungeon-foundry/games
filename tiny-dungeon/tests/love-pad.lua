-- Run inside the extracted LÖVE archive. Only the host services are stubbed.
package.path='./?.lua'
local ffi=require'ffi'
local game=require'game'
local root=assert(arg[1])
local g,quit
local new=game.new
function game.new(sound) g=new(sound) return g end
local image=ffi.new('uint8_t[?]',320*240*4)
love={
 filesystem={createDirectory=function() end,getSaveDirectory=function() return root end},
 image={newImageData=function() return {getFFIPointer=function() return image end} end},
 graphics={newImage=function() return {setFilter=function() end} end},
 event={quit=function() quit=true end}
}
dofile('main.lua')
love.load()
assert(not g.seq and not g.failed,'use a fresh test save')
local function frame(n) for _=1,n or 1 do love.update(1/60) end end
local function down(k) love.gamepadpressed(1,k) end
local function up(k) love.gamepadreleased(1,k) end
local function tap(k) down(k) up(k) frame() end
local x,y=g.p.x,g.p.y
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
tap('a') tap('dpdown') tap('a')
assert(not g.pause and g.dash==0 and g.clean==0)
down('a') frame(60) up('a')
assert(g.open)
tap('start') tap('dpdown') tap('dpdown') tap('a')
assert(g.swap==1)
tap('b')
assert(g.swap==0)
tap('start') tap('back')
assert(g.mute)
tap('start') tap('dpup') tap('a')
assert(quit and g.quit and not g.failed and require('save').read().muteFlag==1)
print('PASS LÖVE controller taps, diagonals, release, disconnect, dash, restart, attack, swap and saved exit')
