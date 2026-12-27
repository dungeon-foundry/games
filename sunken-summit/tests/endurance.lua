-- Real SDL software draws on every tick. Menus and the victory sequence
-- are excluded from the 30 active minutes. No vsync, window or audio device.
local H=require "desktop"
local Route=require "route"
local a=H.app
H.tap("A")
local active,runs,frames=0,0,0
local groups={climb={},firefly={},beacon={},fall={}}
local maxDraws,over,peakLua=0,0,0
local now=H.now
local function measure(dir,button)
    local before=now()
    H.frame(dir,button)
    love.draw()
    local ms=(now()-before)*1000
    local g=a.game
    frames=frames+1
    if not g.win then active=active+1 end
    local list=g.win and groups.beacon or g.vy>=5.6 and groups.fall or g.pick and g.age-g.pickAge<21 and groups.firefly or groups.climb
    list[#list+1]=ms
    if ms>1000/60 then over=over+1 end
    maxDraws=math.max(maxDraws,H.draws)
    if frames%60==0 then peakLua=math.max(peakLua,collectgarbage("count")) end
end

collectgarbage()
local initial=collectgarbage("count")
local start=now()
while active<108000 do
    H.stick=runs%2==1
    local skip=math.floor(runs/2)%2==1
    if runs>0 and runs%4==0 then
        H.tap("start") H.tap("X") H.tap("start")
    end
    if runs==0 then
        local g=a.game
        Route.climb(a,measure,false,g.route.top-1)
        repeat measure(1,false) until g.ground==1
        measure(0,false)
        H.tap("start") H.tap("down") H.tap("A")
        assert(a.game~=g and a.game.ground==1)
    end
    Route.climb(a,measure,skip)
    assert(a.game.win==0 and (not skip or a.game.fireflies==4095))
    for _=1,84 do measure(0,false) end
    H.tap("B")
    assert(a.mode=="play" and a.game.ground==1 and a.game.age==0)
    runs=runs+1
end
print(("PASS %d active ticks (%.2f min), %d climbs and replays, %d rendered frames in %.2fs"):format(
    active,active/3600,runs,frames,now()-start))
for _,k in ipairs{"climb","firefly","beacon","fall"} do
    local t=groups[k]
    table.sort(t)
    local function p(frac) return t[math.ceil(#t*frac)] end
    print(("%s frames %d, ms p50 %.3f p95 %.3f p99 %.3f worst %.3f"):format(
        k,#t,p(.5),p(.95),p(.99),p(1)))
end
groups=nil
collectgarbage()
local final=collectgarbage("count")
print(("Max %d quads, %d over 16.67ms, Lua %.0f to %.0f KiB after collection, sampled peak %.0f KiB with timing arrays"):format(
    maxDraws,over,initial,final,peakLua))
assert(maxDraws<=96)
assert(final<initial+128 and H.plays>runs*30)
H.detach()
H.close()
