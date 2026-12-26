-- Two alternating, checksummed checkpoints. Never execute save data.
local Save={}
local fields={"cleared","stage","stars","hat","mute","wins","waves","score","rivals"}
local limits={30,30,2^30-1,10,1,999999,999999,105,3}
local function path(dir,n) return dir.."/nest"..(n%2)..".dat" end
local function checksum(s)
    local h=7
    for i=1,#s do h=(h*131+s:byte(i))%2147483647 end
    return tostring(h)
end

local function read(dir,slot)
    local f,_,errno=io.open(path(dir,slot),"rb")
    if not f then return nil,errno~=2 end -- only ENOENT is a fresh slot
    local text,err=f:read(256)
    f:close()
    if err then return nil,true end
    if not text then return false end
    local body,sum=text:match("^(DC1 [0-9 ]+)#(%d+)\n$")
    local version=text:match("^DC(%d+) ")
    if version and version~="1" then return false,true end
    if not body or checksum(body)~=sum then return false end
    local values=body:sub(5):gmatch("%d+")
    local data={seq=tonumber((values()))}
    if not data.seq or data.seq>1e10 or data.seq%2~=slot then return false end
    for j,key in ipairs(fields) do
        local v=tonumber((values()))
        if not v or v>limits[j] then return false end
        data[key]=v
    end
    if values() or data.stage<1 or data.stage>data.cleared+1 or data.hat<1 or data.rivals<1 then return false end
    return data
end

function Save.load(dir)
    local a,lockedA=read(dir,0)
    local b,lockedB=read(dir,1)
    local bad=a==false or b==false
    if b and (not a or b.seq>a.seq) then a=b end
    local data=a or {seq=0,cleared=0,stage=1,stars=0,hat=2,mute=0,wins=0,waves=0,score=0,rivals=2}
    data.dir=dir
    data.locked=lockedA or lockedB or (bad and not a)
    data.recovered=bad and not data.locked
    return data
end

function Save.write(data)
    if data.locked then return false end
    local n=data.seq+1
    local parts={"DC1",n}
    for _,key in ipairs(fields) do parts[#parts+1]=data[key] end
    local text=table.concat(parts," ")
    local file=path(data.dir,n)
    local f=io.open(file..".tmp","wb")
    if not f then return false end
    local ok=f:write(text,"#",checksum(text),"\n")
    if not f:close() or not ok or not os.rename(file..".tmp",file) then return false end
    data.seq,data.recovered=n,false
    return true
end
return Save
