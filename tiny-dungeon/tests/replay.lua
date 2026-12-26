-- Loaded only by the test shell, before game/mac.lua. Observe state and push SDL events.
local ffi=require'ffi'
local out=assert(os.getenv('TD_EVIDENCE'))
local kind=os.getenv('TD_RUN') or 'fast'
local d={fast=kind~='real'}
local alternate=kind=='alternate'
local expectSaveFailure=kind=='deny' or kind=='locked'
playback=d
local s,keys,pad,clock,start,prev
local totals={keys=0,pad=0,steps=0,active=0,travel=0,attack=0,dash=0,frames=0,samples=0,audio=0,spikes=0,falls=0,rooms=0,doors=0,keysTaken=0,loot=0}
local times={}
local held={}
local ev=ffi.new('uint32_t[16]')
local byte=ffi.cast('uint8_t*',ev)
local usingPad=false
local function reverse(t)
 local r={}
 for i,v in pairs(t) do if not r[v] or i<r[v] then r[v]=i end end
 r.a=t[29] and 29 or r.a
 return r
end
local function set(nextKeys,wantPad)
 if wantPad~=usingPad then
  set({},usingPad)
  usingPad=wantPad
 end
 local map=usingPad and pad or keys
 for _,v in ipairs{'a','b','l','r','u','d','mute','start'} do
  if (not not nextKeys[v])~=(not not held[v]) then
   ffi.fill(ev,64)
   if usingPad then
    ev[0]=nextKeys[v] and 0x651 or 0x652 byte[12]=map[v] totals.pad=totals.pad+1
   else
    ev[0]=nextKeys[v] and 768 or 769 ev[4]=map[v] totals.keys=totals.keys+1
   end
   assert(s.SDL_PushEvent(ev)==1)
  end
 end
 held=nextKeys
end
local function pulse(v)
 set({[v]=not held[v]},usingPad)
end
local function log(...)
 print(...) io.flush()
end
function d.begin(g,lib,k,p,c,device)
 s=lib keys=reverse(k) pad=reverse(p) clock=c
 start=clock() prev=start
 log('run',kind,'audio device (dummy)',device,'start room',g.room,'route',g.route,'saved',g.seq or 0)
 assert(device>0)
end
function d.sample(a)
 totals.audio=totals.audio+1 totals.samples=totals.samples+ffi.sizeof(a)/2
end
local shots={}
local function snap(D,name)
 if shots[name] then return end
 shots[name]=true
 local f=assert(io.open(out..'/'..name..'.ppm','wb'))
 f:write('P6\n640 480\n255\n')
 local line=ffi.new('uint8_t[1920]')
 for y=0,239 do
  for x=0,319 do
   local c=D.pixels[y*320+x]
   for i=0,2 do local z=bit.rshift(c,16-8*i) line[6*x+i]=z line[6*x+3+i]=z end
  end
  local row=ffi.string(line,1920)
  f:write(row,row)
 end
 f:close()
end
local lastRoom,roomStart,routeStart,help=-1,0,0,0
local oldKey,oldHeld,oldOpen,oldLoot
local instantKeys=0
local prevPads,prevWard,prevShrines,prevReady=0,false,0,0
local early,wards,shrines,refunds=0,0,0,0
local seen={}
local firstStep,lastSeq
function d.step(g,k,b)
 firstStep=firstStep or clock()
 if g.mode=='play' and not g.pause and g.room>=1 and g.room<=5 then
  seen[g.route..'-'..g.room]=true
 end
 if not expectSaveFailure then assert(not g.failed,'save failed') end
 totals.steps=totals.steps+1
 if g.mode=='play' and not g.pause and not b.start then
  if k.l or k.r or k.u or k.d then totals.travel=totals.travel+1 end
  if k.a then totals.attack=totals.attack+1 end
  if b.b then totals.dash=totals.dash+1 end
  if k.a or k.l or k.r or k.u or k.d or k.b then totals.active=totals.active+1 end
 end
 if g.room~=lastRoom then
  if lastRoom>=1 and lastRoom<=5 then
   if kind~='camp' then
    assert(oldOpen and not oldKey)
    totals.rooms=totals.rooms+1
   end
  end
  if g.room==1 then routeStart=totals.active end
  log('room',g.route,g.room,'active s',string.format('%.2f',totals.active/60),'hp',g.hp,'weapon',g.weapon,'charm',g.charm,'frames',totals.frames)
  if g.room==6 then
   log('clear',g.clears,'route active s',string.format('%.2f',(totals.active-routeStart)/60),'retries',totals.falls,'wall',string.format('%.2f',clock()-start))
  end
  lastRoom=g.room roomStart=totals.steps help=0
 elseif g.mode=='play' then
  if prevPads>0 and #g.pads==0 and #g.foes>0 then
   if prevWard then wards=wards+1 assert(g.slow>0)
   else early=early+1 assert(g.haste>0) end
  end
  if prevShrines>0 and #g.shrines==0 then shrines=shrines+1 end
  if g.ready==0 and prevReady>1 then refunds=refunds+1 end
 end
 prevPads=#g.pads prevWard=g.boss and g.boss.ward prevShrines=#g.shrines prevReady=g.ready
 if g.help>help then totals.falls=totals.falls+1 log('retry',g.route,g.room,g.help) end
 help=g.help
 if g.open and not oldOpen then
  assert(#g.pads==0 and #g.foes==0 and not g.key)
  totals.doors=totals.doors+1
  if g.room>0 then assert(g.heldKey) end
 end
 if g.heldKey and not oldHeld then
  totals.keysTaken=totals.keysTaken+1
  if not oldKey then instantKeys=instantKeys+1 end
 end
 if g.key then assert(#g.foes==0 and not g.open and not g.heldKey) end
 if g.heldKey then assert(#g.foes==0 and g.open==(#g.pads==0)) end
 if oldLoot and not g.chest then totals.loot=totals.loot+1 end
 oldKey=g.key oldHeld=g.heldKey oldOpen=g.open oldLoot=g.chest
 assert(totals.steps-roomStart<11000,'stuck '..g.room..' '..g.task..' '..#g.foes..' '..#g.pads..' '..g.mode)
end
local function drive(g)
 if g.mode=='weapon' then pulse('a') return end
 local p=g.p
 local secret=not alternate and g.secret
 local shrine
 if not alternate and g.night and #g.foes>0 and #g.pads==0 and g.wave>=2 then
  for _,q in ipairs(g.shrines) do
   if q.kind~=4 or g.hp<=5 then shrine=q end
  end
 end
 local target=g.chest or secret or g.pads[1] or shrine or g.foes[1] or g.key or g.gate
 local fighting=target==g.foes[1]
 local x,y=target.x-p.x,target.y-p.y
 local r=x*x+y*y
 local range=({28,61,34,69})[g.weapon]
 local k={a=g.room==0 and not g.open or g.task=='d' and #g.pads>0 and r<28^2}
 -- Hold to engage a group, release to cross empty ground or collect the key.
 local reach=({47,121,65,112})[g.weapon]
 for _,e in ipairs(g.foes) do
  if not e.ward and (p.x-e.x)^2+(p.y-e.y)^2<=reach^2 then k.a=true end
 end
 if (not fighting or r>range*range) and (g.room~=0 or g.open) then
  k.r=x>2 k.l=x< -2 k.u=y< -2 k.d=y>2
 end
 if (secret or shrine or g.task=='r' and #g.pads>0) and r<40^2 and g.ready==0 then k.b=true end
 for _,a in ipairs(g.haz) do
  local radius=(p.x-a.x)^2+(p.y-a.y)^2
  if (not alternate or totals.steps%4==0) and a.t>0 and a.t<=6 and radius<a.r^2 and radius>=a.hole^2 and g.ready==0 then k.b=true end
 end
 if held.b or g.dash>0 then k.b=nil end
 set(k,(g.route%2==0)~=alternate)
end
local function leave(g)
 if not g.pause then pulse('start')
 elseif g.pause~=6 then pulse('u')
 else pulse('a') end
end

local probe
if kind=='checks' or expectSaveFailure or kind=='charm' then
 local function close()
  ffi.fill(ev,64) ev[0]=256 assert(s.SDL_PushEvent(ev)==1)
 end
 probe=dofile(assert(os.getenv('TD_TESTS'))..'/checks.lua')(set,drive,leave,totals,log,kind,close)
end
function d.input(g)
 if probe then probe(g) return end
 if kind=='reset' then assert(g.room==0 and not g.seq) leave(g) return end
 if kind=='backup' then
  assert(g.seq==1 and g.room==1 and g.weapon==1 and g.note=='backup')
  leave(g) return
 end
 if kind=='health' then
  assert(g.room==3 and g.charm==1 and g.mode=='play' and g.hp==8 and g.clean==0 and g.mute)
  leave(g) return
 end
 if kind=='resume' then
  assert(g.room==1 and g.seq==2 and g.route==1) leave(g) return
 end
 if kind=='camp' and g.room==1 then
  if not g.pause then pulse('start')
  elseif g.pause~=5 then pulse('u')
  elseif g.confirm and not g.accept then pulse('d')
  else pulse('a') end
  return
 end
 if kind=='camp' and g.room==6 then leave(g) return end
 if totals.frames==0 then set({},false) return end
 if (kind=='smoke' or kind=='trace') and g.room==1 and not g.chest then leave(g) return end
 if g.clears==24 and g.room==6 then leave(g) return end
 if g.mode=='charm' or g.mode=='weapon' then
  local chosen=g.mode=='charm' and (g.route-1+(alternate and 2 or 0))%4+1 or ((g.route>12)~=alternate and 2 or 1)
  if g.choice~=chosen then pulse('r') else pulse('a') end
 elseif g.mode~='play' then pulse('a')
 else drive(g) end
end
function d.frame(g,D)
 local now=clock()
 local diff=(now-prev)*1000
 totals.frames=totals.frames+1 times[#times+1]=diff prev=now
 if diff>33.34 then
  totals.spikes=totals.spikes+1
  log(string.format('long frame %d at %.3fs route %d room %d wave %d mode %s interval %.3f ms step through present %.3f ms save %s',
   totals.frames,now-start,g.route,g.room,g.wave,g.mode,diff,(now-firstStep)*1000,tostring(lastSeq~=g.seq)))
 end
 firstStep=nil lastSeq=g.seq
 if totals.frames==1 then snap(D,'opening') end
 if g.mode=='play' and not g.pause and g.room>0 then
  for _,e in ipairs(g.foes) do
   if e.y>g.p.y and e.y<g.p.y+13 and math.abs(e.x-g.p.x)<8 and e.state~='arrive' then
    local x,y=math.floor(g.p.x+.5),math.floor(g.p.y+.5)
    local yellow=0
    for v=y-31,y-15 do for u=x-10,x+10 do
     if D.pixels[v*320+u]==0xffcf5a then yellow=yellow+1 end
    end end
    if yellow>=16 then
     totals.visible=(totals.visible or 0)+1
     if e.kind=='king' then snap(D,'overlap') else snap(D,'depth') end
    end
   end
  end
 end
 if g.confirm then snap(D,g.confirm)
 elseif g.pause then snap(D,'pause')
 elseif g.boss and g.boss.ward then
  if g.route==24 and g.wave==3 then
   local seal=g.pads[1]
   local name='final-seal-'..seal.num
   if not shots[name] then
    assert(D.pixels[(seal.y-3)*320+seal.x]==0xfff4d2,'next seal covered')
    snap(D,name)
   end
  else snap(D,'ward'..g.route..'-'..g.wave) end
 elseif g.mode=='charm' then snap(D,'charm')
 elseif g.mode=='weapon' then snap(D,'weapon')
 elseif g.mode=='rescue' and (g.route==1 or g.route==12 or g.route==24) then snap(D,'rescue'..g.route)
 elseif g.mode=='home' and (g.route==1 or g.route==12) then snap(D,'camp'..g.route)
 elseif g.room==0 and g.open then snap(D,'gate')
 elseif g.room==1 and g.chest then snap(D,'chest')
 elseif g.route==1 and #g.shots>0 and g.shots[1].t>11 then snap(D,'disc')
 elseif g.room==5 and #g.haz>=3 then snap(D,'boss'..g.route)
 elseif g.room==3 and g.secret and g.age>30 then snap(D,'secret'..g.route)
 elseif g.room==2 and #g.haz>0 then snap(D,'fight'..g.route)
 elseif g.key and #g.pads==0 then snap(D,'key') end
end
function d.finish(g)
 local wall=clock()-start
 table.sort(times)
 for _,k in ipairs{'frames','steps','active','travel','attack','dash','keys','pad','audio','samples','rooms','doors','keysTaken','loot','falls','spikes'} do log(k,totals[k]) end
 local unique=0
 for _ in pairs(seen) do unique=unique+1 end
 log('distinct combat rooms',unique,'overlap frames with visible hood',totals.visible or 0)
 log('early seal sets',early,'wards broken',wards,'shrines',shrines,'dash refreshes',refunds)
 log('keys collected on drop',instantKeys)
 log('final route',g.route,'clears',g.clears,'secrets mask',g.secrets,'stars mask',g.stars,'quit',g.quit)
 log(string.format('wall %.3fs simulated %.3fs active-input %.3fs FPS %.2f interval ms median %.3f p95 %.3f p99 %.3f max %.3f',wall,totals.steps/60,totals.active/60,#times/wall,times[math.ceil(#times*.5)],times[math.ceil(#times*.95)],times[math.ceil(#times*.99)],times[#times]))
 assert(g.quit)
 if expectSaveFailure then assert(g.failed and g.confirm=='exit' and g.accept) end
 if kind=='camp' then assert(g.mode=='home' and g.room==6 and g.pick==1) end
 if kind=='fast' or kind=='real' or alternate then
  assert((totals.visible or 0)>0)
  assert(unique==120 and g.clears==24 and totals.rooms==120 and totals.keysTaken==120 and totals.loot>=24)
  assert(instantKeys>0,'never picked up a key on the drop tick')
  assert((alternate or g.secrets==16777215) and totals.pad>0 and totals.keys>0 and totals.audio>0)
  assert(wards>=13 and early>0 and (alternate or shrines>=24))
  for i=1,3 do assert(shots['final-seal-'..i]) end
  if not alternate then assert(totals.active>=108000) end
 end
end
