-- Two small, alternating records. Never overwrite an unreadable or newer save.
local Peak = require "peak"
local Save = {}

local names={"summit","frost","ember"}
local function slot(dir,level,n)
    return dir.."/"..names[level]..(n%2)..".dat"
end

local function check(text)
    local sum=0
    for i=1,#text do sum=(sum*31+text:byte(i))%65521 end
    return sum
end

local function read(dir,level,n)
    local file,_,err=io.open(slot(dir,level,n),"rb")
    if not file then return nil,err~=2 end
    local text,why=file:read(128)
    file:close()
    if why then return nil,true end
    if not text then return false end
    local version=text:match("^LS(%d+) ")
    if version and version~="1" then return nil,true end
    local body,seq,id,x,fireflies,mute,passed,lit,sum=text:match("^(LS1 (%d+) (%d+) (%d+) (%d+) ([01]) (%d+) ([01])) (%d+)\n$")
    if not body or check(body)~=tonumber(sum) then return false end
    seq,id,x,fireflies,passed=tonumber(seq),tonumber(id),tonumber(x),tonumber(fireflies),tonumber(passed)
    local route=Peak.routes[level]
    local p=route.ledges[id]
    if seq%2~=n or not p or x<p.x+6 or x>p.x+p.w-6 or fireflies>=2^#route.fireflies
        or passed<p.passed or passed>#route.fireflies then return false end
    return {seq=seq,id=id,x=x,fireflies=fireflies,mute=mute=="1",passed=passed,lit=lit=="1"}
end

function Save.fresh(level)
    return {level=level,seq=0,id=1,x=27,fireflies=0,passed=0,mute=false}
end

function Save.load(dir,level)
    level=level or 1
    local a,lockedA=read(dir,level,0)
    local b,lockedB=read(dir,level,1)
    local best=a
    if b and (not best or b.seq>best.seq) then best=b end
    local data=best or Save.fresh()
    data.dir,data.level=dir,level
    data.locked=lockedA or lockedB or (not best and (a==false or b==false))
    return data
end

function Save.write(data,g)
    if data.locked then return false end
    local seq=data.seq+1
    local path=slot(data.dir,data.level,seq)
    local text=table.concat({"LS1",seq,g.last,g.safeX,g.fireflies,data.mute and 1 or 0,g.passed,data.lit and 1 or 0}," ")
    local file=io.open(path..".tmp","wb")
    if not file then return false end
    local ok=file:write(text," ",check(text),"\n")
    if not file:close() or not ok or not os.rename(path..".tmp",path) then return false end
    data.seq,data.id,data.x=seq,g.last,g.safeX
    data.fireflies,data.passed=g.fireflies,g.passed
    return true
end
return Save
