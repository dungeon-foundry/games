local D=require'ink'
local R,O,L,T,B=D.rect,D.oval,D.line,D.text,D.diamond
local sin,cos,abs,min,max,floor=math.sin,math.cos,math.abs,math.min,math.max,math.floor
local dark,white,gold,mint,hot=0x141627,0xfff4d2,0xffcf5a,0x68f7dc,0xff655c
local A={}
local function mix(a,b,t)
 local c=0
 for i=0,16,8 do c=c+floor(bit.band(bit.rshift(a,i),255)*(1-t)+bit.band(bit.rshift(b,i),255)*t)*2^i end
 return c
end
A.mix=mix
local function spark(x,y,c)
 L(x-2,y,x+2,y,c) L(x,y-3,x,y+3,c) R(x,y,1,1,white)
end
A.spark=spark
local function foliage(x,y,r,h,zone)
 local c=h[6]
 local deep=mix(h[2],c,.36)
 if zone==2 or zone==4 or zone==7 or zone==12 then
  B(x,y-r*.6,r*.54,r*1.35,dark)
  B(x,y-r*.6,r*.43,r*1.16,c)
  L(x,y-r*1.65,x,y,white) L(x,y-r*.8,x+r*.38,y-r*.5,deep)
 elseif zone==3 or zone==5 or zone==9 or zone==11 then
  O(x,y,r,r*.75,h[2])
  for i=0,4 do
   local a=i*1.256
   O(x+cos(a)*r*.52,y-2+sin(a)*r*.43,r*.46,r*.38,i%2==1 and mix(c,white,.28) or c)
  end
  B(x,y-3,3,3,h[7])
 elseif zone==8 or zone==10 then
  R(x-r,y-r,r*2,r*2,dark) R(x-r+1,y-r+1,r*2-2,r*2-2,deep)
  R(x-r+1,y-r+1,r*2-2,3,c) R(x,y-r+2,1,r*2-4,h[7])
  R(x-r+2,y+2,r-3,1,c)
 else
  O(x,y,r+1,r*.84,dark) O(x,y-1,r,r*.81,deep)
  O(x-1,y-r*.5,r*.86,r*.56,mix(c,h[2],.33))
  B(x-r*.35,y-r*.85,r*.42,r*.27,c)
  B(x+r*.36,y-r*.58,r*.28,r*.24,c)
 end
end
local function stone(x,y,w,h,p)
 B(x,y+h,w,math.floor(w*.6),dark)
 R(x-w,y,w*2+1,h,dark)
 R(x-w+1,y,w-1,h,p[2]) R(x,y,w,h,p[3])
 for i=0,w-1 do
  local a=math.floor(i*.6)
  R(x-w+i,y+a,1,h,p[2]) R(x+w-i,y+a,1,h,p[3])
 end
 B(x,y,w,math.floor(w*.6),p[5])
 B(x,y-1,w-1,math.floor(w*.6)-1,p[4])
 L(x-w+1,y,x,y-w*.6,p[5])
end
local function landscape(g)
 local h=g.map.hue
 local zone=(g.route-1)%12+1
 local room=g.room
 local seed=room*37+g.route
 local function rand(n) seed=seed*16807%2147483647 return seed%n end
 for y=0,239 do R(0,y,320,1,mix(h[2],dark,.28+y*.0029)) end
 for i=1,36 do
  local x,y=rand(320),22+rand(200)
  -- These random silhouettes belong only to the room, not the sprite atlas.
  B(x,y,5+rand(31),4+rand(10),h[1],true)
  R(x-3,y,6,40+rand(50),h[1])
 end
 for i=1,170 do
  local x,y=rand(320),rand(220)
  R(x,y,rand(6)+1,1,rand(3)==0 and h[3] or h[2])
 end
 for i=1,56 do
  local x,y=rand(320),rand(210)
  if rand(7)==1 then spark(x,y,h[5]) else R(x,y,1,1,h[6]) end
 end
 -- Recessed back walls. The near lip stays below every actor's feet.
 for side=-1,1,2 do
  for i=0,6 do
   local x=160+side*(42+16*i) local y=28+i*10
   stone(x,y,14,24,h)
   if i%2==1 then B(x,y+15,2,4,h[5]) end
  end
 end
 for row=-8,8 do
  for col=-5,5 do
   local x,y=160+col*32+(row%2)*16,126+row*10
   if abs(x-160)<=144 and abs(x-160)+1.6*abs(y-126)<=200 then
    B(x,y+13,16,10,dark)
    B(x,y+11,16,10,h[2])
    B(x,y+7,16,10,h[3])
    B(x,y+2,16,10,h[2])
    B(x,y,16,10,h[5])
    local color=mix(h[3],h[4],.35+rand(7)*.1)
    if g.night then color=mix(color,0x232044,.28) end
    B(x,y,15,9,color)
    L(x-13,y,x-5,y-5,mix(color,h[5],.5))
    if rand(3)==1 then
     for i=1,4 do R(x+rand(15)-9,y+rand(6)-3,rand(3)+1,1,h[3]) end
    elseif rand(8)==1 then B(x,y,5,3,h[3]) B(x,y,3,2,h[4]) end
   end
  end
 end
 -- An inset compass mosaic.
 local c=mix(h[5],h[7],.18)
 local petals=({8,4,6,3,5,12,8})[room+1]
 for i=0,31 do
  local a=i*math.pi/16
  B(160+cos(a)*42,126+sin(a)*26,2,1,c)
 end
 for i=0,petals-1 do
  local a=i*2*math.pi/petals+room*.44
  L(160+cos(a)*12,126+sin(a)*7,160+cos(a)*34,126+sin(a)*20,c,2)
 end
 B(160,126,14,9,h[3]) B(160,126,11,7,c) B(160,126,9,5,h[4])
 B(160,126,4,3,c)
 for _,q in ipairs(g.lanes) do
  B(q.x,q.y,16,8,h[1]) B(q.x,q.y,14,7,0x524575)
  B(q.x,q.y,6,3,0xa78ee2) B(q.x,q.y,4,2,h[1])
 end
 for side=-1,1,2 do
  for i=0,5 do
   local x=160+side*(56+16*i) local y=34+i*10
   if math.abs(x-g.gate.x)>27 then
    foliage(x,y,8+rand(4),h,zone)
    foliage(x-6,y+5,4,h,zone)
   end
  end
  for i=0,4 do
   local x=160+side*(134-i*15) local y=173+i*9
   foliage(x,y,rand(6)+4,h,zone)
   if i%2==1 then L(x,y+3,x,y+13,h[3],2) B(x,y+10,2,4,h[6]) end
  end
  local x=160+side*131
  stone(x,62,11,24,h) stone(x,57,13,6,h)
  B(x,75,3,6,h[7])
  R(x-6,43,13,13,dark) R(x-4,44,9,10,h[7]) R(x-1,44,3,10,white)
  B(x,42,10,4,dark) B(x,40,8,3,h[5]) B(x,36,2,4,h[7])
 end
 if room==5 then
  for _,x in ipairs{g.gate.x-33,g.gate.x+33} do
   R(x-6,24,13,16,dark) B(x,39,6,7,dark)
   R(x-5,24,11,15,0xb63b5d) B(x,38,5,6,0xb63b5d)
   B(x,34,3,4,gold)
  end
 end
end
function A.scene(g)
 D.background(g.room+g.route*10,landscape,g)
 local t=g.time
 for i=1,15 do
  local x=160+((i%2==1) and 1 or -1)*(78+i*17%78)
  local y=(i*43-t*.12)%207
  if y<47 or y>174 then R(x+sin(i+t*.03)*5,y,2,1,g.map.hue[7]) end
 end
end
-- The same pictures mark the floor, the current goal and the menu choices.
-- Draw them at native pixel size. LÖVE stamps each one from the atlas.
local pictures={}
local stamp=D.sprite(function(x,y,_,id) pictures[id](x,y) end)
function A.icon(id,x,y) stamp(id,x,y,10,10,0xffffff,id) end
local blue,orange,purple=0x75caff,0xf2913c,0xcf93ff
function pictures.key(x,y)
 R(x-3,y-3,7,13,dark) R(x,y+2,8,7,dark)
 O(x,y-4,6,6,dark) O(x,y-4,5,5,gold) O(x,y-4,2,2,dark)
 R(x-2,y,4,9,gold) R(x+1,y+3,5,2,gold) R(x+1,y+6,4,2,gold)
 R(x-3,y-7,3,1,white) R(x-1,y+1,1,6,white)
end
function pictures.lock(x,y)
 O(x,y-3,7,7,dark) O(x,y-3,5,5,white) O(x,y-3,3,3,dark)
 R(x-8,y-3,17,13,dark) R(x-7,y-2,15,10,0xb63b5d) R(x-7,y-2,15,7,hot)
 R(x-5,y-1,4,1,white) O(x,y+1,2,2,dark) R(x-1,y+1,3,5,dark)
end
function pictures.door(x,y)
 O(x,y-2,8,8,blue) R(x-8,y-2,17,11,blue)
 O(x,y-2,6,6,dark) R(x-6,y-2,13,11,dark)
 L(x-4,y,x,y-4,mint,2) L(x,y-4,x+4,y,mint,2)
 R(x-1,y-2,3,8,mint) R(x-9,y+8,19,2,white)
end
function pictures.chest(x,y)
 R(x-9,y-5,19,13,0xb84d36) R(x-8,y-7,17,6,orange)
 R(x-8,y-5,17,2,white) R(x-9,y-1,19,3,dark)
 for s=-1,1,2 do R(x+s*6-1,y-7,2,15,gold) end
 R(x-3,y-2,7,7,gold) R(x-1,y,3,3,dark)
end
function pictures.blade(x,y)
 L(x-6,y+5,x+4,y-5,dark,5) L(x-5,y+5,x+6,y-6,blue,3)
 L(x-4,y+3,x+7,y-8,white,2) R(x+5,y-8,4,3,white)
 L(x-7,y-1,x,y+6,dark,4) L(x-7,y-1,x,y+6,gold,2)
 L(x-7,y+6,x-5,y+4,orange,3) B(x-7,y+7,2,2,gold)
end
function pictures.vines(x,y)
 for j=-1,1,2 do
  L(x-9,y+j*4-2,x+7,y+j*4,0x337560,3)
  B(x+j*6,y+j*4,4,3,0x93d86c)
 end
 pictures.blade(x,y)
end
function pictures.dash(x,y)
 for i=-1,1 do
  local u=x+i*6-2
  L(u,y-5,u+5,y,i==1 and white or mint,2)
  L(u+5,y,u,y+5,i==1 and white or mint,2)
 end
end
function pictures.heart(x,y)
 O(x-4,y-3,4,4,hot) O(x+4,y-3,4,4,hot) B(x,y,8,8,hot)
 R(x-5,y-5,3,2,white) R(x-6,y-3,2,2,white)
end
function pictures.boot(x,y)
 R(x-4,y-6,9,13,blue) R(x+3,y+1,5,6,blue) R(x-5,y+5,14,3,orange)
 R(x-5,y-7,11,3,gold) R(x+1,y-2,4,2,white) R(x+1,y+1,4,1,white)
 for i=0,2 do R(x-10+i*2,y-3+i*3,7-i,2,mint) end
end
function pictures.glove(x,y)
 R(x-5,y-3,12,10,orange) R(x-4,y+5,10,4,0xc55d46)
 for i=0,3 do R(x-5+3*i,y-6-i%3,2,8,gold) end
 R(x-9,y-1,4,5,gold) R(x-7,y+2,4,3,orange) R(x-4,y+5,10,2,white)
end
function pictures.fang(x,y)
 R(x-8,y-6,17,6,0xb63b5d) R(x-7,y-6,15,3,hot)
 for s=-1,1,2 do
  local u=x+5*s
  R(u-2,y-2,5,5,white) R(u-1,y+3,3,3,white) R(u,y+6,1,2,white)
 end
 R(x-1,y-2,3,3,white) B(x,y+6,2,3,hot)
end
function pictures.shield(x,y)
 B(x,y,8,10,mint) R(x-7,y-6,15,9,mint)
 B(x,y,6,7,0x27657d) R(x-5,y-4,11,6,0x27657d)
 B(x,y-1,3,5,white)
end
function pictures.crack(x,y)
 B(x,y,10,7,0x684d50)
 L(x-8,y+2,x+1,y-3,gold,2) L(x+1,y-3,x-1,y+2,gold,2) L(x-1,y+2,x+8,y-2,gold,2)
end
function pictures.star(x,y)
 B(x,y-1,4,8,gold) R(x-8,y-3,17,2,gold)
 for i=0,5 do R(x-7+i,y-1+i,15-2*i,1,gold) end
 for s=-1,1,2 do L(x+2*s,y+1,x+5*s,y+6,gold,2) end
 R(x-1,y-4,2,4,white)
end
function pictures.boom(x,y)
 for j=0,7 do
  local a=j*math.pi/4
  L(x+cos(a)*4,y+sin(a)*4,x+cos(a)*9,y+sin(a)*9,hot,2)
 end
 B(x,y,7,6,orange) B(x,y,4,6,gold) O(x,y,3,3,white)
end
function pictures.bolt(x,y)
 L(x+2,y-8,x-6,y,gold,4) R(x-4,y-1,11,4,gold)
 L(x+4,y,x-4,y+8,gold,3) R(x-2,y,6,1,white)
end
function pictures.ice(x,y)
 for s=-1,1,2 do
  L(x-6,y-6*s,x+6,y+6*s,blue,2)
  R(x-3,y+6*s,7,1,mint) R(x+6*s,y-3,1,7,mint)
 end
 R(x-9,y,19,2,white) R(x,y-9,2,19,white)
end
function pictures.foe(x,y)
 O(x,y,8,7,hot) R(x-9,y+4,19,4,hot)
 for s=-1,1,2 do
  R(x+4*s-1,y,3,4,dark) L(x+2*s,y,x+6*s,y-3,dark,2)
 end
 R(x-4,y-5,4,1,white)
end
function pictures.friend(x,y)
 O(x,y+1,8,7,0x89d984) B(x,y-6,3,4,gold)
 R(x-4,y,2,3,dark) R(x+3,y,2,3,dark) R(x-1,y+4,3,1,dark)
end
function pictures.crown(x,y)
 for s=-1,1 do B(x+s*6,y-1,3,s==0 and 8 or 6,gold) end
 R(x-8,y+1,17,6,gold) R(x-8,y+5,17,2,orange) B(x,y+2,2,3,hot)
end
function pictures.sun(x,y)
 pictures.boom(x,y) O(x,y,6,6,gold) O(x-1,y-1,4,4,white)
end
function pictures.moon(x,y)
 O(x,y,8,8,blue) O(x+3,y-3,7,7,dark) spark(x+4,y-4,gold)
end
function pictures.beacon(x,y)
 R(x-6,y+6,13,3,blue) R(x-3,y,7,7,0x6382be)
 B(x,y-2,6,8,gold) B(x,y-2,3,5,white)
end
function pictures.camp(x,y)
 L(x-8,y+7,x,y-7,orange,3) L(x,y-7,x+7,y+7,orange,3)
 for i=0,7 do R(x-i,y-6+i*2,2*i+1,2,gold) end
 for i=0,3 do R(x-i,y+1+i*2,2*i+1,2,dark) end
 R(x-9,y+8,20,2,mint) R(x,y-9,7,3,hot)
end
function pictures.move(x,y)
 R(x-9,y-3,19,7,blue) R(x-3,y-9,7,19,blue)
 for s=-1,1,2 do B(x+6*s,y,2,2,dark) B(x,y+6*s,2,2,dark) end
 O(x,y,2,2,white)
end
function pictures.play(x,y)
 for i=0,6 do R(x-5+i*2,y-7+i,2,15-2*i,mint) end
end
function pictures.pause(x,y)
 R(x-6,y-7,5,15,gold) R(x+2,y-7,5,15,gold)
end
function pictures.sound(x,y)
 R(x-9,y-3,7,7,blue)
 for i=0,4 do R(x-5+i,y-3-i,1,7+i*2,white) end
 L(x+2,y-3,x+4,y,mint,2) L(x+4,y,x+2,y+3,mint,2)
 L(x+5,y-6,x+8,y,mint,2) L(x+8,y,x+5,y+6,mint,2)
end
function pictures.mute(x,y)
 pictures.sound(x,y) R(x+1,y-7,10,15,dark)
 L(x+2,y-4,x+8,y+3,hot,2) L(x+2,y+3,x+8,y-4,hot,2)
end
function pictures.swap(x,y)
 for s=-1,1,2 do
  local v=y-s*4
  R(x-7,v-1,15,3,s==1 and gold or mint)
  for i=0,4 do R(x+(5+i)*s,v-4+i,1,9-2*i,s==1 and gold or mint) end
 end
end
function pictures.retry(x,y)
 O(x,y,8,8,mint) O(x,y,5,5,dark) R(x-9,y-1,10,5,dark)
 for i=0,4 do R(x-10+i,y-4+i,9-2*i,1,mint) end
end
function pictures.save(x,y)
 R(x-8,y-8,17,17,blue) R(x-5,y-8,10,6,dark) R(x+1,y-7,2,4,white)
 R(x-5,y,11,8,white) R(x-3,y+2,7,1,0x557ca0) R(x-3,y+5,5,1,0x557ca0)
end
function pictures.exit(x,y)
 R(x-8,y-8,11,17,white) R(x-6,y-6,8,13,dark) R(x-6,y-6,4,13,orange)
 R(x,y-1,10,3,mint) L(x+5,y-4,x+9,y,mint,2) L(x+5,y+4,x+9,y,mint,2)
end
function pictures.back(x,y)
 L(x-8,y,x-2,y-6,white,2) L(x-8,y,x-2,y+6,white,2)
 R(x-5,y-1,12,3,white) R(x+5,y,3,7,white)
end
function pictures.check(x,y)
 L(x-7,y,x-3,y+4,mint,3) L(x-3,y+4,x+6,y-5,mint,3)
end
function pictures.warning(x,y)
 for i=0,8 do R(x-i,y-9+i*2,i*2+1,2,hot) end
 R(x-1,y-3,3,6,dark) R(x-1,y+4,3,2,dark)
end
A.shrines={
 {icon='boom',name='BLAST',color=0xff9254},
 {icon='bolt',name='FAST',tip='FAST HITS',color=gold},
 {icon='ice',name='ICE',tip='FREEZE',color=0x72dbff},
 {icon='heart',name='HEAL',color=0xa9f093}
}
function A.point(x,y,t,c)
 y=y+sin(t*.14)*2
 for i=0,6 do R(x-6+i,y+i,13-i*2,2,dark) end
 for i=0,4 do R(x-4+i,y+1+i,9-i*2,1,c) end
end
function A.gate(g)
 local h=g.map.hue local x,y=g.gate.x,g.gate.y
 O(x,y,23,7,h[2])
 O(x,y-16,20,20,dark) R(x-20,y-16,41,17,dark)
 O(x,y-16,18,18,h[5]) R(x-18,y-16,37,17,h[5])
 O(x,y-13,13,16,dark) R(x-13,y-13,27,15,dark)
 for s=-1,1,2 do
  R(x+s*16-1,y-17,3,17,h[3])
  for j=0,2 do R(x+s*17-3,y-j*8,7,2,h[2]) end
  B(x+s*17,y-18,5,3,h[5])
 end
 B(x,y-33,6,6,dark) B(x,y-33,4,4,g.open and mint or gold)
 if g.open then
  O(x,y-12,11,14,0x239ca0) R(x-11,y-13,23,14,0x239ca0)
  O(x,y-9,9,12,mint) R(x-9,y-9,19,10,mint)
  for i=1,3 do R(x-13-i*2,y+2*i,24+4*i,2,h[5]) end
  local v=y-7+2*sin(g.time*.12)
  L(x-5,v,x,v-5,dark,2) L(x,v-5,x+5,v,dark,2)
  L(x-6,v+22,x,v+16,dark,4) L(x,v+16,x+6,v+22,dark,4)
  L(x-5,v+22,x+1,v+16,mint,2) L(x+1,v+16,x+7,v+22,mint,2)
 elseif g.room==0 then
  for i=-1,1 do
   L(x-13,y+i*7-9,x+9,y+i*7-15,0x377566,4)
   L(x-12,y+i*7-9,x+9,y+i*7-15,0x94d681,2)
   B(x-7+i*2,y+i*7-12,4,2,0xc0e976)
  end
  A.icon('blade',x,y-12)
 else
  for i=-2,2 do R(x+i*5-1,y-18,3,19,h[3]) end
  R(x-12,y-11,25,4,h[5])
  A.icon('lock',x,y-11)
 end
end
function A.chest(x,y,t)
 O(x,y,15,5,0x282744)
 R(x-13,y-16,27,17,dark) R(x-11,y-19,23,18,dark)
 R(x-11,y-14,23,13,0xaf4b34) R(x-10,y-17,21,6,0xe27536)
 for i=-1,1,2 do R(x+8*i-1,y-16,3,15,gold) end
 R(x-10,y-16,21,2,0xffed96)
 R(x-11,y-10,23,2,dark) R(x-3,y-11,7,7,gold) R(x-1,y-10,3,3,dark)
 A.point(x,y-32,t,gold) spark(x+9,y-17,white)
end
function A.hero(p,t,walk)
 local x,y=p.x,p.y
 local f=p.dx>=0 and 1 or -1
 local step=walk and sin(t*.34)*2 or 0
 R(x-6,y-8+step,5,9,dark) R(x+2,y-8-step,5,9,dark)
 R(x-5,y-3+step,4,2,0xe47a44) R(x+3,y-3-step,4,2,0xe47a44)
 O(x,y-8,8,7,dark) O(x,y-9,6,5,0x3e97ad)
 L(x-4*f,y-10,x-14*f,y-8+sin(t*.2)*2,0xf5544c,4)
 O(x,y-11,8,3,0xff8a50)
 y=y+floor(sin(t*.12)+.5-abs(step*.55))
 O(x,y-20,11,10,dark) O(x,y-20,10,9,0xf3ae3c)
 O(x-1,y-22,9,7,gold) O(x-3,y-25,5,2,white)
 O(x+2*f,y-18,8,6,0xc96b35) O(x+2*f,y-18,7,5,dark)
 R(x+2*f-4,y-20,2,(t+96)%207<5 and 1 or 4,white) R(x+2*f+2,y-20,2,(t+96)%207<5 and 1 or 4,white)
 L(x-4*f,y-28,x-7*f,y-32,0x659947,2) B(x-9*f,y-32,4,2,0xa7ee71)
end
function A.weapon(k,x,y,t,f)
 f=f or 1
 if k==1 then
  L(x,y,x+8*f,y-15,dark,5) L(x+1,y,x+1+8*f,y-15,white,3)
  L(x+2,y,x+2+8*f,y-15,0xa9dcef)
  L(x-3*f,y-5,x+6*f,y+1,dark,4) L(x-3*f+1,y-5,x+6*f,y+1,gold,2)
 elseif k==2 then
  O(x,y,7,7,dark) O(x,y,6,6,mint) O(x,y,4,4,0x227795)
  O(x+2*cos(t),y+2*sin(t),4,4,dark) O(x-4*cos(t),y-4*sin(t),1,1,white)
 elseif k==3 then
  R(x-2,y-12,5,15,dark) R(x-1,y-12,3,15,0xd66e39)
  for i=-2,0 do L(x-2,y+i*3,x+3,y+i*3-2,gold) end
  R(x-8,y-18,17,11,dark) R(x-7,y-17,15,8,0x768ca6)
  R(x-7,y-17,15,2,white) B(x,y-13,4,4,gold)
 else
  L(x,y+2,x+f*3,y-11,dark,4) L(x+1,y+2,x+1+f*3,y-11,gold,2)
  B(x+f*3,y-13,6,8,dark) B(x+f*3,y-13,4,6,0xcf83ff) B(x+f*3,y-14,2,3,white)
 end
end
return A
