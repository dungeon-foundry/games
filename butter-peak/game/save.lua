-- Two small, alternating records. Never overwrite an unreadable or newer save.
local Peak = require "peak"
local Save = {}

local function slot(dir,n)
    return dir.."/pat"..(n%2)..".dat"
end

local function check(text)
    local sum=0
    for i=1,#text do sum=(sum*31+text:byte(i))%65521 end
    return sum
end

-- BP1 stored bakery ledge IDs. Check the original bounds before moving
-- to the nearest main landing at the same fraction of the climb.
local bakery={
    {0,925,320},{44,905,86},{142,882,38},{240,839,54},{109,807,72},{193,782,37},
    {64,738,64},{155,702,67},{245,671,39},{131,645,45},{32,600,59},{130,555,81},
    {243,519,45},{127,482,54},{53,457,40},{173,424,55},{239,383,47},{104,337,81},
    {37,297,42},{135,255,52},{233,205,51},{132,175,48},{218,148,42},{56,103,130},
    {184,909,40},{73,698,43},{200,476,44},{44,227,41},
}

local function upgrade(id,x)
    local old=bakery[id]
    if not old or x<old[1]+6 or x>old[1]+old[3]-6 then return end
    if id==1 then return id,x end
    local start,finish=Peak.ledges[1],Peak.ledges[Peak.top]
    local y=start.y-(925-old[2])/822*(start.y-finish.y)
    local nearest=1
    for i,p in ipairs(Peak.ledges) do
        if not p.berry and math.abs(p.y-y)<math.abs(Peak.ledges[nearest].y-y) then nearest=i end
    end
    local p=Peak.ledges[nearest]
    return nearest,p.x+p.w/2
end

local function read(dir,n)
    local file,_,err=io.open(slot(dir,n),"rb")
    if not file then return nil,err~=2 end
    local text,why=file:read(128)
    file:close()
    if why then return nil,true end
    if not text then return false end
    local version=text:match("^BP(%d+) ")
    if version and version~="1" and version~="2" then return nil,true end
    local body,seq,id,x,berries,mute,sum=text:match("^(BP[12] (%d+) (%d+) (%d+) (%d+) ([01])) (%d+)\n$")
    if not body or check(body)~=tonumber(sum) then return false end
    seq,id,x,berries=tonumber(seq),tonumber(id),tonumber(x),tonumber(berries)
    if version=="1" then
        if berries>15 then return false end
        id,x=upgrade(id,x)
    end
    local p=Peak.ledges[id]
    if seq%2~=n or not p or x<p.x+6 or x>p.x+p.w-6 or berries>=2^#Peak.berries then return false end
    return {seq=seq,id=id,x=x,berries=berries,mute=mute=="1"}
end

function Save.fresh()
    return {seq=0,id=1,x=27,berries=0,mute=false}
end

function Save.load(dir)
    local a,lockedA=read(dir,0)
    local b,lockedB=read(dir,1)
    local best=a
    if b and (not best or b.seq>best.seq) then best=b end
    local data=best or Save.fresh()
    data.dir=dir
    data.locked=lockedA or lockedB or (not best and (a==false or b==false))
    return data
end

function Save.write(data,g)
    if data.locked then return false end
    local seq=data.seq+1
    local path=slot(data.dir,seq)
    local text=table.concat({"BP2",seq,g.last,g.safeX,g.berries,data.mute and 1 or 0}," ")
    local file=io.open(path..".tmp","wb")
    if not file then return false end
    local ok=file:write(text," ",check(text),"\n")
    if not file:close() or not ok or not os.rename(path..".tmp",path) then return false end
    data.seq=seq
    return true
end
return Save
