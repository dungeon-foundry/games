local D=require'ink'
local A=require'art'
local actors=require'actors'
local routes=require'routes'
local R,O,L,T,B=D.rect,D.oval,D.line,D.text,D.diamond
local sin,cos,floor=math.sin,math.cos,math.floor
local dark,white,gold,mint,hot=0x141627,0xfff4d2,0xffcf5a,0x68f7dc,0xff655c
local muted=0xabb7d1
local weapons={'SUN BLADE','MOON DISC','SPRING HAMMER','SPARK WAND'}
local effect={'WIDE CUT','HIT BOTH WAYS','JUMP + SLAM','ZAP 3 FOES'}
local charms={
 {icon='heart',name='OAK HEART',power='+2 HEARTS'},
 {icon='boot',name='SWIFT BOOTS',power='DASH SOONER'},
 {icon='glove',name='QUICK GLOVE',power='HIT FASTER'},
 {icon='fang',name='WILD FANG',power='+2 IF HP < 5'}
}
local function panel(x,y,w,h,c)
 R(x+2,y+2,w,h,0x0b1021) R(x,y,w,h,c or 0x63759a)
 R(x+1,y+1,w-2,h-2,dark)
 for i=0,1 do for j=0,1 do R(x+2+i*(w-6),y+2+j*(h-6),2,2,c or muted) end end
end
local I=A.icon
local function row(x,y,w,id,label,selected)
 if selected then
  R(x,y-11,w,23,gold) R(x+1,y-10,w-2,21,0x423149)
  A.point(x+w-13,y-3,0,gold)
 end
 I(id,x+15,y)
 T(label,x+31,y-3,selected and gold or white,1,true)
end
-- LÖVE 'a' is the south face button, printed B on the RG40XX H.
-- Swapping actions moves both the label and the dot in the diagram.
local function face(g,x,y,second)
 if not g.portable then
  R(x-7,y-7,15,15,muted) R(x-6,y-6,13,12,white)
  T(second and 'X' or 'Z',x,y-4,dark)
  return
 end
 local east=g.swap==1
 if second then east=not east end
 O(x,y-6,2,2,muted) O(x-6,y,2,2,muted)
 O(x+6,y,2,2,muted) O(x,y+6,2,2,muted)
 local u,v=x+(east and 6 or 0),y+(east and 0 or 5)
 O(u,v,7,7,dark) O(u,v,6,6,east and mint or gold)
 local k=east and 'A' or 'B'
 T(webLetter and webFace(k) or k,u,v-3,dark)
end
local function action(g,x,y,id,label,second)
 face(g,x,y,second)
 I(id,x+27,y+1)
 T(label,x+41,y-2,white,1,true)
end
local function directions(x,y,vertical)
 I('move',x,y)
 for s=-1,1,2 do
  for i=0,4 do
   if vertical then R(x-4+i,y+s*(12+i),9-2*i,1,mint)
   else R(x+s*(13+i),y-4+i,1,9-2*i,mint) end
  end
 end
end
local function nav(g,y)
 directions(63,y,true) T('PICK',91,y-3,mint,1,true)
 action(g,138,y,'check','OK')
 action(g,220,y,'back','BACK',true)
end
local function diagram(g,x,y)
 if g.portable then
  local function key(u,v,k,c)
   O(u,v,8,8,c) T(webLetter and webFace(k) or k,u,v-3,dark)
  end
  key(x,y-17,'X',muted) key(x-18,y,'Y',muted)
  key(x+18,y,'A',mint) key(x,y+17,'B',gold)
 elseif webLetter then
  T('ARROWS / WASD',x,y-19,muted)
  T('Z HIT',x,y-3,gold)
  T('X DASH',x,y+12,mint)
 else
  T('ARROWS / WASD',x,y-19,muted)
  T(g.swap==1 and 'PAD B HIT' or 'PAD A HIT',x,y-3,gold)
  T(g.swap==1 and 'PAD A DASH' or 'PAD B DASH',x,y+12,mint)
 end
 action(g,x-36,y+40,'blade','HIT')
 action(g,x-36,y+65,'dash','DASH',true)
end
local prompts={
 restart={'TRY AGAIN?','FULL HEARTS / LOSE THE NO-HIT STAR','retry','RETRY','star'},
 camp={'GO TO CAMP?','LOSE THIS ROOM SAVE','camp','GO TO CAMP','save'},
 exit={'SAVE FAILED','LOSE NEW PROGRESS','exit','QUIT WITHOUT SAVE','save'}
}
local function confirm(g)
 local p=prompts[g.confirm]
 panel(26,25,268,190,gold)
 I('warning',55,47) T(p[1],162,40,hot,2)
 I(p[3],129,75) I(p[5],185,75)
 L(177,67,192,82,hot,3) L(144,75,165,75,muted,2)
 L(161,71,165,75,muted,2) L(161,79,165,75,muted,2)
 T(p[2],160,92,white)
 row(64,120,192,'back','CANCEL',not g.accept)
 row(64,146,192,p[3],p[4],g.accept)
 nav(g,185)
end
local function pause(g)
 if g.confirm then confirm(g) return end
 panel(18,6,284,228,gold)
 I('pause',112,22) T('PAUSE',169,15,gold,2)
 local function option(i,id,label)
  row(28,48+(i-1)*23,143,id,label,g.pause==i)
 end
 option(1,'play','PLAY')
 option(2,g.mute and 'mute' or 'sound',g.mute and 'SOUND OFF' or 'SOUND ON')
 option(3,'swap',webLetter and 'SWAP PAD BUTTONS' or 'SWAP A/B')
 option(4,'retry','RETRY ROOM')
 option(5,'camp','CAMP')
 option(6,'save','SAVE + EXIT')
 I('exit',134,163)
 R(177,36,1,138,0x485575)
 diagram(g,236,68)
 I('play',200,160) T(g.portable and 'START' or 'ENTER',218,157,mint,1,true)
 R(30,178,260,1,0x485575)
 nav(g,195)
 if g.failed then
  I('warning',59,220)
  T(g.readOnly and 'SAVE LOCKED / REOPEN GAME' or 'SAVE FAILED / TRY AGAIN',171,216,hot)
 else T('LOAD AT THE START OF THE ROOM',160,216,muted) end
end
local function weaponCard(g,w,x,selected)
 panel(x-59,68,118,104,selected and gold or 0x4c597a)
 if selected then I('check',x+43,82) end
 local t=g.time*.09
 if w==1 then
  for i=0,12 do
   local a=.1+i*.17
   O(x+cos(a)*21,92+sin(a)*14,2,2,i<5 and white or mint)
  end
  A.weapon(w,x-7,103,0)
 elseif w==2 then
  I('swap',x,109)
  A.weapon(w,x+sin(t)*19,87,t)
 elseif w==3 then
  I('boom',x,108) A.weapon(w,x,99+sin(t)*5,0)
 else
  A.weapon(w,x-24,107,0)
  L(x-20,94,x+24,94,0xaf74ff,3)
  for i=0,2 do A.spark(x-9+i*16,94+sin(t+i)*3,white) end
 end
 T(weapons[w],x,128,selected and gold or white)
 T(effect[w],x,149,mint)
end
local function heart(x,y,c)
 O(x-2,y-1,2,2,c) O(x+2,y-1,2,2,c) B(x,y+1,4,4,c)
 R(x-3,y-2,2,1,c==hot and white or muted)
end
local function power(i,x,y)
 if i==1 then
  heart(x-6,y,hot) heart(x+6,y,hot)
 elseif i==2 then I('dash',x,y)
 elseif i==3 then
  I('blade',x+3,y)
  for j=0,2 do R(x-14+j*2,y+2-j*4,7,1,mint) end
 else
  for u=x-14,x-4,10 do heart(u,y-5,hot) heart(u,y+4,hot) end
  I('blade',x+11,y)
 end
end
local function gear(g)
 local charm=g.mode=='charm'
 panel(26,32,268,174,gold)
 T(charm and 'PICK A CHARM' or 'PICK A WEAPON',160,43,gold,2)
 if charm then
  for i,item in ipairs(charms) do
   local y=77+(i-1)*26
   row(39,y,242,item.icon,item.name,i==g.choice)
   T(item.power,142,y-3,mint,1,true)
   power(i,239,y)
  end
 else
  for i,w in ipairs(g.offers) do weaponCard(g,w,96+(i-1)*128,i==g.choice) end
 end
 directions(89,185,charm) T('PICK',114,182,white,1,true)
 action(g,167,184,'check','USE')
end
local function count(n)
 local c=0 while n>0 do c=c+n%2 n=floor(n/2) end return c
end
local flames={0xb54244,0xff6937,gold,gold,white}
local camper={x=148,y=112,dx=1}
local function camp(g)
 A.scene(g)
 local t=g.time
 local m=routes[(g.pick-1)%#routes+1]
 local rescue=g.mode=='rescue'
 local dawn=rescue and g.route==24
 T(dawn and 'DAWN AT STAR HARBOR' or g.clears>=12 and 'THE BEACON TRAIL' or 'TINY DUNGEON',160,6,gold,2)
 for i=1,math.min(12,g.clears) do
  local h=routes[i].hue
  local x,y=160+cos(i*math.pi/6)*102,107+sin(i*math.pi/6)*35
  O(x,y,13,5,dark)
  if i%3==0 then
   R(x-10,y-16,21,17,dark) R(x-8,y-15,17,14,h[3])
   B(x,y-17,15,9,dark) B(x,y-18,13,7,h[6]) R(x-4,y-8,8,7,gold)
  else
   for j=0,2 do B(x-8+j*6,y-3-j*3,4,5,h[6]) end
  end
  x=x+9 y=y+6+sin(t*.08+i)*2
  O(x,y-7,8,8,dark) O(x,y-7,7,7,h[6])
  B(x,y-15,3,4,h[7]) R(x-4,y-8,2,3,dark) R(x+2,y-8,2,3,dark)
 end
 A.hero(camper,t)
 if dawn then
  for i=1,16 do
   local a=i*math.pi/8+t*.012
   L(180+cos(a)*16,105+sin(a)*16,180+cos(a)*21,105+sin(a)*21,gold,2)
  end
  O(180,105,14,14,gold) O(180,105,10,10,white)
 else
  for j=1,5 do B(174+sin(t*.12+j)*5,109-j*4,8-j,12-j,flames[j]) end
 end
 panel(15,150,290,86,0x8c9bbb)
 if rescue then
  local title=dawn and 'THE SUN IS BACK!' or g.night and 'BEACON LIT!' or g.map.friend:upper()..' SAVED!'
  I(dawn and 'sun' or g.night and 'beacon' or 'friend',42,168)
  T(title,166,161,gold,2)
  if g.clean==1 then I('star',281,168) end
  local goal=g.clean==1 and 'NO HITS!' or 'FRIEND SAFE!'
  if dawn then goal='ALL FRIENDS HOME / ALL LIGHTS ON'
  elseif g.route==12 then goal='NIGHT! LIGHT THE 12 BEACONS'
  elseif g.night then goal=(g.clears-12)..' OF 12 LIT / BRING BACK THE SUN' end
  T(goal,160,187,white)
  action(g,128,215,'camp','CAMP')
 else
  local night=g.pick>12
  I(night and 'moon' or 'sun',41,167)
  T(night and g.pick-12 or g.pick,61,164,white)
  T((night and m.night or m.name):upper(),175,160,gold,2)
  local mask=2^(g.pick-1)
  local found,perfect=bit.band(g.secrets,mask)>0,bit.band(g.stars,mask)>0
  I('shield',34,192) T(found and 'FOUND' or 'HIDDEN',48,189,white,1,true)
  I('star',116,192) T(perfect and 'NO HITS!' or 'NO HITS?',129,189,white,1,true)
  if found then I('check',92,192) end
  if perfect then I('check',185,192) end
  A.weapon(m.weapon,202,m.weapon==2 and 193 or 200,t*.1)
  T(weapons[m.weapon],254,189,mint)
  directions(78,217,false) T('PICK',101,214,white,1,true)
  action(g,181,216,'play','GO')
 end
 R(34,24,252,22,dark)
 I('friend',47,35) I('shield',132,35) I('star',218,35)
 T(math.min(12,g.clears)..' / 12',85,32,white)
 T(count(g.secrets)..' / 24',170,32,white)
 T(count(g.stars)..' / 24',256,32,white)
 if g.clears>=12 then
  R(60,47,198,16,dark)
  I('beacon',71,55)
  for i=1,12 do
   local x=75+i*14
   B(x,55,5,6,0x35314d) B(x,55,4,5,i+12<=g.clears and gold or 0x555078)
   if i+12<=g.clears then A.spark(x,55,white) end
  end
 end
end

local function tutorial(g)
 panel(24,111,272,91,gold)
 T('CUT THE VINES',160,122,gold,2)
 directions(68,160,false)
 directions(68,160,true)
 face(g,143,158) I('vines',173,159)
 for i=-2,2 do R(250,158+i*4,24,2,0xa5344b) end
 face(g,232,158,true) I('dash',261,159)
 T('MOVE',68,182,mint)
 T('HOLD TO CUT',159,182,white)
 T('DASH PAST RED',246,182,white)
end
local sealActions={p='move',t='star',d='blade',r='dash'}
local sealTips={r='DASH ON >>',t='CATCH STARS',d='HIT ON +'}
local messages={
 backup={'save','BACKUP SAVE','ROOM START'},
 badSave={'warning','BAD SAVE','NEW GAME'},
 resume={'save','BACK AGAIN','ROOM START'},
 dodge={'dash','GOOD DODGE!','DASH AGAIN'},
 block={'shield','BLOCKED!','SHIELD USED'},
 blast={'boom','BOOM!','BLAST FOES'},
 haste={'bolt','FAST HITS','HOLD TO HIT'},
 freeze={'ice','FROZEN','HIT NOW'},
 full={'heart','HEAL USED','HEARTS FULL'},
 healOne={'heart','HEALED!','+1 HEART'},
 heal={'heart','HEALED!','+2 HEARTS'},
 ward={'ice','SHIELD DOWN','HIT NOW'},
 early={'bolt','FAST HITS','SEALS DONE'},
 shield={'shield','SHIELD!','BLOCK ONE HIT'},
 retry={'retry','TRY AGAIN','STRONGER NOW'}
}
local function goal(g)
 if g.open then return 'door','DOOR OPEN','WALK IN' end
 if g.key then return 'key','GET THE KEY','WALK ON GOLD' end
 if g.boss and g.boss.hp<=0 then return 'foe','HIT FOES',#g.foes..' TO GO' end
 local ward=g.boss and g.boss.ward
 if g.show>0 and not ward and not g.heldKey then
  return unpack(messages[g.note])
 end
 if g.room==0 then return 'vines','CUT VINES','HOLD TO HIT' end
 if g.chest then return 'chest','OPEN CHEST','WALK TO IT' end
 if #g.pads>0 then
  local action=g.task=='p' and 'STEP ON '..g.pads[1].num or sealTips[g.task]
  local left=#g.pads..' TO GO'
  return sealActions[g.task],action,ward and 'BREAK SHIELD' or left
 end
 if g.secret and g.age%300<90 then return 'crack','DASH ON GOLD','GET SHIELD' end
 if #g.shrines>0 and g.age%360<100 then
  local shrine=A.shrines[g.shrines[1].kind]
  if #g.shrines==2 then return 'dash','DASH ON ONE','PICK A POWER' end
  return shrine.icon,'DASH TO USE',shrine.tip or shrine.name
 end
 if g.slow>0 then return 'ice','FROZEN','HIT NOW' end
 if g.haste>0 then return 'bolt','FAST HITS','HOLD TO HIT' end
 if g.boss then return 'crown','BOSS','DODGE RED' end
 return 'foe','HIT FOES','WAVE '..g.wave..' / '..#g.packs
end
local function footer(g)
 R(0,211,320,29,dark) R(0,211,320,1,g.map.hue[5])
 if g.mode~='play' then
  I(g.mode=='charm' and 'camp' or 'door',97,225)
  T(g.mode=='charm' and 'KEEP UNTIL CAMP' or 'KEEP FOR 5 ROOMS',169,222,white)
  return
 end
 local icon,title,tip=goal(g)
 I(icon,15,225)
 T(title,30,216,gold,1,true) T(tip,30,228,white,1,true)
 if g.heldKey and not g.open then I('lock',116,225) end
 R(136,216,1,20,0x485575)
 action(g,150,224,'blade','HIT')
 action(g,221,224,'dash','DASH',true)
 I('pause',301,221) T(g.portable and 'START' or 'ENTER',301,230,muted)
end
local function keyHUD(g)
 local key=g.heldKey
 if not key then return end
 local t=math.min(1,(g.time-key.taken)/24)
 I('key',key.x+(223-key.x)*t,key.y-10+(21-key.y)*t)
 if t==1 then I('check',239,11) end
end
local function hud(g)
 R(0,0,320,22,dark) R(0,21,320,1,g.map.hue[5])
 for i=1,g.charm==1 and 9 or 7 do
  local x=11*i
  heart(x,9,i<=g.hp and hot or 0x41415c)
 end
 R(7,17,80,2,0x494768) R(7,17,math.ceil(80*(1-g.ready/(g.charm==2 and 26 or 44))),2,mint)
 T(g.room==0 and 'TINY DUNGEON' or (g.night and g.map.night or g.map.name):upper(),165,g.night and 2 or 7,gold)
 if g.night then T('BEACON '..(g.route-12)..' / 12',165,12,mint) end
 if g.room>0 then
  for i=1,5 do B(245+i*10,10,4,4,i==g.room and gold or i<g.room and mint or 0x59607c) end
 end
 if g.gift==1 then I('shield',113,11) end
 if g.mute or g.silent then I('mute',309,11) end
 if g.room>0 and g.room<5 and g.charm>0 and (g.p.x>116 or g.p.y>80) then
  local item=charms[g.charm]
  R(3,23,98,20,dark) I(item.icon,14,33)
  if g.charm==4 and g.hp<=4 then
   T('HIT +2',51,30,mint) I('blade',85,33)
  else T(item.name,63,30,mint) end
 end
 if g.room==5 and g.boss and g.boss.hp>0 then
  local e=g.boss
  R(63,22,194,12,dark) R(65,30,190,3,0x542a45)
  R(65,30,math.ceil(190*e.hp/e.max),3,hot)
  I(e.ward and 'shield' or 'crown',53,32)
  T(e.ward and 'BREAK THE SEALS' or g.route==24 and 'ECLIPSE MOTH' or g.map.lord:upper(),160,22,e.ward and mint or white)
 end
 if g.room==0 and not g.open and g.p.y<105 then tutorial(g) end
 keyHUD(g)
 footer(g)
end
return function(g)
 if g.pause then A.scene(g) pause(g) return end
 if g.mode=='home' or g.mode=='rescue' then camp(g)
 else
  actors(g)
  hud(g)
  if g.mode~='play' then gear(g) end
 end
 if g.failed then
  if g.room==6 then R(0,0,320,21,dark) else R(105,0,108,21,dark) end
  I('warning',117,10) T(g.readOnly and 'SAVE LOCKED' or 'SAVE FAILED',168,6,hot)
 end
end
