-- Run the exported cartridge at fixed ticks, without audio, graphics or disk saves.
package.path='./?.lua'
local function noop() end
webStatus,webPad=noop,noop
love={timer={},handlers={},filesystem={createDirectory=noop,getSaveDirectory=function() return '.' end}}
package.loaded.sound={}
local save={write=function() return true end}
package.loaded.save=save
local game=require'game'
local new=game.new
local g
function game.new(sound) g=new(sound) return g end
dofile('main.lua')
local function frame(n) for _=1,n or 1 do love.update(1/60) end end

-- Space reaches the same virtual button as Attack, including after a swap.
local function replay(button,hold)
    function save.read() return {room=1,swap=button} end
    love.load()
    webInput(12,1) webInput(15,1) -- Walk up and right to the first chest.
    frame(10)
    assert(g.chest and g.mode=='play')
    webInput(button,1) frame() webInput(button,0)
    webInput(12,0) webInput(15,0)
    assert(g.mode=='weapon')
    frame()

    webInput(button,1) frame()
    assert(g.mode=='play' and g.weapon==2)
    if not hold then webInput(button,0) end
    frame()
    assert(g.swing==0 and g.cool==0, 'chest attack leaked through weapon selection')
    if hold then webInput(button,0) end

    webInput(button,1) frame()
    assert(g.swing>0 and g.cool>0, 'fresh attack ignored')
    local cooldown=g.cool
    frame(cooldown-1)
    assert(g.swing==0)
    frame()
    assert(g.swing>0, 'held attack did not repeat')
    webInput(button,0)
end

for button=0,1 do
    replay(button,false)
    replay(button,true)
end
