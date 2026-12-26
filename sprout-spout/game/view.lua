local p = require 'pixel'
local board = require 'board'
local scenery = require 'scenery'
local friends = require 'friends'
local hose = require 'hose'
local ui = require 'ui'
local menu = require 'menu'
local game = require 'game'
local lg=love.graphics
local floor,sin=math.floor,math.sin
local oval,rect,box=p.oval,p.rect,p.box
local V={}
local land,frame,layout
local lastPanel,lastChoice,lastPick,lastMute,lastFace

function V.load()
    lg.setDefaultFilter('nearest','nearest')
    land=lg.newCanvas(320,240)
    frame=lg.newCanvas(320,240)
    friends.load()
end

local function setup(b)
    local s=2*floor(math.min(210/b.w,152/b.h,46)/2)
    local w,h=b.w*s,b.h*s
    if not layout or layout.bed.world~=b.world then friends.paint(b.world) end
    layout={bed=b, s=s, w=w, h=h, x=160-w/2, y=121-h/2}
    hose.bake(s)
    p.bake(land,function() scenery.draw(b,layout) end)
end

local function center(i)
    local x,y=board.xy(layout.bed,i)
    return layout.x+(x-.5)*layout.s, layout.y+(y-.5)*layout.s
end

local function cursor(x,y,s,c)
    local r,arm=s/2,math.floor(s/6)
    for i=-1,1,2 do
        for j=-1,1,2 do
            local u,v=x+i*(r-2),y+j*(r-2)
            p.line(u-2,v-2,u-2-i*arm,v-2,5,p.ink)
            p.line(u-2,v-2,u-2,v-2-j*arm,5,p.ink)
            p.line(u-1,v-1,u-1-i*arm,v-1,3,c)
            p.line(u-1,v-1,u-1,v-1-j*arm,3,c)
        end
    end
end

local function bubble(x,y,r)
    oval(x,y,r+1,r+1,p.ink)
    oval(x,y,r,r,0xffffff)
end

local function stream(g)
    local f,t=g.flow,g.time
    local preview=g.mode=='play' and not g.leak
    local wet=g.mode=='run' and g.wet or #f
    for i=1,math.min(#f,floor(wet)) do
        local node=f[i]
        local x,y=center(node.i)
        if preview then
            for j=1,3 do
                local u,v=hose.point(x,y,node.from,node.to,(j-.5)/3)
                rect(u-1,v-1,3,3,0x99ffff)
            end
        else
            hose.draw(x,y,g.tiles[node.i],2)
        end
    end
    local node=f[floor(wet)+1]
    if node then
        local x,y=center(node.i)
        local u,v=hose.fill(x,y,g.tiles[node.i],node,wet%1)
        -- Sample behind the tip across seams, including the previous bend.
        for j=2,1,-1 do
            local at=wet-j*9/layout.s
            local tail=f[floor(at)+1]
            if tail then
                local a,b=center(tail.i)
                a,b=hose.point(a,b,tail.from,tail.to,at%1)
                bubble(a,b,3-j)
            end
        end
        return u,v
    end
    if g.mode~='play' then return end
    local d=f.dir
    local x=layout.x+(f.x-.5-.5*board.dx[d])*layout.s
    local y=layout.y+(f.y-.5-.5*board.dy[d])*layout.s
    if g.leak then
        local dx,dy=board.dx[d],board.dy[d]
        for j=1,4 do
            local a=(t*2+j*.25)%1
            local u,v=x+a*dx*11+dy*sin(a*8)*3,y+a*dy*11+dx*sin(a*8)*3
            oval(u,v,2,2,0x0080d8) rect(u-1,v-1,2,2,0x89ffff)
        end
        local u,v=center(f.gap)
        local i=board.index(g.bed,f.x,f.y)
        if not i or g.bed.rocks[i] then d=board.opposite[d] end
        local shift=math.floor(3*math.sin(12*t))
        u,v=u+shift*board.dx[d],v+shift*board.dy[d]
        oval(u,v,9,9,p.ink)
        oval(u,v,8,8,0xff403f)
        ui.arrow(u,v,d,0xffffff)
    else
        local bounce=floor(2*sin(t*5))
        oval(x,y,7+bounce,7+bounce,0x99ffff)
        p.drop(x,y)
        p.spark(x+7,y-5+bounce,0xffffff)
    end
end

local function actors(g)
    local l,t=layout,g.time
    local y=l.y+(g.bed.row-.5)*l.s
    local z=l.y+(g.bed.goal-.5)*l.s
    local x,u=math.max(25,l.x-32),math.min(294,320-l.x+32)
    local win=g.mode=='won'
    local pose=win and 'cheer' or g.mode=='run' and 'pour' or t%3.4>3.22 and 'blink' or 'idle'
    local face=win and (g.bloom<.1 and 'open' or t%1.5<.4 and 'wink' or 'smile') or 'sleep'
    local otterY,flowerY=math.max(y,77),math.max(z,76)
    oval(x,otterY+24,22,5,0x337857)
    oval(u,flowerY+24,20,4,0x337857)
    local bob=win and -math.abs(sin(g.bloom*8))*7 or sin(t*3)
    -- The pipe stays aligned with its row. At the top, give the two
    -- faces room below the signs and run a short riser to the pot.
    if z<flowerY then
        local edge=320-l.x
        box(edge+8,z-3,9,flowerY-z+14,2,p.ink)
        rect(edge+10,z,5,flowerY-z+9,0xf6a039)
        rect(edge+11,z,2,flowerY-z+9,p.gold)
        box(edge+8,flowerY+4,15,8,2,p.ink)
        rect(edge+9,flowerY+5,14,5,0xf6a039)
    end
    friends.draw(pose,x,otterY+bob)
    friends.draw(face,u,flowerY+(win and -math.max(0,5-g.bloom*9)*sin(g.bloom*15) or 0))
    if not win then
        for i=1,2 do
            local a,c=u+3+i*6,flowerY-15-i*7+sin(t*3)
            box(a-4,c-4,9,9,2,p.ink)
            p.text('Z',a,c,p.paper)
        end
    end
    for _,a in ipairs{l.x-9,320-l.x+9} do
        local v=a<160 and y or z
        local trim=a<160 and 4 or 0
        box(a-9+trim,v-7,18-trim,14,2,p.ink)
        rect(a-8+trim,v-5,16-trim,10,0xe37528)
        rect(a-8+trim,v-5,16-trim,3,0xffe45a)
        rect(a-8+trim,v-2,16-trim,4,(a<160 or win) and 0x41ebff or 0x354861)
        rect(a-8+trim,v+2,16-trim,2,0xffb52c)
        box(a-2,v-8,5,16,1,p.ink)
        rect(a-1,v-7,3,14,0xffcc37)
        rect(a-1,v-6,3,3,0xfffbc3)
        if a<160 then
            rect(a-2,v-12,5,6,p.ink)
            rect(a-1,v-12,3,6,p.gold)
            box(a-7,v-15,15,5,2,p.ink)
            rect(a-6,v-14,13,3,0xe73946)
            rect(a-5,v-14,9,1,0xff9889)
        end
    end
end

local function celebrate(g)
    local age=g.bloom
    if age<1.6 then
        local colors={0xfffdaa,0xff5872,0xfffffd,0x54f3ff,0xa2f744}
        for i=1,44 do
            local phase=(i*.618)%1
            local x=(i*89)%320+sin(7*age+i)*8
            local y=70+phase*130-age*(135+phase*75)+age*age*164
            if y>39 and y<205 then
                if i%4==0 then p.spark(x,y,0xffffff)
                else rect(x,y,2+(i%2),3,colors[1+i%5]) end
            end
        end
    end
    for i=1,g.flow.stars do
        local t=(age-.12*(i-1))/.5
        if t>0 and t<1 then
            local x,y=320-layout.x+30,layout.y+(g.bed.goal-.5)*layout.s
            if i>1 then x,y=center(g.flow.picks[i-1]) end
            p.star(x+(39+i*16-x)*t,y+(19-y)*t-24*sin(math.pi*t),true)
        end
    end
end

local function play(g)
    local l,s=layout,layout.s
    p.blit(land,0,0)
    scenery.air(g.bed.world,g.time)
    actors(g)
    for i,tile in pairs(g.tiles) do
        local x,y=center(i)
        hose.draw(x,y,tile,1)
    end
    if g.mode=='play' and not g.tiles[g.cursor] and not g.bed.rocks[g.cursor] then
        local x,y=center(g.cursor)
        hose.draw(x,y,g.piece,3)
    end
    local u,v=stream(g)
    for i in pairs(g.bed.stars) do
        local x,y=center(i)
        local tile=g.tiles[i]
        if tile or i==g.cursor then
            -- Keep the star in the open corner opposite the bend.
            local offset=s/2-7
            x=x+((tile==5 or tile==6) and offset or -offset)
            y=y+((tile==3 or tile==6) and offset or -offset)
        end
        if g.mode=='won' and (g.flow.picks[1]==i or g.flow.picks[2]==i) then p.spark(x,y,p.paper)
        else p.star(x,y+math.floor(sin(g.time*3)),true) end
    end
    -- Keep the leading bubble above stars only while it passes them.
    if u then
        local r=floor(s*.08)+4
        bubble(u,v,r)
        oval(u-1,v+1,r-2,r-2,0x28cfff)
        rect(u-2,v-2,3,2,0xffffff)
    end
    if g.mode=='play' then
        local x,y=center(g.cursor)
        if g.bump>0 then x=x+math.floor(3*sin(g.bump*60)) end
        if g.pop<.23 then
            local r=s*.33+g.pop*36
            for j=0,3 do
                local a=j*math.pi/2+.5+g.pop
                p.spark(x+r*math.cos(a),y+r*sin(a),p.paper)
            end
            if g.pop<.12 then s=s+2 end
        end
        cursor(x,y,s,g.leak and 0xff6142 or 0xfffc7f)
    end
    local target,key
    if g.mode=='play' and (g.flow.ready or g.idle>5 or (g.number<=4 and not g.leak)) then
        target,key=game.hint(g)
    end
    ui.header(g)
    ui.footer(g,key)
    if g.mode=='won' then celebrate(g)
    elseif key then
        local x,y=center(target or g.cursor)
        if not target then
            x,y=320-l.x-18,l.y+(g.bed.goal-.5)*s
        elseif target~=g.cursor then
            cursor(x,y,s-6,0xc6ffeb)
            local u,v=center(g.cursor)
            local dir=math.abs(x-u)>math.abs(y-v) and (x>u and 2 or 4) or (y>v and 3 or 1)
            oval(u,v,8,8,p.ink)
            ui.arrow(u,v,dir,p.paper)
        end
        local dir=y<80 and 1 or -1
        y=y+dir*(s*.45+7+sin(5*g.time)*2)
        ui.arrow(x,y-dir*10,dir==1 and 1 or 3,p.ink)
        ui.button(x,y,key)
    end
    if g.panel then menu.draw(g) end
end

function V.draw(g)
    if not layout or layout.bed~=g.bed then
        setup(g.bed)
        lastPanel=nil
    end
    local face=g.panel and webFace and webFace('A')
    if not g.panel or g.panel~=lastPanel or g.choice~=lastChoice or g.pick~=lastPick or g.mute~=lastMute or face~=lastFace then
        p.bake(frame,function() play(g) end)
        lastPanel,lastChoice,lastPick,lastMute,lastFace=g.panel,g.choice,g.pick,g.mute,face
    end
    local w,h=lg.getDimensions()
    local scale=math.min(w/320,h/240)
    lg.setColor(1,1,1)
    lg.draw(frame,(w-320*scale)/2,(h-240*scale)/2,0,scale,scale)
end
return V
