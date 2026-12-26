local sounds=require'sound'
local routes=require'routes'
local G={}
local abs,max,min,sqrt,cos,sin=math.abs,math.max,math.min,math.sqrt,math.cos,math.sin
local function unit(x,y)
 local d=sqrt(x*x+y*y)
 if d<.001 then return 0,0,0 end
 return x/d,y/d,d
end
local function toward(a,b) return unit(b.x-a.x,b.y-a.y) end
local function dist(a,b) local _,_,d=toward(a,b) return d end
local function bound(p)
 p.y=min(200,max(53,p.y))
 local w=min(137,181-1.6*abs(126-p.y))
 p.x=min(160+w,max(160-w,p.x))
end
local function sound(g,k) if not g.mute then g.play(sounds[k]) end end
local function burst(g,p,c,n)
 for i=1,n do
  local a=i*2.4
  local speed=1+i%5*.38
  table.insert(g.fx,{x=p.x,y=p.y-7,vx=cos(a)*speed,vy=sin(a)*speed-1,c=c,t=12+i%13})
 end
end
local function note(g,event,t) g.note=event g.show=t or 92 end
local S=require'save'
local function save(g) g.failed=not S.write(g) end
local function maxhp(g) return g.charm==1 and 9 or 7 end
local function flag(g) return bit.lshift(1,g.route-1) end
local function found(g) return bit.band(g.secrets,flag(g))~=0 end

local specs={o={8,.57},h={12,.68},a={8,.52},c={10,.74},w={11,.55},f={6,1},m={14,.45},z={11,.82},s={8,0},king={92,.47}}
local function spawn(g,x,y,k)
 local hp=specs[k][1]
 if k=='king' then hp=hp+((g.route-1)%#routes)*4 end
 local e={x=x,y=y,hp=hp,max=hp,t=27,state='arrive',kind=k,r=k=='king' and 15 or 8,step=0}
 g.foes[#g.foes+1]=e
 return e
end
local points={{48,115},{96,74},{168,62},{259,97},{270,144},{211,185},{126,188},{66,157}}
local function mark(g)
 if g.room==3 and not found(g) then
  local q=points[(g.route+3)%8+1]
  g.secret={x=q[1],y=q[2]}
 end
end
local function addPack(g,pack)
 local n=(g.route*13+g.room*2+g.wave*5)%8
 for k in pack:gmatch('.') do
  local q
  repeat
   q=points[n%8+1] n=n+1
  until dist(g.p,{x=q[1],y=q[2]})>65
  spawn(g,q[1],q[2],k)
  n=n+1
 end
end
local function wave(g)
 g.wave=g.wave+1
 if g.room==5 then g.boss=spawn(g,193,96,'king')
 else addPack(g,g.packs[g.wave]) end
end
local function seals(g,task,offset)
 g.task=task
 for i=1,3 do
  local q=points[(g.route+g.room+offset+i*3)%8+1]
  if task=='s' then
   spawn(g,q[1],q[2],'s').state='still'
  else
   table.insert(g.pads,{x=q[1],y=q[2],num=i})
  end
 end
end
local function begin(g)
 if g.task~='-' then seals(g,g.task,0) end
 wave(g)
end
local function enter(g,r)
 g.entryHp=g.hp
 g.room=r g.foes={} g.fx={} g.shots={} g.haz={} g.pads={} g.swing=0 g.cool=0 g.dash=0 g.ready=0 g.freeze=0
 g.walk=false g.p={x=r==0 and 192 or 95,y=r==0 and 87 or 162,dx=.7,dy=-.7}
 g.shrines={} g.haste=0 g.blast=0 g.slow=0 g.prize=0
 local door=(r<=1 or r==6) and 1 or ((r+g.route)%3-1)
 if door==-1 then g.p.x=225 end
 g.gate={x=160+door*60,y=door==0 and 58 or 64} g.open=false g.chest=nil g.inv=0
 g.key=nil g.heldKey=nil
 g.secret=nil g.dodgebuf=0 g.wave=0 g.show=0 g.boss=nil g.age=0 g.shake=0 g.buffer=0 g.chain={}
 g.mode='play' g.map=routes[(g.route-1)%#routes+1] g.night=g.route>#routes
 g.packs={} g.task='-' g.lanes={}
 if r==0 then return end
 if r==6 then g.mode='home' return end
 for pack in g.map[r]:gmatch('[^/]+') do table.insert(g.packs,pack) end
 if r~=5 then
  g.task=g.map.tasks:sub(r,r)
  if g.night then
   -- One layout drives both the floor markings and their timed flares.
   g.packs[1],g.packs[3]=g.packs[3],g.packs[1]
   g.packs[4]=g.map.guests[r]
   g.task=g.map.seals:sub(r,r)
   local path=(g.route+r)%4
   for i=-4,4 do
    if path==0 then
     table.insert(g.lanes,{x=160+i*28,y=126})
    elseif path==1 then
     table.insert(g.lanes,{x=160+i*24,y=126+i*14})
    elseif path==2 then
     local a=i*math.pi/5
     table.insert(g.lanes,{x=160+cos(a)*55,y=126+sin(a)*43})
    elseif i~=0 then
     table.insert(g.lanes,{x=160,y=126+i*18})
    end
   end
  end
 end
 mark(g)
 if g.night then
  g.shrines={{x=98,y=121,kind=(g.route+r)%4+1},{x=222,y=121,kind=(g.route+r+1)%4+1}}
 elseif g.route>1 and (r==1 or r==4 or r==5) then
  g.shrines={{x=160,y=126,kind=1+((g.route-2)%4)}}
 end
 if r==1 then g.chest={x=122,y=145} else begin(g) end
 if r==3 and g.charm==0 then g.mode='charm' g.choice=1 end
end
function G.new(play)
 local g={play=play,time=0,hp=7,weapon=1,route=1,clears=0,charm=0,help=0,secrets=0,stars=0,clean=1,pick=1,swap=0,gift=0}
 local data,recovered=S.read()
 for k,v in pairs(data) do g[k]=v end
 g.mute=g.muteFlag==1
 enter(g,g.room or 0)
 if g.readOnly then g.failed=true
 elseif recovered then note(g,g.seq and 'backup' or 'badSave',160)
 elseif g.seq then note(g,'resume') end
 return g
end
function G.blur(g) if not g.pause then g.pause=1 end end
function G.close(g)
 save(g)
 if not g.failed then g.quit=true return end
 g.pause=6 g.confirm='exit' g.accept=false
end
local function start(g)
 g.route=g.pick g.hp=7 g.weapon=1 g.charm=0 g.help=0 g.clean=1 g.gift=0
 enter(g,1) save(g)
end
local function nextRoom(g)
 g.hp=min(maxhp(g),g.hp+2) g.help=0
 if g.room==5 then
  if g.clean==1 then g.stars=bit.bor(g.stars,flag(g)) end
  g.clears=max(g.route,g.clears) g.pick=min(#routes*2,g.clears+1)
  enter(g,6) g.mode='rescue'
 else
  enter(g,g.room+1)
 end
 save(g)
end
local function menu(g,b)
 local dir=(b.r or b.d) and 1 or (b.l or b.u) and -1 or 0
 if g.confirm then
  if b.b or b.start or b.a and not g.accept then
   g.confirm=nil
  elseif b.a then
   if g.confirm=='exit' then g.quit=true return true end
   local restart=g.confirm=='restart'
   g.confirm=nil g.pause=nil
   if restart then g.hp=maxhp(g) g.clean=0 enter(g,g.room)
   else g.pick=g.route enter(g,6) end
   save(g)
  elseif dir~=0 then g.accept=not g.accept sound(g,'tick') end
  return true
 end
 if b.mute then g.mute=not g.mute save(g) sound(g,'tick') end
 if b.start then g.pause=not g.pause and 1 or nil sound(g,'tick') return true end
 if g.pause then
  local n=g.pause
  if dir~=0 then g.pause=(n-1+dir)%6+1 sound(g,'tick') end
  if b.b then g.pause=nil
  elseif b.a then
   if n==1 then g.pause=nil
   elseif n==2 then g.mute=not g.mute save(g)
   elseif n==3 then g.swap=1-g.swap save(g)
   elseif n==4 or n==5 then
    if g.room==6 then g.pause=nil g.mode='home'
    else g.confirm=n==4 and 'restart' or 'camp' g.accept=false end
   else G.close(g) end
  end
  return true
 end
 if g.mode=='play' then return false end
 g.time=g.time+1
 if dir~=0 then sound(g,'tick') end
 if g.mode=='rescue' then
  if b.a or b.b then g.mode='home' sound(g,'open') end
 elseif g.mode=='home' then
  g.pick=(g.pick-1+dir)%min(g.clears+1,#routes*2)+1
  if b.a then start(g) sound(g,'open') end
 else
  local count=g.mode=='charm' and 4 or 2
  g.choice=(g.choice-1+dir)%count+1
  if b.a then
   if g.mode=='charm' then
    g.charm=g.choice g.hp=min(maxhp(g),g.hp+2)
    g.entryHp=g.hp
   else
    g.weapon=g.offers[g.choice] begin(g)
   end
   g.mode='play' sound(g,'loot') save(g)
  end
 end
 return true
end
local function hurt(g,e)
 if g.dash>0 then
  if g.ready>0 then
   g.ready=0 g.cool=0 burst(g,g.p,0x68f7dc,10) note(g,'dodge',38)
  end
  return
 end
 if g.inv>0 then return end
 local p=g.p
 local x,y=toward(e,p)
 if g.gift==1 then g.gift=0 g.inv=90 burst(g,p,0x68f7dc,18) note(g,'block') return end
 g.clean=0 g.hp=g.hp-1 g.inv=80+g.help*32 g.shake=6 sound(g,'ouch')
 p.x=p.x+12*x p.y=p.y+12*y bound(p)
 burst(g,p,0xff796d,9)
 if g.hp<=0 then g.down=true end
end
local function hit(g,e,x,y,dmg,push)
 if e.hp<=0 or e.state=='arrive' or e.ward then return end
 if e.kind=='king' then push=push*.14 elseif e.kind=='s' or e.state=='wind' then push=0 end
 if g.charm==4 and g.hp<=4 then dmg=dmg+2 end
 if g.help>0 then dmg=dmg+g.help end
 e.hp=e.hp-dmg e.flash=7 e.x=e.x+x*push e.y=e.y+y*push bound(e)
 g.shake=3 g.freeze=2 burst(g,e,0xffe6a3,8) sound(g,'hit')
 if e.kind=='king' and g.wave<=2 and e.hp<e.max*(g.wave==1 and .72 or .35) then
  if g.night and (g.wave==1 or g.route==24) then
   e.ward=true
   seals(g,g.wave==2 and 'p' or g.map.seals:sub(5,5),g.wave*2)
   g.show=0
  end
  addPack(g,g.packs[g.wave]) g.wave=g.wave+1
 end
end
local function nearest(g,p,skip)
 local best,target=500
 for _,e in ipairs(g.foes) do
  if e.hp>0 and e.state~='arrive' and not e.ward and not (skip and skip[e]) then
   local x,y,d=toward(p,e)
   local score=d-(p.dx and (p.dx*x+p.dy*y)*12 or 0)-e.r
   if score<best then best=score target=e end
  end
 end
 return target
end
local function attack(g)
 local p=g.p
 local target=nearest(g,p)
 if g.room==0 then target=g.gate end
 if target and dist(p,target)>.1 then p.dx,p.dy=toward(p,target) end
 g.ax,g.ay=p.dx,p.dy
 g.swing=15 g.cool=({20,32,49,26})[g.weapon]
 if g.charm==3 and g.haste>0 then g.cool=math.floor(g.cool*.70)
 elseif g.charm==3 or g.haste>0 then g.cool=math.floor(g.cool*.76) end
 sound(g,({'cut','cut','thud','spark'})[g.weapon])
end
local function strike(g)
 local p=g.p
 if g.room==0 and dist(g.gate,p)<49 and not g.open then
  g.open=true burst(g,g.gate,0x93f4b4,28) sound(g,'open') g.shake=6 g.freeze=5
 elseif g.weapon==1 then
  for _,e in ipairs(g.foes) do
   local x,y,d=toward(p,e)
   if d<34+e.r and (d<17 or x*g.ax+y*g.ay>-.28) then hit(g,e,x,y,4,14) end
  end
 elseif g.weapon==2 then
  table.insert(g.shots,{x=p.x,y=p.y,vx=g.ax*4,vy=g.ay*4,t=0,seen={}})
 elseif g.weapon==3 then
  p.x=p.x+g.ax*15 p.y=p.y+g.ay*15 bound(p)
  for _,e in ipairs(g.foes) do
   local x,y,d=toward(p,e)
   if d<40+e.r then hit(g,e,x,y,9,23) e.stun=17 end
  end
  g.shake=5 burst(g,p,0xffbc53,19)
 else
  local seen={}
  local src=p
  for i=1,3 do
   local e=nearest(g,src,seen)
   if not e or dist(src,e)>(i==1 and 115 or 74) then break end
   local x,y=toward(src,e)
   table.insert(g.chain,{x=src.x,y=src.y,u=e.x,v=e.y,t=8})
   hit(g,e,x,y,i==1 and 4 or 3,3) seen[e]=true src=e
  end
 end
end
local function projectiles(g)
 for i=#g.chain,1,-1 do local a=g.chain[i] a.t=a.t-1 if a.t==0 then table.remove(g.chain,i) end end
 for i=#g.shots,1,-1 do
  local a=g.shots[i] a.t=a.t+1
  if a.t==30 then a.seen={} end
  if a.t>=30 then local x,y=toward(a,g.p) a.vx=x*5 a.vy=y*5 end
  a.x=a.x+a.vx a.y=a.y+a.vy
  for _,e in ipairs(g.foes) do
   if dist(a,e)<e.r+6 and not a.seen[e] then
    hit(g,e,a.vx/5,a.vy/5,3,6) a.seen[e]=true
   end
  end
  if a.t>90 or a.t>=30 and dist(a,g.p)<7 then table.remove(g.shots,i) end
 end
end
local function warn(g,x,y,r,t,inside)
 table.insert(g.haz,{x=x,y=y,r=r,t=t,delay=t,hole=inside or 0})
end
local function pattern(g,e,move)
 local x,y,d=toward(e,g.p)
 local a,b=g.p.x,g.p.y
 local t=e.kind=='king' and 58 or 45
 if move=='rush' then
  local q={x=e.x+min(111,d+18)*x,y=e.y+min(111,d+18)*y} bound(q)
  e.tx,e.ty=q.x,q.y
  local n=math.ceil(dist(e,q)/14)
  for i=1,n do warn(g,e.x+(q.x-e.x)*i/n,e.y+(q.y-e.y)*i/n,15,t) end
 elseif move=='ring' then warn(g,e.x,e.y,97,t,43)
 elseif move=='bloom' then
  warn(g,a,b,28,t)
  for i=1,6 do local u=i*math.pi/3+e.step warn(g,a+cos(u)*60,b+sin(u)*60,21,t+14) end
 elseif move=='cross' then
  for i=-4,4 do warn(g,a+i*28,b,18,t) if i~=0 then warn(g,a,b+i*28,18,t) end end
 elseif move=='fan' then
  for i=-1,1 do
   local u=math.atan2(y,x)+i*.55
   for j=1,5 do warn(g,e.x+cos(u)*j*26,e.y+sin(u)*j*26,16,t+j*4) end
  end
 elseif move=='tide' then
  for i=0,9 do warn(g,35+28*i,b,21,t+i*3) end
 elseif move=='rain' then
  for i=0,4 do warn(g,a+cos(i*2.4)*i*17,b+sin(i*2.4)*i*15,25,t+i*10) end
 elseif move=='quake' then warn(g,e.x,e.y,58,t) warn(g,e.x,e.y,122,t+32,63)
 elseif move=='leap' then e.tx=a e.ty=b warn(g,a,b,25,t)
 elseif move=='shot' then warn(g,a,b,20,t)
 else
  e.tx=e.x+x*min(23,d) e.ty=e.y+y*min(23,d)
  warn(g,e.tx,e.ty,e.kind=='h' and 29 or 19,t-8) t=t-8
 end
 e.t=t e.state='wind'
end
local moves={o='bite',a='shot',h='bite',c='rush',f='bite',w='ring',m='fan',z='leap'}
local reach={o=33,h=42,a=122,c=98,w=82,f=31,m=112,z=92,king=118}
local function enemy(g,e)
 local x,y,d=toward(e,g.p)
 local k=e.kind
 e.flash=max(0,(e.flash or 0)-1)
 if (e.stun or 0)>0 and e.state=='hunt' then e.stun=e.stun-1 return end
 e.t=e.t-1
 if e.state=='hunt' then
  local speed=specs[k][2]*(g.night and 1.15 or 1)
  e.x=e.x+x*speed e.y=e.y+y*speed
  if d<reach[k] then
   local move=moves[k]
   if k=='king' and g.route==24 then
    move=({'bloom','tide','quake','cross','leap','rain'})[(e.step+2*g.wave-2)%6+1]
   elseif k=='king' then
    local m={} for word in g.map.boss:gmatch('%a+') do m[#m+1]=word end
    if g.night then
     table.insert(m,2,({'tide','ring','rush','rain'})[1+g.route%4])
     move=m[#m-e.step%#m]
    else move=m[e.step%#m+1] end
   end
   e.step=e.step+1 pattern(g,e,move)
  end
 elseif e.state=='wind' and e.t<=0 then
  e.state='rest' e.t=k=='king' and 30 or 56
  if e.tx then e.x=e.tx e.y=e.ty e.tx=nil end
 elseif (e.state=='rest' or e.state=='arrive') and e.t<=0 then e.state='hunt' end
 if k~='s' and e.state~='wind' then
  for _,v in ipairs(g.foes) do
   if e~=v then
    local u,w,len=toward(v,e)
    if len<e.r+v.r+2 then e.x=e.x+u*.85 e.y=e.y+w*.85 end
   end
  end
  bound(e)
 end
end
local shrineEvents={'blast','haste','freeze','heal'}
local function fight(g)
 projectiles(g)
 for _,pad in ipairs(g.shrines) do
  if g.dash>0 and dist(g.p,pad)<20 and #g.foes>0 then
   local event=shrineEvents[pad.kind]
   if pad.kind==1 then
    for _,e in ipairs(g.foes) do
     local x,y,d=toward(pad,e)
     if d<97 then hit(g,e,x,y,8,19) end
    end
    g.blast=14 g.origin=pad
   elseif pad.kind==2 then g.haste=360
   elseif pad.kind==3 then g.slow=186
   else
    local limit=maxhp(g)
    if g.hp>=limit then event='full' elseif g.hp==limit-1 then event='healOne' end
    g.hp=min(limit,g.hp+2)
   end
   note(g,event,65)
   g.shrines={} burst(g,pad,0x68f7dc,22) sound(g,'open')
   break
  end
 end
 if #g.foes>0 and g.age%189==98 and g.slow==0 then
  for _,q in ipairs(g.lanes) do warn(g,q.x,q.y,18,60) end
 end
 for i=#g.haz,1,-1 do
  local a=g.haz[i] if g.slow==0 or a.t<=0 then a.t=a.t-1 end
  if a.t==0 then
   local d=dist(g.p,a)
   if d<a.r and d>=a.hole then hurt(g,a) end
  elseif a.t< -7 then table.remove(g.haz,i) end
 end
 for i=#g.foes,1,-1 do
  local e=g.foes[i]
  if e.hp<=0 then
   table.remove(g.foes,i) burst(g,e,0xf99783,16)
   if #g.foes==0 then
    g.haz={}
    if g.wave<#g.packs then wave(g) else g.key={x=e.x,y=e.y} sound(g,'loot') end
   end
  elseif g.slow==0 or e.state=='arrive' then enemy(g,e)
  else e.flash=0 end
 end
 for i=#g.pads,1,-1 do
  local a=g.pads[i]
  if g.task=='t' then
   a.x=a.x+cos(g.age*.033+i)*.51 a.y=a.y+sin(g.age*.033+i)*.51 bound(a)
  end
  if dist(g.p,a)<14 and (g.task~='p' or i==1) and (g.task~='r' or g.dash>0) and (g.task~='d' or g.swing>0) then
   burst(g,a,0x68f7dc,13) sound(g,'tick') table.remove(g.pads,i)
   if #g.foes>0 then
    g.ready=0
    if #g.pads==0 then
     if g.boss then
      g.boss.ward=false g.slow=max(g.slow,120) note(g,'ward',75)
     else
      g.haste=max(g.haste,240) note(g,'early',75)
     end
    end
   end
  end
 end
end
local timers={'shake','cool','ready','dash','inv','swing','show','haste','slow','blast','prize','buffer','dodgebuf'}
function G.tick(g,k,b)
 if menu(g,b) then return end
 g.time=g.time+1
 if b.a then g.buffer=10 end
 if b.b then g.dodgebuf=9 end
 if g.freeze>0 then g.freeze=g.freeze-1 return end
 g.age=g.age+1
 for i=#g.fx,1,-1 do
  local f=g.fx[i] f.x=f.x+f.vx f.y=f.y+f.vy f.vy=f.vy+.12 f.t=f.t-1
  if f.t<1 then table.remove(g.fx,i) end
 end
 for _,v in ipairs(timers) do g[v]=max(0,(g[v] or 0)-1) end
 local p=g.p
 local x,y,d=unit((k.r and 1 or 0)-(k.l and 1 or 0),(k.d and 1 or 0)-(k.u and 1 or 0))
 g.walk=d>0
 if g.dash==0 then
  if d>0 then p.dx=x p.dy=y end
  if g.dodgebuf>0 and g.ready==0 then g.ready=g.charm==2 and 26 or 44 g.dash=10 g.dodgebuf=0 sound(g,'dash') end
 end
 if g.dash>0 then
  x=p.dx*4.3 y=p.dy*4.3
  burst(g,p,0x77f9ed,1)
 else x=x*1.52 y=y*1.52 end
 p.x=p.x+x p.y=p.y+y bound(p)
 if g.chest and dist(p,g.chest)<17 then
  burst(g,g.chest,0xffdf62,30) sound(g,'loot') g.chest=nil g.prize=34 g.swing=0 g.cool=0
  g.offers={g.map.weapon,g.route==1 and 1 or (g.map.weapon+(g.night and 1 or g.route%3))%4+1}
  g.mode='weapon' g.choice=1 return
 end
 if g.secret and dist(p,g.secret)<17 and g.dash>0 then
  g.secrets=bit.bor(g.secrets,flag(g)) g.secret=nil g.gift=1
  burst(g,p,0xffd26a,28) sound(g,'loot') note(g,'shield') save(g)
 end
 if (k.a or g.buffer>0) and g.cool==0 and g.dash==0 then attack(g) g.buffer=0 end
 if g.swing==(g.weapon==3 and 6 or 12) then strike(g) end
 fight(g)
 if g.down then
  g.down=false g.hp=maxhp(g) g.clean=0 g.help=min(3,g.help+1)
  enter(g,g.room) note(g,'retry',125) save(g) return
 end
 -- Touch either the floor ring or the raised key. Check after combat so a
 -- drop at the player's feet is picked up even without a movement event.
 local key=g.key
 if key and (dist(p,key)<16 or (p.x-key.x)^2+(p.y-key.y+14)^2<10^2) then
  g.heldKey=key key.taken=g.time g.key=nil
  burst(g,key,0xffdc5d,18)
  if #g.pads>0 then sound(g,'tick') end
 end
 if g.heldKey and not g.open and #g.pads==0 then
  g.open=true sound(g,'open') return
 end
 if g.open and dist(g.gate,p)<16 then
  nextRoom(g)
 end
end
-- SDL and LÖVE send edges independently for keys, buttons and each axis.
-- Releasing one source must not release another or repeat a menu choice.
function G.input(g)
 local input={}
 local keys,buttons,stick,axes,held,press={},{},{},{},{},{}
 local function set(source,k,down)
  if down and not held[k] then press[k]=true end
  source[k]=down or nil
  held[k]=keys[k] or buttons[k] or stick[k]
 end
 function input.reset(unplug)
  keys,buttons,stick,held,press={},{},{},{},{}
  if unplug then axes={} end
 end
 function input.button(k,down,pad)
  if not k then return end
  if pad and g.swap==1 then
   if k=='a' then k='b' elseif k=='b' then k='a' end
  end
  set(pad and buttons or keys,k,down)
 end
 function input.axis(y,value)
  local old=axes[y]
  local k=y and (value<0 and 'u' or 'd') or (value<0 and 'l' or 'r')
  if abs(value)<(k==old and .30 or .50) then k=nil end
  if old==k then return end
  axes[y]=k
  if old then set(stick,old,false) end
  if k and (not axes[not y] or not g.pause and g.mode=='play') then
   set(stick,k,true)
  end
 end
 function input.tick()
  -- Keep taps that began and ended between two fixed updates.
  local active=held
  if next(press) then
   active={}
   for k in pairs(held) do active[k]=true end
   for k in pairs(press) do active[k]=true end
  end
  local swap,pause,mode=g.swap,g.pause,g.mode
  G.tick(g,active,press)
  if swap~=g.swap then input.reset()
  elseif (not pause)~=(not g.pause) or mode~=g.mode then
   for k in pairs(stick) do set(stick,k,false) end
  end
  if next(press) then press={} end
 end
 function input.state() return held,press end
 return input
end
G.draw=require'view'
return G
