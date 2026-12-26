local I=require "ink"
local A=require "art"
local menu=require "menu"
local G=love.graphics
local rect,box,oval,star=I.rect,I.box,I.oval,I.star
local dark,white,gold,mint,blue=I.ink,I.white,I.gold,I.mint,I.blue
local text,center,sprite=I.text,I.center,A.draw
local floor,sin,cos=math.floor,math.sin,math.cos
-- One pixel less between rows leaves headroom for hats at the north edge.
-- Project actors, their shadows and every tile through the same grid.
local function project(a,b) return floor(6.5+a*22),floor(24.5+b*21) end
local function xy(i) return project(i%15,floor(i/15)) end
local function obstacle(g,i)
    if g.tiles[i]=="#" then return "stone"..g.world end
    return "crate"..g.world..(i%2)
end

-- Reuse the whole island until a crate changes. Animated water, pickups,
-- hazard previews and actors go on top, all on the same pixel grid.
local island,last,revision
local function terrain(g)
    local w=g.world
    local pal=A.biomes[w]
    rect(0,0,320,240,pal[1])
    for n=1,16 do
        for _,x in ipairs{0,304} do
            local y=n*13
            rect(x,y,16,2,pal[2])
            rect(x+n%4,y-1,6,1,pal[2])
        end
    end
    rect(13,25,294,201,dark)
    rect(14,25,292,200,pal[5])
    for y=1,9 do
        for x=1,13 do
            local i=y*15+x
            local a,b=xy(i)
            local v=(x+y)%2+2*((x*y+y+x*3)%7%2)
            if y==1 then sprite("floor"..w..v,a,b-8) end
            sprite("floor"..w..v,a,b)
            -- Small corner details avoid the center of the movement lanes.
            local f=(i*19+x*y)%17
            if w==1 and f<5 then
                local u,v=a-7+f*3,b-6+f*2
                rect(u-2,v+2,5,2,"519f56")
                rect(u-4,v,2,3,"65bb46")
                if f<3 then
                    star(u,v,f==1 and "ff92af" or white) rect(u,v,1,1,"ffa52e")
                    rect(u+3,v+2,2,2,gold)
                else rect(u-2,v+1,4,1,"afee50") end
            elseif w==2 and f<4 then
                rect(a-3,b+6,3,1,"f08672") rect(a+3,b+4,2,1,white)
            elseif w==3 and f<4 then
                rect(a-5,b+3,1,3,"90b6ee") rect(a-2,b+1,1,4,"8072ec")
                rect(a-3,b,3,2,"a581f2") rect(a-6,b+2,3,1,"7ffde5")
            elseif w==5 and f<5 then
                rect(a+4,b+5,3,1,"d674ae") rect(a,b+2,1,2,"e9a363")
                rect(a+7,b-4,1,2,"55b9bd")
            end
        end
    end
    for i=16,148 do
        local x,y=xy(i)
        if i%15>0 and i%15<14 and g.tiles[i]~="." then
            rect(x-8,y+7,17,6,pal[5])
            sprite(obstacle(g,i),x,y-3)
        end
    end
end

local function fringe(w,t)
    local pal=A.biomes[w]
    for j=0,15 do
        local x=6+((j*7)%5)+(j%2)*304
        local y=32+j*12+floor(sin(t/33+j)*2)
        if j%3==0 then
            sprite("fringe"..w,x,y)
        else
            rect(x-4,y,6,1,pal[2])
            if (j*17+floor(t/4))%21<5 then star(x,y,white) end
        end
    end
end

local function items(g)
    local t=g.time
    for i,name in pairs(g.items) do
        local x,y=xy(i)
        local bob=floor(sin(t/12+i)*1.5)
        if g.tiles[i]=="+" then
            if name=="nest" then
                -- A downy tuft and a tiny beak peek out of a trapped nest.
                sprite("nest",x,y)
                rect(x-3,y-4+bob,2,2,dark) rect(x+2,y-4+bob,2,2,dark)
                rect(x-2,y-2+bob,4,2,"f77521")
            elseif name=="gate" and g:unlocked() then
                box(x-6,y-9+bob,12,12,dark) sprite("lock",x,y-4+bob)
                star(x+6,y-8-bob,white)
            end
        elseif name=="gate" then A.gate(x,y,g:unlocked(),t)
        elseif name=="nest" then
            oval(x,y+6,7,2,dark) sprite("peep",x,y+bob) star(x+6,y-6-bob,white)
        else
            oval(x,y+7,7,2,A.biomes[g.world][5])
            sprite("badge",x,y+bob)
            sprite(name,x,y-2+bob)
            if (i+t)%59<10 then star(x+6,y-6+bob,white) end
        end
    end
end

local function mark(i,c)
    local x,y=xy(i)
    rect(x-10,y-10,20,20,c,.19)
    sprite("dashes",x,y,false,1,c)
end

local warnings={}
local function danger(g)
    local t=g.time
    if g.mode=="battle" and g.time>=3480 and g.time%600>=480 then
        local rim=math.floor((g.time-3480)/600)
        for i=16,148 do
            local x,y=i%15,floor(i/15)
            if math.min(x-1,y-1,13-x,9-y)==rim and g.tiles[i]=="." then
                mark(i,g.time%18<9 and blue or white)
            end
        end
    end
    for i,n in pairs(g:danger(nil,warnings)) do
        if n>0 and n<=48 then
            mark(i,t%12<6 and "f6333f" or "ff853a")
        elseif n>48 and g.tiles[i]=="." then
            local x,y=xy(i)
            rect(x-2,y-2,4,4,"b24c45") rect(x-1,y-1,2,2,white)
        end
    end
    for _,p in ipairs(g.enemies) do
        if p.marks then
            for i in pairs(p.marks) do
                mark(i,t%14<7 and "ff3273" or "ae205e")
                local x,y=xy(i)
                box(x-4,y-6,9,13,dark) sprite("alert",x,y)
            end
        end
    end
    for _,egg in pairs(g.eggs) do
        local x,y=xy(egg.cell)
        if egg.dir and egg.slide>0 then
            if math.abs(egg.dir)==1 then x=x-egg.dir*egg.slide*4
            else y=y-egg.dir/15*egg.slide*4 end
        end
        local pulse=egg.fuse>78 and 10 or egg.fuse>42 and 6 or 3
        local phase=floor(egg.fuse/pulse)%3+1
        oval(x,y+8,8,2,dark)
        sprite("egg"..egg.owner.color..phase,x,y-1)
        rect(x-8,y+8,16,3,dark)
        rect(x-7,y+9,math.ceil(14*egg.fuse/132),1,egg.fuse<48 and I.red or gold)
        if egg.rainbow then star(x-6,y-6,mint) star(x+6,y,blue) end
        if egg.fuse<42 and phase==3 then star(x+7,y-10,white) end
    end
end

local function blasts(g)
    local splash="splash"..g.time%17
    for i in pairs(g.sparks) do sprite(splash,xy(i)) end
    -- Join the rays underneath the expanding plumes so the safe lanes stay
    -- distinct, even with multiple diagonal blasts crossing the same tile.
    for i,f in pairs(g.fire) do
        local x,y=xy(i)
        local d=f.dir
        if d~=0 and f.life>5 then
            local dy=math.abs(d)==1 and 0 or d>0 and 1 or -1
            local dx=d-dy*15
            local color=f.rainbow and 2+i%7 or 1
            local axis=dx==0 and "v" or dy==0 and "h" or "d"
            sprite("beam"..axis..color,x-dx*11,y-dy*11,dx*dy<0)
        end
    end
    -- Limit only decorative sparks. Every dangerous tile stays visible.
    local glitter=0
    for i,f in pairs(g.fire) do
        local x,y=xy(i)
        local age=25-f.life
        local style=floor(age/3+i)%3
        local color=f.rainbow and 2+(i+floor(age/4))%7 or 1
        if f.life>5 then
            sprite("plume"..style..color,x,y,style==1)
        else
            sprite("fade"..f.life,x,y)
            star(x,y,white)
        end
        if glitter<24 then
            glitter=glitter+1
            for j=0,3 do
                local a=age*.08+j*1.57+i
                local u,v=x+sin(a)*(9+age*.4),y+cos(a)*(9+age*.4)
                if j%2==1 then star(u,v,white) else rect(u-1,v-1,3,3,A.spectrum[color]) end
            end
        end
    end
end

local function actor(g,p)
    local a,b=g.position(p)
    local x,y=project(a,b)
    local t=g.time
    local step=p.to and floor(t/6)%2 or 0
    local bob=p.to and step*2 or floor(sin(t/15+p.cell)+.5)
    local flip=p.face==-1 or (p.face~=1 and a>7)
    local freeze=g.frozen>0 and p~=g.player
    if p.land and p.tell<24 then bob=3+floor(8*sin(p.tell/8)) end
    if freeze or p.stun>0 then bob=0 end
    sprite("shade",x,y+8)
    y=y-bob-1
    if p.kind=="duck" then
        local cell=g.at(p)
        y=math.max(46,y)
        if p.shield>0 or p.ghost>0 then
            sprite(p.shield>0 and "bubble" or "spirit",x,y)
            star(x+9,y-7,white)
        end
        local pose=p.shield>38 and 5 or t%197>189 and 4 or p.to and step+2 or 1
        sprite("duck"..p.color..pose,x,y,flip)
        sprite("hat"..p.hat,x,math.max(36,y-11+step),flip)
        local egg=g.eggs[cell]
        if egg then
            box(x-16,y-8,11,14,dark)
            sprite("egg",x-11,y-2)
            rect(x-15,y+4,math.ceil(9*egg.fuse/132),1,gold)
        end
        if p.kick>0 and g.tiles[cell+p.face]=="." then
            local dx=p.face==1 and 1 or p.face==-1 and -1 or 0
            local dy=dx==0 and p.face/15 or 0
            oval(x+11*dx,y+4+10*dy,5,4,dark)
            oval(x+11*dx,y+4+10*dy,4,3,"ff8531")
            star(x+15*dx,y+3+13*dy,white)
        end
        -- Straddling a column boundary can put a foot behind either rim.
        local row=floor(cell/15)+1
        if row<=9 then
            for col=floor(a),math.ceil(a) do
                local i=row*15+col
                if g.tiles[i]~="." and i~=p.to and i~=p.cell then
                    local u,v=xy(i)
                    sprite("rim"..obstacle(g,i),u,v-3)
                end
            end
        end
        local tail=(flip or egg) and x+11 or x-11
        if p.shield>0 then sprite("shield",tail,y+7)
        elseif p.ghost>0 then sprite("ghost",tail,y+7) end
    elseif p.kind=="B" then sprite("boss"..g.world..floor(t/13)%2,x,y-2,flip)
    else sprite(p.kind..floor(t/10)%2,x,y,flip) end
    if p.safe>0 then star(x-10,y-4,mint) star(x+9,y+3,mint) end
    if freeze then
        rect(x-10,y-7,21,17,blue,.45)
        sprite("freeze",x,y-9)
    elseif p.stun>0 then star(x+cos(t/6)*6,y-10,gold)
    elseif p.tell then
        box(x+6,y-15,9,13,dark) sprite("alert",x+10,y-9)
    end
    if p.kind=="duck" and g.mode=="battle" then
        if p==g.player then
            local v=math.max(26,y-25)
            for k=0,3 do rect(x-3+k,v+k,7-2*k,1,mint) end
        end
        local bar=math.min(220,y+10)
        rect(x-7,bar,14,3,dark) rect(x-6,bar+1,p.hp*6,1,p==g.player and mint or I.red)
    end
end

local function particles(g)
    local sprays=0
    for _,e in ipairs(g.effects) do
        local x,y=xy(e.cell)
        local n=e.age
        if e.kind=="lay" then
            if n<15 then
                for j=-1,1,2 do star(x+j*(6+n*.6),y+6-n,white) end
            end
        elseif e.kind=="pickup" then
            local u=math.max(15,math.min(305,x))
            local v=y<68 and y+22+n*.35 or y-25-n*.35
            box(u-8,v-8,17,17,dark)
            sprite(e.text,u,v)
            star(u+8,v-4,gold)
        elseif e.text then
            x=math.max(28,math.min(292,x))
            y=math.max(30,y-8-n/3)
            box(x-26,y-3,52,13,dark)
            center(e.text,x,y,gold)
        elseif e.kind=="quack" then
            local r=6+n*1.6
            for j=1,24 do
                local a=j*6.283/24
                rect(x+r*cos(a),y+r*sin(a),2,2,n<16 and white or blue)
            end
        elseif sprays<10 and n<36 then
            sprays=sprays+1
            for j=1,8 do
                local a=j*.7854+e.cell
                local r=4+n*(1.3-j%3*.25)
                local u,v=x+cos(a)*r,y+sin(a)*r
                if e.kind=="chips" then v=v-1.6*n+.065*n*n end
                local s=4-floor(n/9)
                local c=j%2==0 and white or gold
                if e.kind=="chips" then c=j%2==0 and "bb5a37" or "ffbb52" end
                if e.kind=="poof" then c=j%2==0 and "ff8d97" or white end
                if s>2 and j%2==0 then star(u,v,c) else rect(u,v,s,s,c) end
            end
        end
    end
end

local function objectives(g)
    if g.mode=="adventure" then
        local x=155
        if g.boss then
            sprite("boss"..g.world.."0",x,12,false,.75)
            for j=1,g.boss.maxHp do
                rect(173+(j-1)*10,10,8,6,j<=g.boss.hp and I.red or "683657")
            end
        else
            sprite("peep",x,12)
            text(g.rescued.."/"..(g.rescued+g.nests),165,9,gold)
            sprite("b0",201,12)
            text(#g.enemies,215,9,white)
            if g.nests==0 then sprite("yes",155,16) end
            if #g.enemies==0 then sprite("yes",201,16) end
        end
        local open=g.tiles[g.gate]=="." and g:unlocked()
        A.arrow(236,12,open and mint or "6a688c")
        A.gate(254,12,open,g.time)
        box(272,4,43,16,"433866")
        center(g.world.."-"..((g.level-1)%6+1),294,9,white)
    elseif g.mode=="battle" then
        for j,p in ipairs(g.enemies) do sprite("duck"..p.color.."1",132+22*j,11,true) end
        sprite("wave",223,12)
        text("FLOOD "..math.max(0,60-floor(g.time/60)),240,5,blue)
        rect(240,16,72,3,"454263")
        rect(240,16,math.min(72,floor(g.time/50)),3,I.red)
    elseif g.mode=="survival" then
        sprite("wave",156,11,false,2)
        text("WAVE "..g.wave,175,9,gold)
        sprite(g.boss and "boss"..g.world.."0" or "b0",247,11)
        text("FOES "..#g.enemies,268,9,white)
    else
        sprite("star",155,11,false,2) text(g.stars.."/15",172,9,gold)
        sprite("time",220,11)
        text(math.ceil((5400-g.time)/60).." SEC",239,5,white)
        rect(239,16,72,3,"454263")
        rect(239,16,math.ceil((5400-g.time)/75),3,g.time>4500 and I.red or gold)
    end
end

local function feedback(g)
    local p=g.player
    local lost=p.safe>g.grace-45
    local blocked=g.blocked and g.time-g.blocked<30
    if p.safe>0 then rect(6,11,math.ceil(48*p.safe/g.grace),1,mint) end
    if not lost and not blocked then
        if p.safe>0 then sprite("time",60,6) end
        return
    end

    -- Repeat the same symbol at the hearts and beside the moving duck.
    -- Keep it off the hat, the HUD and the route directly underfoot.
    local x,y=project(g.position(p))
    if y<65 then x=x+(x<160 and 30 or -30)
    else y=y-31 end
    box(x-14,y-8,28,16,dark)
    rect(x-10,y+6,20,1,lost and I.red or blue)
    if lost then
        text("-1",x-10,y-4,white)
        sprite("heart",x+5,y-1)
        text("-1",56,3,I.red)
    else
        sprite("shield",x-6,y-1)
        sprite("yes",x+6,y-1)
        sprite("yes",60,6)
    end
end

local boosts={"speed","punch","remote","rainbow","ghost","freeze"}
local function status(g)
    local p=g.player
    rect(0,0,320,24,dark) rect(0,23,320,2,"38345d") rect(0,25,320,1,gold)
    for j=1,5 do
        if j<=p.hp then sprite("heart",10*j,6)
        else box(10*j-2,4,5,4,"4f4769") end
    end
    sprite("egg",10,17)
    text((p.max-p.laid).."/"..p.max,17,14,white)
    sprite("range",42,17) text(p.range,50,14,gold)
    sprite("shield",72,6)
    rect(82,4,51,5,"38365b")
    rect(82,4,floor(51*(180-p.quack)/180),5,p.quack==0 and mint or blue)
    local x=71
    for _,k in ipairs(boosts) do
        if p[k]==true or (k=="speed" and p.speed<12) or (k=="ghost" and p.ghost>0) or (k=="freeze" and g.frozen>0) then
            sprite(k,x,17)
            if k=="ghost" or k=="freeze" then
                local remaining=k=="ghost" and p.ghost/480 or g.frozen/300
                rect(x-5,22,math.ceil(10*remaining),2,mint)
            end
            x=x+12
        end
    end
    objectives(g)
    feedback(g)
end

local lessons={
    [2]="X  SHIELD + STUN", [3]="B  KICK AN EGG", [4]="DODGE THE CRAB",
    [5]="GLOVE BREAKS CRATES", [6]="SHIELD THE SPLASH", [7]="DODGE PINK TILES",
    [8]="Y  REMOTE POP", [13]="MOTHS CAN FLY", [19]="FREEZE THE FOES",
    [25]="DIAGONAL BLASTS",
}
local function hints(g,meter)
    if meter and meter.label then return meter.label end
    if g.message then return g.message end
    if g.player.shield>0 then return "QUACK! SHIELD UP" end
    if g.mode~="adventure" then return end
    if g:unlocked() then return g.tiles[g.gate]=="+" and "BLAST THE LOCK" or "GATE OPEN! HOP IN" end
    if g.level==1 then
        if g.time<215 then return "A EGG + TURN A CORNER"
        elseif g.nests>0 and g.time%420<220 then return "RESCUE THE PEEP"
        elseif #g.enemies>0 and g.time%420>=220 then return "BLAST THE RED BEAN" end
    elseif g.time<165 then
        if g.level==8 and not g.player.remote then return "FIND REMOTE","remote" end
        return lessons[g.level] or g.name
    end
end

local function action(x,hint,key,icon,label)
    sprite(icon,x,231)
    A.button(key,x+16,231)
    if hint then return x+35 end
    text(label,x+29,229,white)
    return x+42+#label*6
end
local function footer(g,meter)
    local p=g.player
    local hint,icon=hints(g,meter)
    rect(0,223,320,17,dark)
    local x=action(8,hint,"egg","egg","Egg")
    x=action(x,hint,"kick",p.punch and "punch" or "boot",p.punch and "Punch" or "Kick")
    x=action(x,hint,"quack","shield","Quack")
    if p.remote then action(x,hint,"remote","remote","Pop") end
    if icon then sprite(icon,143,231) end
    if hint then center(hint,p.remote and 202 or 185,229,gold) end
    text("START",293,229,blue,1,1)
    box(299,226,17,12,"4c466d")
    sprite("pause",307,231)
end

local function prompts(g)
    if g.mode~="adventure" then return end
    local p=g.player
    local n=g.time
    if g:unlocked() then
        local x,y=xy(g.gate)
        local outside=g.tiles[g.gate]=="+"
        local dy=y<55 and 1 or -1
        local top=y+dy*(18+floor(sin(n/7)*2))
        if outside then
            box(x-17,top-8,34,17,dark)
            sprite("egg",x-9,top) A.button("egg",x+7,top)
        else
            for j=0,4 do rect(x-j,y+dy*(10+j),2*j+1,1,mint) end
            rect(x-1,y+dy*17-3,3,6,white)
        end
    elseif g.level==1 and p.cell==16 and p.laid==0 and g.tiles[46]=="+" then
        local x,y=xy(16)
        local dx=floor(sin(n/9)*2)
        box(x+13+dx,y-9,35,18,dark)
        sprite("egg",x+20+dx,y) A.button("egg",x+36+dx,y)
    elseif g.level==1 and g.eggs[16] and g.tiles[46]=="+" then
        local x,y=xy(16)
        for j=1,6 do
            local u,v=x+math.min(j,4)*11,y+math.max(0,j-4)*11
            box(u-2,v-2,5,5,dark)
            rect(u-1,v-1,3,3,floor(n/6)%6==j-1 and white or mint)
        end
        sprite("yes",xy(33))
    end
end

local function play(g,meter)
    if last~=g or revision~=g.revision then
        island=I.layer(island,terrain,g)
        last,revision=g,g.revision
    end
    G.setColor(1,1,1)
    G.draw(island)
    fringe(g.world,g.time)
    items(g)
    danger(g)
    blasts(g)
    particles(g)
    prompts(g)
    for j=1,g.rescued do
        local pos=g.trail[j*5]
        if pos then
            local x,y=project(pos[1],pos[2])
            sprite("peep",x,y+sin(g.time/5+j))
        end
    end
    for _,p in ipairs(g.enemies) do actor(g,p) end
    actor(g,g.player)
    status(g)
    footer(g,meter)
end

return function(a)
    local w,h=G.getDimensions()
    local scale=math.min(w/320,h/240)
    G.translate(floor((w-320*scale)/2),floor((h-240*scale)/2))
    G.scale(scale)
    if a.game then play(a.game,a.meter) end
    menu(a)
end
