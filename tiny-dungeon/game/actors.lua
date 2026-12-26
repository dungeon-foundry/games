local D=require'ink'
local A=require'art'
local R,O,L,T,B=D.rect,D.oval,D.line,D.text,D.diamond
local sin,cos,abs,min,max,floor=math.sin,math.cos,math.abs,math.min,math.max,math.floor
local dark,white,gold,mint,hot=0x141627,0xfff4d2,0xffcf5a,0x68f7dc,0xff655c
local colors={o=0xec7461,h=0xc96163,a=0xdda6ff,w=0x8db3ff,f=0xff89b6,z=0x8fc951,m=0xffac43,c=0xff8355,s=0x986fd1}
local function boss(g,e,x,y)
 local h=g.map.hue
 local c=e.flash>0 and white or h[6]
 local k=(g.route-1)%12+1
 local t=sin(g.time*.1)
 local shade=A.mix(c,dark,.37)
 if g.route==24 then
  for i=0,11 do
   local a=i*math.pi/6+g.time*.015
   B(x+cos(a)*32,y-17+sin(a)*24,4,6,i%2==0 and gold or hot)
  end
 end
 local wide=k==2 or k==4 or k==10
 local w=wide and 23 or 19
 for f=-1,1,2 do
  local u=x+f*16
  if k==3 or k==6 or k==8 or k==9 or k==12 then
   B(u+f*9,y-22+t*6,12,16,dark) B(u+f*9,y-22+t*6,10,13,c)
   B(u+f*12,y-27+t*6,4,6,h[7])
   B(u+f*8,y-9+t*2,9,7,dark) B(u+f*8,y-9+t*2,6,5,shade)
  elseif k==1 or k==7 or k==11 then
   L(u,y-20,u+7*f,y-41,dark,5) L(u,y-20,u+7*f,y-41,h[7],3)
   L(u+3*f,y-32,u+12*f,y-34,h[7],3)
   B(u+7*f,y-40,4,7,c)
  else
   O(u+4*f,y-22,10,11,dark) O(u+4*f,y-22,8,9,shade)
   B(u+5*f,y-22,4,6,h[7])
  end
  O(x+10*f,y-3,8,5,dark)
 end
 O(x,y-17,w+2,18,dark) O(x,y-17,w,16,shade)
 O(x,y-21,w-1,12,c)
 if k==4 or k==5 or k==9 then
  for i=0,3 do B(x-12+i*8,y-29,5,7+i%2*4,h[7]) end
 end
 O(x,y-16,15,10,dark)
 for f=-1,1,2 do
  B(x+7*f,y-16,3,5,e.state=='wind' and white or hot)
  L(x+3*f,y-20,x+12*f,y-24,h[7],3)
  B(x+4*f,y-8,2,4,white)
 end
 for i=-1,1 do B(x+i*7,y-35,4,7-abs(i)*2,dark) B(x+i*7,y-35,3,6-abs(i)*2,gold) end
 R(x-10,y-34,21,5,gold) B(x,y-32,3,4,hot)
 if e.ward then
  for i=1,28 do
   local a=i*math.pi/14+g.time*.03
   B(x+cos(a)*33,y-16+sin(a)*26,2,3,mint)
  end
 end
end
local function foe(g,e)
 local t=g.time
 local k,x,y=e.kind,e.x,e.y
 local c=e.flash and e.flash>0 and white or colors[k]
 local bob=floor(sin(t*.12+x*.02)*1.5)
 if e.state=='arrive' then
  B(x,y-6,11,7,dark) B(x,y-6,9,5,0xa54664) T('!',x,y-10,white) return
 end
 if k=='king' then boss(g,e,x,y+bob) return end
 if k=='s' then
  B(x,y-6,14,9,dark) B(x,y-7,12,7,0x675184)
  B(x,y-16,9,16,dark) B(x,y-16,7,13,c)
  B(x,y-16,4,7,white)
 else
  y=y+bob
  if k=='f' then
   y=y-5
   for f=-1,1,2 do B(x+f*10,y-9+sin(t*.28)*4,7,7,dark) B(x+f*10,y-9+sin(t*.28)*4,5,5,c) end
  elseif k=='z' then
   for f=-1,1,2 do O(x+6*f,y-18,5,5,dark) O(x+6*f,y-18,3,3,c) end
  elseif k=='a' then
   B(x,y-15,9,9,dark) B(x,y-16,7,6,c)
   L(x+10,y-12,x+14,y-6,gold,2) L(x+14,y-6,x+10,y,gold,2)
  elseif k=='m' then
   for i=-1,1 do B(x+i*8,y-15,6,8,dark) B(x+i*8,y-15,4,6,c) end
  elseif k=='w' then
   O(x,y-18,5,5,dark) O(x,y-18,3,3,gold)
   R(x-12,y-5,25,6,dark) R(x-10,y-4,21,3,gold)
  elseif k=='h' or k=='c' then
   for f=-1,1,2 do B(x+f*9,y-16,4,7,white) end
   if k=='c' then B(x,y-19,4,7,hot) else O(x+10,y-6,6,7,dark) O(x+10,y-6,5,5,c) end
  else
   B(x-4,y-18,3,5,0xb3e376) B(x+2,y-17,4,3,0x79c061)
  end
  local w=k=='h' and 12 or 10
  O(x,y-9,w+1,10,dark) O(x,y-9,w-1,8,c)
  O(x-2,y-13,5,3,A.mix(c,white,.28))
  if k=='c' then R(x-9,y-12,19,7,0x3c394e) end
  for f=-1,1,2 do
   B(x+f*4,y-8,2,3,k=='c' and white or dark)
   if e.state=='wind' then L(x+f*2,y-11,x+f*6,y-13,dark,2) end
  end
 end
 local top=y-(k=='s' and 36 or 28)
 R(x-10,top,21,4,dark) R(x-9,top+1,math.ceil(e.hp/e.max*19),2,k=='s' and 0xd793ff or hot)
 if e.state=='wind' then T('!',x+14,top-1,white) end
end
local edges={0xff8362,gold,white}
local function warningKey(r,hole,phase) return (r*256+hole)*3+phase end
local stripes,prewarm=D.sprite(function(x,y,_,r,inner,phase)
 local edge=edges[phase]
 local fill=phase==3 and 0xe75d45 or 0x8a3447
 -- Damage is measured at feet in screen pixels. Leave small gaps in the hatch.
 for j=-r,r do
  local l=floor(math.sqrt(r*r-j*j))
  local hole=inner>abs(j) and floor(math.sqrt(inner*inner-j*j)) or 0
  if j%3==0 or phase==3 and j%2==0 then
   R(x-l,y+j,l-hole,1,fill) R(x+hole,y+j,l-hole,1,fill)
  end
  local w=max(2,l-floor(math.sqrt(max(0,(r-1)^2-j*j)))+1)
  R(x-l,y+j,w,1,edge) R(x+l-w+1,y+j,w,1,edge)
  if hole>0 then R(x-hole,y+j,2,1,mint) R(x+hole,y+j,2,1,mint) end
 end
end)
local function mark(x,y,c,n)
 L(x-n,y-n,x+n,y+n,c,2) L(x-n,y+n,x+n,y-n,c,2)
end
local cross=D.sprite(mark)
local function hazard(a)
 local phase=a.t<1 and 3 or a.t<14 and 2 or 1
 local edge=edges[phase]
 stripes(warningKey(a.r,a.hole,phase),a.x,a.y,a.r,a.r,0xffffff,a.r,a.hole,phase)
 if a.hole==0 then
  local n=max(1,floor(a.t/a.delay*8))
  -- At fractional centers a diagonal can round up to one more line step.
  local x,y=a.x,a.y
  if x+n-(x-n)>2*n or y+n-(y-n)>2*n then mark(x,y,edge,n)
  else cross(n,x,y,n+1,n+1,edge,n) end
 end
end
local function hero(g)
 local p,t=g.p,g.time
 local x,y,f=p.x,p.y,p.dx>=0 and 1 or -1
 A.hero(p,t,g.walk)
 if g.shake>3 and g.inv>0 then
  for s=-1,1,2 do B(x+s*15,y-16,3,6,hot) end
 end
 if g.inv>0 and g.inv%12<6 or g.gift==1 then
  for i=1,16 do O(x+cos(i*.393)*15,y-14+sin(i*.393)*18,1,1,mint) end
 end
 if g.swing>0 and g.weapon==1 then
  local a=math.atan2(g.ay,g.ax)
  local phase=(15-g.swing)/15
  if g.swing<13 then
   for i=1,26 do
    local b=a+phase*3.4-1.6-i*.053
    O(x+cos(b)*32,y-4+sin(b)*28,i<12 and 3 or 2,i<12 and 3 or 2,i<16 and white or mint)
   end
  end
  L(x+cos(a)*8,y-9+sin(a)*8,x+cos(a)*25,y-6+sin(a)*24,white,3)
 elseif g.swing>0 and g.weapon==3 then
  if g.swing<=6 then
   local r=46-g.swing*3
   for i=0,52 do B(x+cos(i*.12)*r,y+sin(i*.12)*r,2,2,gold) end
  end
  A.weapon(3,x+f*13,y-(g.swing>6 and 15 or 2),0,f)
 elseif g.weapon~=2 or #g.shots==0 then A.weapon(g.weapon,x+f*10,y-8,t*.1,f) end
end
local function dashTag(x,y,label)
 local w=label and #label*6+3 or 0
 local u=x-floor(w/2)
 R(u-7,y,15+w,11,dark)
 for i=0,3 do
  for j=-1,1,2 do
   R(u-5+i,y+5+j*(3-i),3,1,mint)
   R(u+i,y+5+j*(3-i),3,1,white)
  end
 end
 if label then T(label,u+8,y+2,white,1,true) end
end
local function number(p)
 T(p.num,p.x,p.y-3,white)
 for i=1,p.num do R(p.x+3*i-2-p.num*1.5,p.y+5,2,2,white) end
end
local function floorSeal(g,p,first)
 local x,y=p.x,p.y
 local active=first or g.task~='p'
 O(x,y,13,9,dark) O(x,y,12,8,active and mint or 0x8792b0) O(x,y,10,6,0x235368)
 if g.task=='p' then
  if not first then number(p) end
 elseif g.task=='r' then A.icon('dash',x,y)
 elseif g.task=='t' then A.icon('star',x,y)
 else
  A.icon('blade',x-4,y)
  R(x+3,y-1,9,3,white) R(x+6,y-4,3,9,white)
 end
end
local sorted={}
local function behind(a,b)
 -- Only the player has no enemy kind. Draw them last on ties.
 if a.y==b.y then return a.kind~=nil and b.kind==nil end
 return a.y<b.y
end
return function(g)
 local t=g.time
 -- Upload the two large rings at startup, before their first combat frame.
 if prewarm and not D.pixels then
  local function warmRing(r,hole)
   for phase=1,3 do
    prewarm(warningKey(r,hole,phase),r,r,r,hole,phase)
   end
  end
  warmRing(122,63)
  warmRing(97,43)
  prewarm=nil
 end
 A.scene(g) A.gate(g)
 if #g.foes>0 then
  for _,pad in ipairs(g.shrines) do
   local x,y,shrine=pad.x,pad.y,A.shrines[pad.kind]
   B(x,y,21,14,dark) B(x,y,19,12,shrine.color) B(x,y,16,11,0x3c3152)
   A.icon(shrine.icon,x,y)
   dashTag(x,y+11,shrine.name)
  end
 end
 if g.blast>0 then
  local r=97-g.blast*4
  for i=1,96 do B(g.origin.x+cos(i*.066)*r,g.origin.y+sin(i*.066)*r,3,2,gold) end
 end
 for _,a in ipairs(g.haz) do hazard(a) end
 for i,p in ipairs(g.pads) do floorSeal(g,p,i==1) end
 if g.secret then
  local x,y=g.secret.x,g.secret.y
  B(x,y,13,8,dark) B(x,y,11,7,0x684d50)
  A.icon('crack',x,y)
  dashTag(x,y+6)
  if t%120<60 then A.spark(x,y-8,gold) end
 end
 if g.chest then A.chest(g.chest.x,g.chest.y,t) end
 local p=g.p
 sorted[1]=p
 for i,e in ipairs(g.foes) do sorted[i+1]=e end
 table.sort(sorted,behind)
 for _,e in ipairs(sorted) do
  O(e.x,e.y,9,4,0x24253d)
  if e==p then O(e.x,e.y,10,4,mint) O(e.x,e.y,8,3,dark) end
 end
 for i,e in ipairs(sorted) do
  if e==p then hero(g) else foe(g,e) end
  sorted[i]=nil
 end
 -- Keep the hood and foot marker visible even under a foreground boss.
 for _,e in ipairs(g.foes) do
  if e.y>=p.y and e.y-p.y<(e.kind=='king' and 46 or 24) and abs(e.x-p.x)<e.r+12 then
   O(p.x,p.y,10,4,mint) O(p.x,p.y,8,3,dark) hero(g) break
  end
 end
 for _,a in ipairs(g.shots) do A.weapon(2,a.x,a.y-4,t*.44) end
 for _,a in ipairs(g.chain) do
  local x,y=(a.x+a.u)*.5+5,(a.y+a.v)*.5-12
  for i=2,1,-1 do
   local c=i==1 and white or 0xaa75ff
   L(a.x,a.y-10,x,y,c,i+1) L(x,y,a.u,a.v-9,c,i+1)
  end
 end
 for _,f in ipairs(g.fx) do B(f.x,f.y,f.t>7 and 2 or 1,1,f.c) end
 if g.prize>0 then
  local v=114-g.prize*.38
  O(122,v,13,13,dark) O(122,v,12,12,gold) O(122,v,10,10,dark)
  A.weapon(g.weapon,122,v+(g.weapon==2 and 0 or 6),t*.23)
  A.spark(110,v+5,white) A.spark(134,v-3,white)
 end
 if g.key then
  local x,y=g.key.x,g.key.y
  O(x,y,15,5,dark) O(x,y,13,4,gold) O(x,y,10,3,dark)
  A.icon('key',x,y-10+sin(t*.1)*2)
  A.spark(x-8,y-18,white)
  A.point(x,y-31,t,gold)
 end
 -- Keep the next number above sprites and particles, below imminent danger.
 local seal=g.task=='p' and g.pads[1]
 if seal then
  O(seal.x,seal.y,7,7,mint) O(seal.x,seal.y,6,6,dark)
  number(seal)
 end
 if #g.foes==0 or g.boss and g.boss.ward then
  for i,pad in ipairs(g.pads) do
   if g.task~='p' or i==1 then A.point(pad.x,pad.y-20,t,mint) end
  end
 end
 -- At the north wall, move beside the hood and below the boss bar.
 for _,a in ipairs(g.haz) do
  local r=(p.x-a.x)^2+(p.y-a.y)^2
  if r>=a.hole^2 and r<a.r^2 and a.t>0 and a.t<=24 and g.slow==0 then
   local x,y=p.x,p.y-41
   if y<44 then x=p.x+18 y=max(44,p.y-20) end
   B(x,y,6,8,dark) B(x,y,5,7,hot) T('!',x,y-3,white)
   break
  end
 end
end
