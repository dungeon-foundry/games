-- Observe the packaged renderer without a window or a LÖVE runtime.
local function noop() end
local lg={setDefaultFilter=noop,setColor=noop,rectangle=noop,clear=noop,
    getDimensions=function() return 640,480 end}
function lg.newCanvas()
    return {release=noop,getDimensions=lg.getDimensions,renderTo=function(_,draw) draw() end}
end
function lg.newQuad(_,y) return y end
love={graphics=lg}
package.loaded.scenery={draw=noop,air=noop}
local board,game,hose,p=require 'board',require 'game',require 'hose',require 'pixel'
local clip,full,partial,tip
function lg.setScissor(x,y,w,h)
    clip=x and {x=x,y=y,w=w,h=h}
end
function lg.draw(sheet,row)
    if sheet==hose.sheet and row==hose.s then
        if clip then partial=clip else full=full+1 end
    end
end
local dots,glint=0
function p.rect(x,y,w,h,c)
    -- The star and the tip both paint this pixel on bed 96.
    if x==140 and y==179 then glint=c end
    if c==0x99ffff then dots=dots+1 end
end
function p.oval(x,y,r,h,c)
    if c==0xffffff and r>=5 then tip={x=x,y=y} end
end
local view=require 'view'
view.load()
local g=game.new(noop)
game.open(g,72)
local function prepare(route)
    for _,step in ipairs(route) do g.tiles[step.i]=step.tile end
    local last=route[#route]
    g.cursor,g.piece,g.tiles[last.i]=last.i,last.tile,nil
    g.flow=board.trace(g.bed,g.tiles)
end
prepare(board.route(g.bed,'RRRDDRDLLUULDDDRRRDRRRRULLUUURDRUU'))
local function draw(count,active)
    full,partial,tip,glint=0,nil,nil,nil
    view.draw(g)
    assert(not clip and full==count)
    assert((tip~=nil)==active and (partial~=nil)==active)
end
draw(0,false)
assert(hose.s==24 and dots>0)
game.press(g,'put')
-- The full route traverses each straight and bend both ways.
for i,node in ipairs(g.flow) do
    local x,y=board.xy(g.bed,node.i)
    x,y=160+(x-4.5)*24,121+(y-3.5)*24
    for j=0,7 do
        draw(i-1,true)
        local u,v=hose.point(x,y,node.from,node.to,j/8)
        assert(tip.x==u and tip.y==v)
        local function filled(d)
            local a,b=x+11*board.dx[d],y+11*board.dy[d]
            return a>=partial.x and a<partial.x+partial.w and b>=partial.y and b<partial.y+partial.h
        end
        if j>0 then assert(filled(node.from) and not filled(node.to)) end
        game.update(g,1/64)
    end
end
draw(#g.flow,false)
game.update(g,.1)
assert(g.mode=='won')
draw(#g.flow,false)

local function pour(n,frames)
    game.open(g,n)
    prepare(g.bed.long)
    game.press(g,'put')
    for _=1,frames do game.update(g,1/64) end
end

pour(96,138)
assert(g.wet==17.25 and g.time==2.15625 and g.bed.stars[g.flow[18].i])
draw(17,true)
assert(tip.x==142 and tip.y==181 and glint==0xffffff,'star covered the leading bubble')
for _=1,12 do game.update(g,1/64) end
draw(18,true)
assert(glint==0xffdb2d,'star missing after the bubble passed')

pour(1,12)
draw(1,true)
assert(hose.s==46)
local u,v=hose.point(137,121,4,3,.5)
assert(tip.x==u and tip.y==v)
-- The inside edge at (121,128) used to go dry as the clip axis switched.
assert(partial.y+partial.h>128)
print('PASS moving tip, partial fill both ways, bloom, star overlap and large bend')
