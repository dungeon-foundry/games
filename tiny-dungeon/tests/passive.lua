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
 local keys,losses,complete=0,0,0
 for route=first,first+11 do
  for room=1,5 do
   local g=roomStart(route,room)
   for _=1,3600 do
    game.tick(g,attack,still)
    if g.help>0 then losses=losses+1 break end
    if g.key or g.open then
     keys=keys+1
     if #g.pads==0 then complete=complete+1 end
     break
    end
   end
  end
 end
 print(first==1 and 'DAY' or 'NIGHT','hold only / 60 rooms','keys dropped',keys,'seals also complete',complete,'lost',losses,'unresolved',60-keys-losses)
 assert(losses>0 and complete<30)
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

local arena=roomStart(1,2)
local foe=arena.foes[1]
for i=1,3 do
 local pad=arena.pads[1]
 foe.x=pad.x foe.y=pad.y+9 foe.state='hunt'
 game.draw(arena)
 assert(require'ink'.pixels[(pad.y-3)*320+pad.x]==0xfff4d2)
 table.remove(arena.pads,1)
end
print('PASS next number stays visible under enemy overlap')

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
 print('PASS held weapon',w,'glove ticks',glove,'with Rush or early seals',boosted)
end
