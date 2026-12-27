local game=require 'game'
local rooms=require 'rooms'
local S = {}
local function checksum(s)
    local n=17
    for i=1,#s do n=(n*131+s:byte(i))%2147483647 end
    return tostring(n)
end

-- Replaying the successful inputs restores the board and its undo stack.
local function encode(g,seq)
    local body=table.concat({'CQ2',seq,g.s.pushes,g.previous or 0,g.n,table.concat(g.best),table.concat(g.path)},' ')
    return body..'#'..checksum(body)..'\n'
end

local function decode(raw)
    local body,sum=raw:match('^(CQ[12] .+)#(%d+)\n$')
    if not body or checksum(body)~=sum then return end
    local version,seq,pushes,previous,n,stars,path=body:match('^CQ([12]) (%d+) (%d+) ([0-3]) (%d+) ([1-3]*) ([UDLR]*)$')
    if not seq or #seq>10 or #stars>#rooms then return end
    -- CQ1 stored a clear (1) or par (2). Only the active replay has
    -- enough information to award two stars for a near-par clear.
    if version=='1' then
        if previous=='3' or stars:find('3') then return end
        stars,previous=stars:gsub('2','3'),previous:gsub('2','3')
    end
    n=tonumber(n)
    if not rooms[n] or n>#stars+1 then return end
    local best={}
    for score in stars:gmatch('.') do best[#best+1]=tonumber(score) end
    if tonumber(pushes)>#path or tonumber(previous)>(best[n] or 0) then return end
    local g=game.new{n=n,best={unpack(best)},path=path}
    if version=='1' and g and g.previous and best[n]==1 and g.s.pushes==tonumber(pushes)
        and g.best[n]==2 then best[n]=2 end
    -- Only a structurally valid, checksummed record can recover this way.
    -- A changed layout may invalidate a walk, push count or finish.
    local stale=not g or g.s.pushes~=tonumber(pushes) or table.concat(g.best)~=table.concat(best)
    if stale then g=game.new{n=n,best=best,path=''}
    elseif g.previous then g.previous=tonumber(previous) end
    return {seq=tonumber(seq),game=g,stale=stale}
end

function S.new(directory)
    local store={}
    local current,seq,locked=0,0,false
    local function path(i) return directory..'/quay'..i..'.sav' end
    function store.read()
        local newest,backup
        for i=0,1 do
            local f,_,errno=io.open(path(i),'rb')
            if f then
                local raw=f:read('*a')
                f:close()
                local data=raw and decode(raw)
                if not data then locked=true
                elseif not newest or data.seq>seq then
                    backup,newest,current,seq=newest,data,i,data.seq
                else backup=data end
            elseif errno~=2 then locked=true end
        end
        -- Keep the highest sequence even if we resume the other slot.
        if newest and newest.stale and backup and not backup.stale
            and table.concat(newest.game.best)==table.concat(backup.game.best) then
            newest,current=backup,1-current
        end
        return newest and newest.game,locked
    end
    function store.write(g)
        if locked then return false end
        local file=path(1-current)
        local f=io.open(file..'.tmp','wb')
        if not f then return false end
        local wrote=f:write(encode(g,seq+1))
        if not f:close() or not wrote or not os.rename(file..'.tmp',file) then return false end
        current,seq=1-current,seq+1
        return true
    end
    return store
end
return S
