-- Isolated slots written by the real store. Simulate a changed pier by
-- replacing a single deck cell after saving and before the next load.
local save=require 'save'
local rooms=require 'rooms'
local game=require 'game'
return function(dir)
    local function read()
        local store=save.new(dir)
        local g,locked=store.read()
        assert(not locked)
        return g,store
    end
    local function room(path,best)
        return assert(game.new{n=2,best=best,path=path})
    end
    local _,store=read()
    assert(store.write(room('R',{2})))
    assert(store.write(room('RR',{2})))
    local row=rooms[2][3]
    rooms[2][3]='@-$#-'
    local fallback,retry=read()
    assert(table.concat(fallback.path)=='R')
    assert(retry.write(fallback))
    rooms[2][3]=row
    assert(table.concat(read().path)=='R')
    -- The older board cannot supersede a newer earned star.
    assert(retry.write(room('RR',{2,2})))
    rooms[2][3]='@-$#-'
    local recovered,again=read()
    assert(recovered.n==2 and #recovered.path==0 and recovered.best[2]==2)
    assert(again.write(room('R',recovered.best)))
    -- An interrupted replacement leaves the last committed slot readable.
    local temp=assert(io.open(dir..'/quay0.sav.tmp','wb'))
    temp:write('partial')
    temp:close()
    local loaded=read()
    assert(table.concat(loaded.path)=='R' and loaded.best[2]==2)
    rooms[2][3]=row
end
