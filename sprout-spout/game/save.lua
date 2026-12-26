-- Two local generations. Only parse numbers, never evaluate a save as Lua.
local gardens = require 'gardens'
local board = require 'board'
local S = {}
local function checksum(s)
    local n=17
    for i=1,#s do n=(n*131+s:byte(i))%2147483647 end
    return tostring(n)
end

local function encode(g,seq)
    local best,tiles={},{}
    for i=1,gardens.count do best[i]=g.best[i] or 0 end
    for i=1,g.bed.w*g.bed.h do tiles[i]=g.tiles[i] or 0 end
    -- SS2 distinguishes a pending pour from editing a previously bloomed route.
    local state=g.mode=='won' and 1 or g.mode=='run' and g.flow.ready and 2 or 0
    local body=table.concat({'SS2',seq,g.number,g.round,g.streak,g.record,
        g.mute and 1 or 0,state,g.head,g.piece,g.cursor,
        table.concat(best),table.concat(tiles)},' ')
    return body..'#'..checksum(body)..'\n'
end

local function decode(raw)
    local body,sum=raw:match('^(SS[12] [0-9 ]+)#(%d+)\n$')
    if not body or checksum(body)~=sum then return end
    local fields={}
    for v in body:sub(5):gmatch('%d+') do fields[#fields+1]=v end
    if #fields~=12 then return end
    local names={'seq','number','round','streak','record','mute','state','head','piece','cursor'}
    local data={tiles={},best={}}
    for j,key in ipairs(names) do
        if #fields[j]>10 then return end
        data[key]=tonumber(fields[j])
    end
    local stars,hose=fields[11],fields[12]
    if #stars~=gardens.count or not stars:match('^[123]*0*$') then return end
    for i=1,#stars do
        local n=tonumber(stars:sub(i,i))
        if n>0 then data.best[i]=n end
    end
    local legacy=body:sub(1,3)=='SS1'
    if data.number<1 or data.number>#data.best+1 or data.round<1
        or data.mute>1 or data.state>(legacy and 1 or 2) or data.streak>data.record then return end
    local b=gardens.bed(data.number,data.round)
    if #hose~=b.w*b.h or hose:find('[^0-6]') or not b.queue[data.head]
        or not board.edges[data.piece] or data.cursor<1 or data.cursor>#hose then return end
    for i=1,#hose do
        local tile=tonumber(hose:sub(i,i))
        if tile>0 then
            if b.rocks[i] then return end
            data.tiles[i]=tile
        end
    end
    data.won,data.mute=data.state==1,data.mute==1
    data.pending=data.state==2 or legacy and not data.won
    if data.state>0 and not board.trace(b,data.tiles).ready then return end
    return data
end

function S.new(directory)
    local store={}
    local current,seq,locked=0,0,false
    local function path(i) return directory..'/bed'..i..'.sav' end
    function store.read()
        local newest,bad
        for i=0,1 do
            local f,_,errno=io.open(path(i),'rb')
            if f then
                local raw,err=f:read(1024)
                f:close()
                -- Refuse to rotate a newer format or an unreadable slot.
                if err or (raw and raw:match('^SS%d+ ') and not raw:match('^SS[12] ')) then locked=true end
                local data=raw and decode(raw)
                if not data then bad=true
                elseif not newest or data.seq>seq then newest,current,seq=data,i,data.seq end
            elseif errno~=2 then locked=true end
        end
        if bad and not newest then locked=true end
        return newest,bad or locked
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
