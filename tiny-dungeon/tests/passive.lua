-- Independent fresh room starts. The campaign driver uses only SDL input.
package.path='game/?.lua'
local game=require'game'
local save=require'save'
local routes=require'routes'
local still,attack={},{a=true}
local function roomStart(route,room)
 local map=routes[(route-1)%#routes+1]
 save.read=function()
  return {route=route,room=room,clears=route-1,weapon=map.weapon,charm=room>2 and 3 or 0}
 end
 local g=game.new(function() end)
 if g.chest then
  while g.chest do game.tick(g,{r=true,u=true},still) end
  game.tick(g,still,attack)
 end
 return g
end
for first=1,13,12 do
 local keys,losses=0,0
 for route=first,first+11 do
  for room=1,5 do
   local g=roomStart(route,room)
   for _=1,3600 do
    game.tick(g,attack,still)
    if g.help>0 then losses=losses+1 break end
    if g.key or g.heldKey then
     keys=keys+1
     assert(g.open==(g.heldKey~=nil))
     break
    end
   end
  end
 end
 print(first==1 and 'DAY' or 'NIGHT','hold only / 60 rooms','keys dropped',keys,'lost',losses,'unresolved',60-keys-losses)
 assert(losses>0 and keys>0)
end

-- Check the cue at the highest walkable point, below both kinds of HUD.
for _,room in ipairs{4,5} do
 local g=roomStart(24,room)
 g.p.x=160 g.p.y=53
 g.haz={{x=160,y=53,hole=0,r=20,t=10,delay=45}}
 game.draw(g)
 local pixels=require'ink'.pixels
 assert(pixels[41*320+178]==0xfff4d2 and pixels[44*320+181]==0xff655c)
end
print('PASS north wall warning with charm and boss HUD')

-- Probe the floor ring and the raised gold head on a real, stationary drop.
for _,offset in ipairs{{0,0},{15.9,0},{0,-20}} do
 local g=roomStart(1,2)
 for _=1,2400 do
  game.tick(g,attack,still)
  if g.key then break end
 end
 local key=assert(g.key)
 while g.freeze>0 do game.tick(g,still,still) end
 local function stand(dx,dy)
  g.p.x,g.p.y=key.x+dx,key.y+dy
  game.tick(g,still,still)
 end
 stand(16,0) stand(0,-24.1)
 assert(g.key==key and not g.heldKey and not g.open)
 local pixels=require'ink'.pixels
 game.draw(g)
 assert(pixels[225*320+15]==0xffcf5a,'missing gold key prompt')
 stand(offset[1],offset[2])
 assert(g.heldKey==key and not g.key and key.taken==g.time and g.open)
 stand(0,0)
 assert(key.taken<g.time and g.open)
 for _=1,24 do game.tick(g,still,still) end
 game.draw(g)
 assert(pixels[11*320+223]==0xffcf5a and pixels[15*320+236]==0x68f7dc,'missing held key and check')
end
print('PASS floor and raised-key edges, standing pickup and single trigger')

-- A last foe falling at the hero's feet must unlock the exit on this tick.
local drop=roomStart(1,2)
local last=drop.foes[1]
drop.wave=#drop.packs drop.foes={last}
last.hp,last.x,last.y=0,drop.p.x,drop.p.y
game.tick(drop,still,still)
assert(drop.heldKey and drop.heldKey.taken==drop.time and drop.open and not drop.key)

-- Walking straight up reaches BLAST before the boss finishes arriving.
local arena22=roomStart(22,5)
local boss=arena22.boss
for _=1,27 do
 game.tick(arena22,{u=true},still)
 assert(#arena22.shrines==2 and arena22.blast==0 and boss.hp==boss.max)
end
game.tick(arena22,still,still)
assert(arena22.blast>0 and boss.hp==boss.max-8 and #arena22.shrines==0)

local choice=roomStart(22,5)
choice.p.x,choice.p.y=222,121
choice.boss.x,choice.boss.state=60,'hunt'
game.tick(choice,still,still)
assert(#choice.shrines==2 and choice.blast==0)
choice.p.x,choice.hp=98,5
game.tick(choice,still,still)
assert(choice.hp==7 and choice.note=='heal' and #choice.shrines==0)
print('PASS instant unlock, BLAST waits for a hit and leaves the other power available')

for _,cap in ipairs{7,9} do
 for gain,event in ipairs{'full','healOne','heal'} do
  local g=roomStart(5,4)
  g.charm=cap==9 and 1 or 3
  g.hp=cap-(gain-1)
  g.p.x,g.p.y=g.shrines[1].x,g.shrines[1].y
  game.tick(g,still,still)
  assert(g.hp==cap and g.note==event and #g.shrines==0)
  game.draw(g)
 end
end
print('PASS healing feedback at full health and one or two hearts short')

local arena=roomStart(1,2)
arena.charm=1 arena.hp=9 arena.readOnly=true arena.failed=true
game.draw(arena)
assert(require'ink'.pixels[10*320+99]==0xff655c)
print('PASS read error leaves all nine hearts visible')

-- Measure consecutive swings under held input, away from hit-stop.
local function interval(weapon,charm,haste)
 local g=roomStart(3,4)
 g.foes={} g.weapon=weapon g.charm=charm g.haste=haste
 game.tick(g,attack,attack)
 for ticks=1,60 do
  game.tick(g,attack,still)
  if g.swing==15 then return ticks end
 end
 error('held attack did not repeat')
end
for w=1,4 do
 local glove=interval(w,3,0)
 assert(interval(w,0,360)==glove)
 local boosted=interval(w,3,360)
 assert(boosted==interval(w,3,240) and boosted<glove and boosted>=glove*.9)
 print('PASS held weapon',w,'glove ticks',glove,'with Fast',boosted)
end
