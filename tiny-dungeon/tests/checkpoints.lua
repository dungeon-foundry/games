-- Use the extracted game's save codec with an isolated, writable directory.
package.path='game/?.lua'
local game=require'game'
local save=require'save'
save.directory=assert(arg[1])
local function load() return game.new(function() end) end
local none={}

-- A directory opens for reading on this host but fails on read. Resolve the
-- error before the next write to check that this session stays locked.
local g=load()
assert(g.readOnly and not g.seq)
assert(os.rename(save.directory..'/trail0.dat',save.directory..'/empty'))
game.tick(g,none,{mute=true})
game.close(g)
assert(not g.seq and not g.quit and g.confirm=='exit' and not g.accept)
g=load()
assert(not g.readOnly and not g.seq)
print('PASS read error locks saves even after access returns until relaunch')

-- Enter Lotus Baths with fewer than full hearts and a secret shield.
g.route=5 g.clears=4 g.room=4 g.charm=3 g.gift=1 g.entryHp=3
assert(save.write(g))
for _=1,2 do
 g=load()
 assert(g.hp==3 and g.gift==1 and g.clean==1)
 g.p.x=160 g.p.y=126
 game.tick(g,none,{b=true})
 assert(g.hp==5 and #g.shrines==0)
 game.close(g)
 assert(g.quit)
end
g=load()
assert(g.hp==3)
for _=1,600 do
 game.tick(g,none,none)
 if g.hp<3 then break end
end
assert(g.hp==2 and g.gift==0 and g.clean==0)
game.close(g)
g=load()
assert(g.hp==3 and g.gift==0 and g.clean==0 and g.help==0)
print('PASS no shrine farming, no damage carryover, no reclaimed shield or flawless credit')
