local D=require'ink'
local A=require'art'
local actors=require'actors'
local routes=require'routes'
local R,O,L,T,B=D.rect,D.oval,D.line,D.text,D.diamond
local sin,cos,floor=math.sin,math.cos,math.floor
local dark,white,gold,mint,hot=0x141627,0xfff4d2,0xffcf5a,0x68f7dc,0xff655c
local muted=0xabb7d1
local weapons={'SUN BLADE','MOON DISC','SPRING HAMMER','SPARK WAND'}
local effect={'WIDE FAST CUT','HITS ON RETURN','LEAP AND SLAM','CHAINS TO THREE'}
local charms={'OAK HEART','SWIFT BOOTS','QUICK GLOVE','WILD FANG'}
local powers={'+2 MAX HEARTS','DASH MORE OFTEN','ATTACK FASTER','LOW HEARTS / +2 HIT'}
local function plural(n,name) return n..' '..name..(n==1 and '' or 'S') end
local function panel(x,y,w,h,c)
 R(x+2,y+2,w,h,0x0b1021) R(x,y,w,h,c or 0x63759a)
 R(x+1,y+1,w-2,h-2,dark)
 for i=0,1 do for j=0,1 do R(x+2+i*(w-6),y+2+j*(h-6),2,2,c or muted) end end
end
local function row(x,y,w,label,selected)
 if selected then R(x,y,w,14,gold) end
 T(label,x+w/2,y+4,selected and dark or white)
 if selected then T('>',x+7,y+4,dark) end
end
local function selectKey(g)
 if g.portable then return g.swap==1 and 'RIGHT' or 'BOTTOM' end
 return g.swap==1 and 'Z/PAD B' or 'Z/PAD A'
end
local function controls(g)
 if g.portable then return 'HOLD '..selectKey(g)..' ATTACK  '..(g.swap==1 and 'BOTTOM' or 'RIGHT')..' DASH' end
 return 'HOLD '..selectKey(g)..' ATTACK  X/PAD '..(g.swap==1 and 'A' or 'B')..' DASH'
end
local prompts={
 restart={'RESTART ROOM?','FULL HEALTH / LOSE FLAWLESS THIS RUN','RESTART ROOM'},
 camp={'LEAVE FOR CAMP?','THIS ROOM CHECKPOINT WILL BE LOST','LEAVE FOR CAMP'},
 exit={'SAVE FAILED','UNSAVED PROGRESS WILL BE LOST','EXIT WITHOUT SAVING'}
}
local function pause(g)
 if g.confirm then
  local prompt=prompts[g.confirm]
  panel(28,54,264,135,gold)
  T(prompt[1],160,66,hot,2)
  T(prompt[2],160,93,white)
  row(64,112,192,'CANCEL',not g.accept)
  row(64,130,192,prompt[3],g.accept)
  T('UP DOWN    '..selectKey(g)..' SELECT',160,163,mint)
  return
 end
 panel(38,13,244,215,gold)
 T('PAUSED',160,24,gold,2)
 local attack=g.portable and selectKey(g) or (g.swap==1 and 'PAD B' or 'PAD A')
 local choices={'CONTINUE',g.mute and 'SOUND OFF' or 'SOUND ON',attack..' ATTACK','RESTART ROOM','RETURN TO CAMP','SAVE AND EXIT'}
 for i,k in ipairs(choices) do row(74,28+i*16,172,k,g.pause==i) end
 T('ARROWS / WASD / D-PAD    MOVE',160,147,mint)
 T(controls(g),160,160,white)
 T('ENTER / START    PAUSE OR RESUME',160,173,white)
 T('UP DOWN    '..selectKey(g)..' SELECT',160,192,gold)
 T(g.readOnly and 'FIX SAVE ACCESS AND REOPEN THE GAME' or g.failed and 'SAVE FAILED / CHECK FOLDER' or 'RESUME FROM START OF ROOM',160,209,g.failed and hot or muted)
end
local function gear(g)
 local charm=g.mode=='charm'
 panel(27,46,266,145,gold)
 T(charm and 'PICK A CHARM' or 'PICK A WEAPON',160,60,gold,2)
 if charm then
  for i,name in ipairs(charms) do row(42,69+i*16,236,name..'  /  '..powers[i],i==g.choice) end
  T('LASTS UNTIL CAMP',160,155,mint)
 else
  for i,w in ipairs(g.offers) do
   local x=101+(i-1)*118
   local active=g.choice==i
   panel(x-56,86,112,72,active and gold or 0x4c597a)
   A.weapon(w,x-2,115,g.time*.1)
   T(weapons[w],x,128,active and gold or muted)
   T(effect[w],x,142,white)
  end
 end
 T('< >   CHOOSE     '..selectKey(g)..'   EQUIP',160,173,mint)
end
local function count(n)
 local c=0 while n>0 do c=c+n%2 n=floor(n/2) end return c
end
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
 A.hero({x=148,y=112,dx=1},t)
 if dawn then
  for i=1,16 do
   local a=i*math.pi/8+t*.012
   L(180+cos(a)*16,105+sin(a)*16,180+cos(a)*21,105+sin(a)*21,gold,2)
  end
  O(180,105,14,14,gold) O(180,105,10,10,white)
 else
  for j=1,5 do B(174+sin(t*.12+j)*5,109-j*4,8-j,12-j,({0xb54244,0xff6937,gold,gold,white})[j]) end
 end
 panel(26,151,268,84,0x8c9bbb)
 if rescue then
  local title=dawn and 'THE SUN RETURNS!' or g.night and 'BEACON '..(g.route-12)..' LIT!' or g.map.friend:upper()..' SAVED!'
  T(title,160,161,gold,2)
  local goal=g.clean==1 and 'FLAWLESS!' or 'THE FIRE GROWS BRIGHTER'
  if dawn then goal='12 FRIENDS HOME / ALL 12 BEACONS LIT'
  elseif g.route==12 then goal='NIGHT FALLS! LIGHT 12 BEACONS FOR DAWN'
  elseif g.night then goal=(g.clears-12)..' OF 12 LIT / BRING BACK THE SUN' end
  T(goal,160,188,white)
  T(selectKey(g)..'   BACK TO CAMP',160,215,mint)
 else
  T(g.pick>12 and 'NIGHT '..(g.pick-12)..'   /   '..(g.clears-12)..' OF 12 BEACONS LIT' or 'DAY '..g.pick..'   /   '..math.min(g.clears,12)..' OF 12 FRIENDS HOME',160,160,muted)
  T('< '..(g.pick>12 and m.night or m.name):upper()..' >',160,175,gold,2)
  local mask=2^(g.pick-1)
  T((bit.band(g.secrets,mask)>0 and 'FOUND' or 'HIDDEN')..'   /   '..(bit.band(g.stars,mask)>0 and 'FLAWLESS' or 'NO HIT?')..'   /   '..weapons[m.weapon],160,196,white)
  T('LEFT RIGHT   '..selectKey(g)..'   SET OUT',160,216,mint)
 end
 if g.clears>=12 then
  R(70,38,181,14,dark)
  for i=1,12 do
   local x=69+i*14
   B(x,45,5,6,0x35314d) B(x,45,4,5,i+12<=g.clears and gold or 0x555078)
   if i+12<=g.clears then A.spark(x,45,white) end
  end
 end
 R(47,25,226,14,dark)
 T(plural(math.min(12,g.clears),'FRIEND')..'   '..plural(count(g.secrets),'SECRET')..'   '..plural(count(g.stars),'STAR'),160,29,white)
end
local function hud(g)
 R(0,0,320,22,dark) R(0,21,320,1,g.map.hue[5])
 for i=1,g.charm==1 and 9 or 7 do
  local x=11*i
  local c=i<=g.hp and hot or 0x41415c
  O(x-2,8,2,2,c) O(x+2,8,2,2,c) B(x,10,4,4,c) R(x-3,7,2,1,i<=g.hp and white or muted)
 end
 R(7,17,80,2,0x494768) R(7,17,math.ceil(80*(1-g.ready/(g.charm==2 and 26 or 44))),2,mint)
 T(g.room==0 and 'TINY DUNGEON' or (g.night and g.map.night or g.map.name):upper(),165,g.night and 2 or 7,gold)
 if g.night then T('BEACON '..(g.route-12)..' / 12',165,12,mint) end
 if g.room>0 then
  for i=1,5 do B(246+i*11,10,4,4,i==g.room and gold or i<g.room and mint or 0x59607c) end
 end
 if g.mute or g.silent then T('M',312,7,muted) end
 if g.room>0 and g.room<5 and g.charm>0 then
  R(4,24,80,11,dark) T(charms[g.charm],44,26,mint)
 end
 if g.room==5 and g.boss and g.boss.hp>0 then
  local e=g.boss
  R(63,22,194,12,dark) R(65,30,190,3,0x542a45)
  R(65,30,math.ceil(190*e.hp/e.max),3,hot)
  T(e.ward and 'WARD / BREAK THE SEALS' or g.route==24 and 'ECLIPSE MOTH' or g.map.lord:upper(),160,22,e.ward and mint or white)
 end
 if g.room==0 and not g.open and g.p.y<105 then
  panel(42,112,236,78,gold)
  T('CUT THE VINES',160,123,gold,2)
  T('HOLD '..selectKey(g)..' TO AUTO ATTACK',160,147,white)
  T('ARROWS / WASD / D-PAD TO MOVE',160,162,mint)
  T('DASH THROUGH RED TO AVOID HITS',160,176,white)
 end
 local tip
 if g.open then tip='GATE OPEN   /   WALK THROUGH'
 elseif g.room==0 then tip='CUT THE VINES AT THE TOP RIGHT'
 elseif g.chest then tip='WALK TO THE GOLD CHEST'
 elseif #g.pads>0 then
  tip=({p='STEP IN ORDER',r='DASH OVER >>',t='CATCH STARS',d='ATTACK ON +'})[g.task]..' / '..#g.pads..' LEFT'
  if #g.foes>0 then tip=tip..(g.boss and ' / BREAK WARD' or ' / FINISH NOW FOR RUSH') end
 elseif g.key then tip=g.secret and 'DASH ON GOLD CRACK OR TAKE KEY' or 'TAKE THE GOLD KEY'
 elseif g.room==5 then tip='DODGE THE STRIPES / FIND A GAP'
 else tip=weapons[g.weapon]..'   /   WAVE '..g.wave..' OF '..#g.packs end
 if g.boss and g.boss.ward then tip=tip..' FOR ICE'
 elseif g.show>0 then tip=g.note
 elseif #g.shrines==2 and #g.foes>0 and g.age%360<100 then
  tip=g.room==5 and 'DASH ON ONE SHRINE / SAVE IT FOR THE WARD?' or 'DASH ON ONE SHRINE / PURPLE LANES FLARE'
 elseif #g.shrines==1 and #g.foes>0 and #g.pads==0 and g.age%410<145 then
  tip='DASH ON '..({'BOOM TO BLAST','RUSH FOR SPEED','ICE TO FREEZE','HEAL FOR HEARTS'})[g.shrines[1].kind]
 elseif g.route==1 and g.room==1 and #g.foes>0 then tip='DASH THROUGH A HIT TO DASH AGAIN'
 elseif #g.foes>0 and #g.pads==0 then
  if g.slow>0 then tip='FROZEN   /   GO GET THEM'
  elseif g.haste>0 then tip='RUSH   /   FASTER ATTACKS' end
 end
 if g.mode=='weapon' then tip='EQUIP FOR THESE FIVE ROOMS'
 elseif g.mode=='charm' then tip=weapons[g.weapon]..'   /   '..effect[g.weapon] end
 R(0,211,320,29,dark) R(0,211,320,1,g.map.hue[5])
 T(tip,160,215,gold)
 T(controls(g)..'  ENTER/START PAUSE',160,228,white)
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
  if g.room==6 then R(0,0,320,21,dark) else R(105,0,146,21,dark) end
  T(g.readOnly and 'READ ERROR / NO SAVING' or 'SAVE FAILED',178,6,hot)
 end
end
