-- Repeat a deliberately difficult five-egg chain at the same time as all
-- three rivals plan their paths, or each boss starts its attack. The fixture
-- grants powers up front. All updates, blast rules and draws use the archive.
local app=...
local Game=require "game"
local G,now=love.graphics,love.timer.getTime
local chains={
    [3]={23,39,53,98,66}, [6]={64,80,84,82,70}, [12]={24,54,51,83,70},
    [18]={48,52,56,88,76}, [24]={50,53,128,96,83}, [30]={93,125,48,52,56},
}

local function setup(level)
    local g=Game.new(level==3 and "battle" or "adventure",level,2,app.sound,17)
    app.screen,app.game="play",g
    local cells=chains[level]
    if not cells then return end
    if g.boss then g.boss.cd,g.boss.pattern=0,2 else assert(#g.enemies==3) end
    local p=g.player
    local start=p.cell
    p.range,p.max,p.rainbow=6,5,true
    for _,i in ipairs(cells) do p.cell=i g:lay(p) end
    p.cell=start
    g.eggs[cells[1]].fuse=1
end

local function times(samples)
    table.sort(samples)
    local n=#samples
    return ("%.3f / %.3f / %.3f"):format(samples[n/2],samples[math.ceil(n*.95)],samples[n])
end

local function profile(name,level)
    local update,draw,frame={},{},{}
    local calls,ops,changes,over=0,0,0,0
    local stats={}
    for j=1,540 do
        if j%30==0 then love.event.pump() love.event.clear() end
        if level and (j==1 or (chains[level] and j%90==1)) then setup(level) end
        local start=now()
        love.update(1/60)
        local sim=now()
        G.origin()
        G.clear()
        love.draw()
        G.flushBatch()
        local rendered=now()
        G.getStats(stats)
        G.present()
        local done=now()
        if chains[level] and j%90==1 then
            assert(app.game.chain==5 and (app.game.boss or #app.game.enemies==3))
        end
        update[j],draw[j],frame[j]=(sim-start)*1000,(rendered-sim)*1000,(done-start)*1000
        if frame[j]>1000/60 then over=over+1 end
        calls=math.max(calls,stats.drawcalls)
        ops=math.max(ops,stats.drawcalls+stats.drawcallsbatched)
        changes=math.max(changes,stats.canvasswitches)
    end
    print(("%-14s update %s  draw %s  frame %s  over %d  peak calls %d ops %d switches %d"):format(
        name,times(update),times(draw),times(frame),over,calls,ops,changes))
end

local w,h=G.getDimensions()
assert(w==640 and h==480)
print("640x480, vsync",love.window.getVSync(),G.getRendererInfo())
print("540 frames each, median / p95 / max ms. Frame includes present. Over counts frames above 16.67 ms.")
G.present()
profile("Title")
profile("Idle",1)
profile("3 AI + chain",3)
for i=6,30,6 do profile("Boss "..i.." + chain",i) end
print("Texture KiB",G.getStats().texturememory/1024)
