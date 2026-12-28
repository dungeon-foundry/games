-- Real packaged callbacks, game logic and save codecs. Only host services are fake.
local title,phase,dir=unpack(arg)
assert(os.getenv('SDL_AUDIODRIVER')=='dummy' and os.getenv('ALSOFT_DRIVERS')=='null')
package.path='./?.lua'
local function noop() end
local requests=0
love={
    event={quit=function() requests=requests+1 end},
    filesystem={createDirectory=noop,getSaveDirectory=function() return dir end},
    joystick={getJoysticks=function() return {} end},
    keyboard={isScancodeDown=function() return false end},
    graphics={getRendererInfo=noop,setDefaultFilter=noop,newImage=noop},
    image={newImageData=noop}
}
local duck=title=='duckandcover'
local summit=title=='sunken-summit'
local tiny=title=='tinydungeon'
local forge=title=='bellforge'
local quay=title=='cratequay'
local garden=title=='sproutspout'
local names={bellforge='forge/bell',cratequay='pier/quay',duckandcover='pond/nest',
    sproutspout='beds/bed',['sunken-summit']='climb/summit',tinydungeon='trails/trail'}
local function slot(n)
    return dir..'/'..names[title]..n..((duck or summit or tiny) and '.dat' or '.sav')
end
local function read(n)
    local f=io.open(slot(n),'rb')
    if f then local bytes=f:read('*a') f:close() return bytes end
end
package.loaded.view={load=noop}
package.loaded.draw=noop
package.loaded.art=summit and function() return nil,{} end or {init=noop}
package.loaded.sound=(duck or summit) and function() return noop end or {play=noop,load=noop,quiet=noop}
local model=require((duck or summit) and 'app' or 'game')
local new=model.new
local g
function model.new(...) g=new(...) return g end
require 'main'
local pad={getGamepadMapping=function(_,name) assert(name=='guide') return 'button',12 end,
           isGamepad=function() return true end,getGamepadAxis=function() return 0 end}
local function press(k) love.gamepadpressed(pad,k) end
local function release(k) love.gamepadreleased(pad,k) end
local function tap(k) press(k) release(k) love.update(1/60) end
local function guide() press('guide') love.joystickpressed(pad,12) end
local function chord()
    guide()
    press('start')
    press('start')
    love.joystickreleased(pad,12)
    press('start')
    release('start')
    release('guide')
    assert(requests==1,'one quit event per Start')
    requests=0
    return love.quit() -- LÖVE 11.5 cancels shutdown on true.
end
local function paused()
    return tiny and g.pause or g.panel=='pause' or g.screen=='pause' or g.mode=='pause'
end
local function play()
    if forge or duck or summit then tap('b') end
    assert(not paused() and not g.panel)
end
love.load()
if phase=='menu' then
    if not (forge or duck or summit) then tap('start') assert(paused()) end
else
    play()
    -- A quick M tap must not leak into Start before SDL's delayed Guide-up.
    guide() love.joystickreleased(pad,12)
    tap('start') assert(paused()) release('guide')
    tap('start') assert(not paused())
    if phase=='play' then
        local function ordinaryStart()
            tap('start') assert(paused() and requests==0)
            tap('start') assert(not paused() and requests==0)
        end
        love.joystickpressed(pad,10) press('back') -- Select, one-based
        ordinaryStart()
        release('back') love.joystickreleased(pad,10)
        love.keypressed('m','m',false) ordinaryStart() love.keyreleased('m','m')
        local other=setmetatable({},{__index=pad})
        love.joystickpressed(other,12) ordinaryStart() love.joystickreleased(other,12)
        guide() love.focus(false) love.focus(true)
        if paused() then tap('start') end
        ordinaryStart()
        guide() love.joystickremoved(pad)
        if paused() then tap('start') end
        ordinaryStart()
    end
    assert(requests==0)
end
if phase=='reward' then
    if forge then g.panel='treasure' g.cursor=0
    elseif quay then tap('dpright') assert(g.previous)
    elseif duck then g.game.state='won' love.update(1/60) assert(g.screen=='result')
    elseif tiny then g.mode='rescue' g.show=100 g.route=2 g.clears=1 g.room=1
    elseif summit then g.game.win=40 g.data.lit=true
    elseif garden then
        for _,step in ipairs(g.bed.short) do g.tiles[step.i]=step.tile end
        g.mode='won' g.best[1]=3
    end
end
if phase=='locked' or phase=='failed' then
    -- Establish a real older checkpoint, then simulate an unreadable slot
    -- or a failed atomic replacement without changing file permissions.
    assert(not chord())
    local a,b=read(0),read(1)
    assert(a or b)
    local open,rename=io.open,os.rename
    if phase=='locked' then
        io.open=function(path,mode)
            if path==slot(0) and mode=='rb' then return nil,'read failed',5 end
            return open(path,mode)
        end
    end
    love.load()
    io.open=open
    play()
    os.rename=function(...) if phase=='failed' then return nil,'full' end return rename(...) end
    assert(chord(),'save failure must veto exit')
    -- Keep M down across the failed close and the next Start press.
    guide()
    local function retry()
        press('start')
        assert(requests==1,'Start with M still held must request a save and exit')
        requests=0
        local veto=love.quit()
        release('start')
        return veto
    end
    assert(retry(),'save failure must veto repeated exits')
    assert(read(0)==a and read(1)==b)
    os.rename=rename
    if phase=='failed' then
        assert(not retry() and (read(0)~=a or read(1)~=b),'retry must save')
    else
        assert(retry() and read(0)==a and read(1)==b)
        if duck then
            love.joystickreleased(pad,12)
            tap('a') -- Back from the failure screen.
            tap('start')
            assert(paused() and requests==0,'Start after releasing M must pause')
        end
    end
else
    local screen=g.panel or g.mode or g.screen or g.pause
    assert(not chord())
    assert((g.panel or g.mode or g.screen or g.pause)==screen,'chord changed screens')
    if summit and phase=='menu' then assert(not read(0) and not read(1)) return end
    assert(read(0) or read(1))
    love.load()
    if summit then assert(g.data.seq>0 and (phase~='reward' or g.data.lit))
    elseif duck then assert(g.data.seq>0 and (phase~='reward' or g.data.cleared==1))
    elseif tiny then assert(g.seq and (phase~='reward' or g.route==2))
    elseif garden then assert(g.resumed and (phase~='reward' or g.mode=='won'))
    elseif quay then assert(not g.warning and (phase~='reward' or #g.history==1))
    else assert(not g.warning and g.panel=='title') end
end
