-- Two generations. Only load integers, never executable chunks.
local S={}
local fields={'route','room','clears','hp','weapon','charm','help','secrets','stars','muteFlag','clean','pick','swap','gift'}
local limits={24,6,24,9,4,4,3,16777215,16777215,1,1,24,1,1}
S.directory=os.getenv('TINY_DUNGEON_SAVE') or 'Tiny Dungeon Save'
local function path(n) return S.directory..'/trail'..(n%2)..'.dat' end
local function sum(s)
 local h=7
 for i=1,#s do h=(h*131+s:byte(i))%2147483647 end
 return tostring(h)
end
local function load(n)
 local f,_,errno=io.open(path(n),'rb')
 -- Only ENOENT means an unused slot on macOS and Linux.
 if not f then return nil,errno~=2 end
 local raw,err=f:read(512)
 f:close()
 if err then return nil,true end
 if not raw then return false end
 local body,hash=raw:match('^(TD1 [0-9 ]+)#(%d+)\n$')
 if not body or sum(body)~=hash then return false end
 local nextnum=body:sub(5):gmatch('%d+')
 local function num() local v=nextnum() return tonumber(v) end
 local g={seq=num()}
 if not g.seq or g.seq>1e10 then return false end
 for i,k in ipairs(fields) do
  local v=num()
  if not v or v>limits[i] then return false end
  g[k]=v
 end
 if g.route<1 or g.weapon<1 or g.hp<1 or g.pick<1 or g.route>g.clears+1 then return false end
 return g
end
function S.read()
 local a,errA=load(0)
 local b,errB=load(1)
 local bad=a==false or b==false
 if b and (not a or b.seq>a.seq) then a=b end
 local data=a or {}
 -- A readable fallback may be older. Never rotate either slot in this session.
 data.readOnly=errA or errB
 return data,bad
end
function S.write(g)
 if g.readOnly then return false end
 local n=(g.seq or 0)+1
 local s='TD1 '..n
 g.muteFlag=g.mute and 1 or 0
 -- Enemies and shrines reset on load. Only health rewinds, never flawless credit.
 for _,k in ipairs(fields) do s=s..' '..(k=='hp' and g.entryHp or g[k]) end
 local name=path(n)
 local f=io.open(name..'.tmp','wb')
 if not f then return false end
 local ok=f:write(s,'#',sum(s),'\n')
 if not f:close() or not ok or not os.rename(name..'.tmp',name) then return false end
 g.seq=n
 return true
end
return S
