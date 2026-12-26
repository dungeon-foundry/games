local game = require 'game'
local save = require 'save'
local dir=assert(arg[1])
local function restore(path) return game.new(function() end,save.new(path or dir)) end
local function read(n)
    local f=assert(io.open(dir..'/bed'..n..'.sav','rb'))
    local data=f:read('*a')
    f:close()
    return data
end
local function put(n,data)
    local f=assert(io.open(dir..'/bed'..n..'.sav','wb'))
    assert(f:write(data)) assert(f:close())
end
local g=restore()
assert(g.number==1 and not g.warning and not g.mute)
game.press(g,'mute')
game.press(g,'rotate')
game.press(g,'put')
game.move(g,1,1)
game.update(g,2)
assert(not g.dirty and not g.warning)
local first=read(1)
local loaded=restore()
assert(loaded.mute and not loaded.flow.ready and loaded.head==2 and loaded.cursor==11)
assert(loaded.piece==g.piece and loaded.tiles[6]==3)
game.move(loaded,-1,-1)
for _=1,3 do game.press(loaded,'rotate') end
assert(loaded.mode=='run')
game.update(loaded,1)
assert(loaded.mode=='won' and loaded.best[1]==1 and game.unlocked(loaded)==2)
local second=read(0)
loaded=restore()
assert(loaded.mode=='won' and loaded.best[1]==1)
game.press(loaded,'put')
assert(loaded.number==2)
game.press(loaded,'rotate')
assert(loaded.mode=='run')
game.exit(loaded)
assert(loaded.quit)
loaded=restore()
assert(loaded.number==2 and loaded.mode=='run' and loaded.wet==0 and loaded.mute)
print('PASS fresh start, edited board, tray, cursor, best, mute, victory and mid-flow exit/relaunch')

-- A connected bed left via Back must reopen for editing, even after three stars.
game.update(loaded,1)
game.press(loaded,'undo')
game.exit(loaded)
loaded=restore()
game.update(loaded,6)
assert(loaded.mode=='play' and loaded.flow.ready and loaded.chasing)
assert(game.hint(loaded))
game.press(loaded,'water') -- A pending replay still pours, despite an existing score.
game.exit(loaded)
loaded=restore()
assert(loaded.mode=='run' and loaded.best[2]==1)
game.open(loaded,1)
for _,step in ipairs(loaded.bed.long) do
    loaded.cursor,loaded.piece=step.i,step.tile
    game.press(loaded,'put')
end
game.update(loaded,1)
assert(loaded.mode=='won' and loaded.best[1]==3)
game.press(loaded,'undo')
game.exit(loaded)
loaded=restore()
game.update(loaded,6)
local target,key=game.hint(loaded)
assert(loaded.mode=='play' and not target and key=='Y')
print('PASS Back returns to editing across quit, pending replay resumes, three stars suggest replay')

-- A truncated or altered newer slot must not hide a good previous one.
put(1,first)
for _,bad in ipairs{'',second:sub(1,26),second:gsub('SS2 2','SS2 3',1)..'',second..'partial'} do
    put(0,bad)
    local recovered=restore()
    assert(recovered.warning and not recovered.flow.ready and recovered.mode=='play' and recovered.mute)
    game.exit(recovered)
    assert(recovered.quit and read(1)==first and not restore().warning)
end
put(0,'SS3 100 1\n')
local older=restore()
game.exit(older)
assert(not older.quit and older.panel=='error' and read(0)=='SS3 100 1\n')
put(0,'oops') put(1,'also damaged')
local damaged=restore()
game.exit(damaged)
assert(damaged.warning and not damaged.quit and read(1)=='also damaged')
game.press(damaged,'undo') assert(not damaged.panel)
game.exit(damaged) game.move(damaged,0,1) game.press(damaged,'put')
assert(damaged.quit and read(0)=='oops')
print('PASS four damaged-slot recoveries, both bad, future format, cancel and explicit discard')

-- Exercise the real failed-open path and interrupt a write before rename.
local missing=restore(dir..'/missing')
game.exit(missing)
assert(missing.panel=='error' and missing.choice==1 and not missing.quit)
put(1,first) put(0,second)
local good=restore()
local rename=os.rename
os.rename=function() return nil,'interrupted' end
game.exit(good)
os.rename=rename
assert(good.warning and not good.quit and read(0)==second and read(1)==first)
assert(restore().mode=='won')
game.press(good,'put')
assert(good.quit and read(0)==second and read(1)~=first)
local open=io.open
io.open=function(path,mode)
    if path==dir..'/bed0.sav' and mode=='rb' then return nil,'unreadable',13 end
    return open(path,mode)
end
local blocked=restore()
io.open=open
game.exit(blocked)
assert(blocked.mode=='won' and not blocked.quit and read(0)==second)
print('PASS failed open, interrupted rename, stale temp, retry, unreadable slot write lock')
