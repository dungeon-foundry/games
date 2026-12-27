local rooms=require 'rooms'
local S={}
local function checksum(s)
    local n=17
    for i=1,#s do n=(n*131+s:byte(i))%2147483647 end
    return tostring(n)
end

-- Save the room entrance, never a partial attack, wave or projectile.
local function encode(s,seq)
    local body=table.concat({'BF1',seq,s.depth,s.mute and 1 or 0,s.seed,s.room,s.entry,
        s.hp,s.charge,s.base,s.marks},' ')
    return body..'#'..checksum(body)..'\n'
end

local function decode(raw)
    local body,sum=raw:match('^(BF1 .+)#(%d+)\n$')
    if not body or checksum(body)~=sum then return end
    local seq,d,m,seed,id,entry,hp,charge,base,marks=body:match(
        '^BF1 (%d+) ([1234]) ([01]) (%d+) (%d+) ([0-4]) (%d+) (%d+) (%-[234]*) ([0-4]+)$')
    if not seq or tonumber(seq)==0 or #seq>10 or #seed>10 or tonumber(seed)>2147483646 then return end
    d,seed,id,entry,hp,charge=tonumber(d),tonumber(seed),tonumber(id),tonumber(entry),tonumber(hp),tonumber(charge)
    if hp<1 or charge>100 or #base>({1,3,6,10})[d] then return end
    if d<=3 then
        local map=rooms.generate(seed,d)
        if not map[id] or #marks~=#map or (entry==0 and id~=1)
            or (entry~=0 and not map[id].links[entry]) then return end
        local reachable=id==1
        for i,r in ipairs(map) do
            local mark=tonumber(marks:sub(i,i))
            if mark>0 then
                if r.treasure then
                    if mark~=r.offers[1] and mark~=r.offers[2] then return end
                elseif mark~=1 then return end
                if i==map[id].links[entry] then reachable=true end
            end
        end
        if not reachable then return end
    elseif id~=1 or entry~=0 or marks~='0' then return end
    local _,hearts=(base..marks):gsub('3','')
    if hp>8+hearts*2 then return end
    return {depth=d,mute=m=='1',seed=seed,room=id,entry=entry,hp=hp,charge=charge,
        base=base,marks=marks},tonumber(seq)
end

function S.new(directory)
    local store={}
    local current,seq,locked=0,0,false
    local function path(i) return directory..'/bell'..i..'.sav' end
    function store.read()
        local newest
        for i=0,1 do
            local f,_,errno=io.open(path(i),'rb')
            if f then
                local raw=f:read(256)
                f:close()
                local data,n=decode(raw or '')
                if not data or #raw==256 or n%2~=i then locked=true
                elseif n>seq then newest,current,seq=data,i,n end
            elseif errno~=2 then locked=true end
        end
        return newest,locked
    end
    function store.write(g)
        if locked then return false end
        local file=path(1-current)
        local f=io.open(file..'.tmp','wb')
        if not f then return false end
        local wrote=f:write(encode(g.s,seq+1))
        if not f:close() or not wrote or not os.rename(file..'.tmp',file) then return false end
        current,seq=1-current,seq+1
        return true
    end
    return store
end
return S
