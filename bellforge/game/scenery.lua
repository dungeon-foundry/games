local P=require 'pixel'
local rooms=require 'rooms'
local rect,box,oval,line=P.rect,P.box,P.oval,P.line
local sin,cos,floor=math.sin,math.cos,math.floor
local ink,gold,cream=0x100f22,0xffbd47,0xffef9c
local S={}
-- Grout, shaded floor, lit floor, wall face, trim, glints, channel, current.
local palettes={
    {0x172532,0x243945,0x52645a,0x31464b,0x87523b,0xd38748,0x12313a,0x36b6a0},
    {0x121d3c,0x1e3155,0x3e6683,0x293f65,0x435581,0x82bada,0x103064,0x27cee9},
    {0x24172d,0x392239,0x734241,0x452a3d,0x873842,0xe06b39,0x891d2f,0xff9632}
}
local function mix(a,b,f)
    local n=0
    for _=1,3 do
        n=n*256+floor(floor(a/65536)*(1-f)+floor(b/65536)*f)
        a,b=(a%65536)*256,(b%65536)*256
    end
    return n
end

function S.bell(x,y,s,lit)
    local function bar(u,v,w,h,c) rect(x+u*s,y+v*s,w*s,h*s,c) end
    local mid=lit and gold or 0xb97040
    local light=lit and cream or 0xf3b250
    bar(-2,-8,5,4,ink) bar(-1,-7,3,2,light)
    bar(-2,4,5,4,ink) bar(-1,5,3,2,mid)
    bar(-4,-5,9,10,ink) bar(-5,-3,11,8,ink) bar(-7,2,15,4,ink)
    bar(-3,-5,7,9,0x7d3c38) bar(-4,-3,9,7,0x7d3c38)
    bar(-3,-4,6,6,mid) bar(-4,-2,3,5,mid)
    bar(-2,-4,3,1,light) bar(-3,-2,1,3,light)
    bar(-5,2,11,1,mid) bar(-6,3,13,2,mid) bar(-5,3,9,1,light)
    bar(4,4,2,1,0xc05831)
end

local function crystal(x,y,h)
    for j=0,h do
        local w=math.min(4,floor((j+1)/2))
        rect(x-w,y-h+j,w+1,1,0x30a8da)
        rect(x+1,y-h+j,w,1,0x404ebc)
        rect(x-w,y-h+j,1,1,0x85ffff)
    end
    rect(x,y-h+5,1,h-6,0x92eaff)
end
local function fringe(x,y,d,k)
    if d==1 then
        for i=0,6 do
            local u,v=x+i*3-10,y+(k+i*i)%6
            local h=3+(k*i)%9
            rect(u,v,3,h,0x183835)
            rect(u,v,3,3,0x407549)
            rect(u,v,2,1,i%3==0 and 0x9ec949 or 0x669840)
            rect(u+1,v+h-2,2,2,0x528342)
        end
    elseif d==2 then
        crystal(x-4,y+2,9+k%4) crystal(x+2,y,13+k%6) crystal(x+7,y+3,8)
    else
        for i=-2,2 do
            rect(x+i*4-1,y-6,3,11,ink)
            rect(x+i*4,y-4,1,7,0xef4e27)
            rect(x+i*4,y+1,1,2,0xffce52)
        end
    end
end
local function pillar(x,y,p)
    oval(x+3,y+8,15,6,p[1])
    box(x-12,y-17,25,28,3,ink)
    rect(x-10,y-11,21,19,p[4])
    rect(x+5,y-10,6,18,p[1])
    for i=-7,6,5 do rect(x+i,y-8,2,14,p[1]) end
    for _,v in ipairs{y+4,y-13} do
        box(x-11,v,23,5,1,p[5])
        rect(x-10,v,20,1,p[6])
        rect(x-6,v+2,2,2,ink) rect(x+5,v+2,2,2,ink)
    end
    box(x-10,y-16,21,5,2,p[4])
    rect(x-8,y-16,16,1,p[6])
end

local function pavement(g,p)
    local seed=g.room.style*39
    for j=0,10 do
        local y=49+j*15
        for i=-1,13 do
            local x=9+i*24+(j%2)*12
            local k=(i*57+j*79+i*j*17+seed)%101
            local dist=math.sqrt(((x-150)/158)^2+((y-124)/98)^2)
            local f=math.max(0,.82-dist*.65+k/700)
            local c=mix(p[2],p[3],f)
            rect(x,y,24,15,mix(p[1],c,.32))
            box(x,y,23,14,1,c)
            rect(x+1,y,21,1,mix(c,p[3],.28))
            rect(x+1,y+13,21,1,mix(c,p[1],.3))
            rect(x+2+k%11,y+2+k%10,2+k%6,1,mix(c,p[3],.21))
            if k%4==0 then
                line(x+6,y,x+10,y+3,1,p[1]) rect(x+9,y+3,1,3,p[1])
            elseif k%7==0 then
                rect(x+8,y+7,2,2,p[1]) rect(x+10,y+9,4,1,p[1])
            end
        end
    end
    -- Moisture and heat gather in the seams along the walls.
    for i=1,38 do
        local x=21+(i*137+seed)%257
        local y=(i%2==0 and 58 or 187)+(i*37+seed)%15
        local w=4+(i*31)%12
        if g.s.depth==2 then
            local ripple=mix(p[7],p[8],.28)
            oval(x+6,y,w,3,mix(p[2],p[7],.52))
            rect(x,y-2,w,1,ripple)
            rect(x+7,y,3,1,ripple)
        elseif g.s.depth==3 then
            line(x,y,x+w/2,y+2,1,p[7])
            line(x+w/2,y+2,x+w,y-2,1,p[5])
            rect(x+2,y,3,1,p[6])
        elseif i%3==0 then
            for j=0,3 do
                local u=x+j*3
                rect(u,y+j%2,3,2,0x34604d)
                rect(u+1,y+j%2,2,1,0x649052)
            end
        end
    end
    local rune=mix(p[3],p[5],.32)
    for _,r in ipairs{33,36,45} do P.ring(160,129,r,r==33 and p[2] or rune) end
    for i=0,31 do
        local a=i*math.pi/16
        local l=i%4==0 and 6 or 2
        line(160+38*cos(a),129+38*sin(a),160+(38+l)*cos(a),129+(38+l)*sin(a),1,rune)
    end
    for i=-1,1,2 do
        for j=-1,1,2 do
            line(160+i*23,129,160,129+j*23,1,rune)
            line(160+i*19,129,160,129+j*19,1,p[2])
        end
    end
    rect(157,126,7,7,p[2]) rect(159,128,3,3,rune)
end

local lamps={{46,49},{274,49},{45,207},{275,207}}
function S.build(g)
    local d=g.s.depth
    local p=palettes[d]
    pavement(g,p)
    for _,a in ipairs(lamps) do
        for j=7,1,-1 do
            love.graphics.setColor(1,.55,.13,.028)
            love.graphics.ellipse('fill',a[1],a[2],j*8,j*6)
        end
    end
    rect(0,29,320,24,ink)
    for j=0,2 do
        for i=0,16 do
            local x,y=i*22-(j%2)*11,29+j*7
            box(x,y,21,7,1,p[4])
            rect(x+1,y,19,1,mix(p[3],p[4],.5))
            rect(x+1,y+6,19,1,p[1])
        end
    end
    for _,x in ipairs{0,304} do
        rect(x,29,16,196,ink)
        for y=35,209,14 do
            box(x+1,y,14,13,2,p[4]) rect(x+2,y+2,11,1,p[3])
        end
        rect(x+3,33,10,188,p[7])
        rect(x+4,33,1,188,p[8])
        for y=45,212,42 do
            rect(x,y,16,8,ink) rect(x,y,16,5,p[5])
            rect(x,y,16,1,p[6]) rect(x+7,y+2,2,2,p[6])
        end
    end
    for _,y in ipairs{50,208} do
        rect(16,y,288,3,ink) rect(16,y,288,1,p[5])
        for x=19,300,9 do rect(x,y,2,1,p[6]) end
    end
    rect(16,211,288,11,p[7])
    for x=17,300,16 do
        rect(x,213+x%7,10,1,p[8])
        rect(x+5,210,3,4,ink)
    end
    for _,x in ipairs{23,111,209,297} do
        pillar(x,46,p) pillar(x,219,p)
        fringe(x,43,d,x+g.room.id)
    end
    for _,x in ipairs{75,245} do
        if d==1 then
            rect(x-24,33,49,6,ink) rect(x-24,34,49,4,p[5]) rect(x-24,34,49,1,p[6])
            for i=-2,2 do rect(x+i*10,33,2,6,gold) end
        end
        rect(x-1,29,3,12,ink) rect(x,29,1,13,p[5])
        S.bell(x,44,1,false)
    end
    for _,a in ipairs(lamps) do
        local x,y=unpack(a)
        box(x-6,y-3,13,10,3,ink)
        rect(x-5,y-3,11,5,p[5]) rect(x-6,y-4,13,2,gold)
        rect(x-2,y+2,5,3,p[6])
    end
    for _,b in ipairs(g.room.blocks) do
        pillar(b.x,b.y,p)
        fringe(b.x,b.y-14,d,b.y)
    end
end

local function gate(g,d,id)
    local h=d%2==1
    local door=rooms.doors[d]
    local x,y=door[1],door[2]
    local dx,dy=(x-160)/138,(y-129)/73
    local function bar(side,offset,w,l,c)
        local u,v=x+dx*offset+dy*side,y+dy*offset+dx*side
        if h then rect(u-w/2,v-l/2,w,l,c) else rect(u-l/2,v-w/2,l,w,c) end
    end
    bar(0,10,39,26,ink)
    for i=-1,1,2 do
        bar(19*i,10,5,26,0x8e4a36)
        bar(18*i,9,1,24,gold)
        bar(19*i,0,8,6,ink) bar(19*i,0,6,4,0xb96839)
        bar(19*i,-1,4,1,cream)
    end
    if not g.clear then
        for i=-2,2 do bar(i*6,9,3,18,0x5c5263) bar(i*6,8,1,16,0xada0a2) end
        bar(0,7,35,4,0x773949) bar(0,6,35,1,0xe19358)
        bar(0,7,5,5,gold)
    else
        local room=g.map[id]
        local c=room.treasure and gold or room.boss and 0xff7783 or 0x6affe1
        if g.s.marks:sub(id,id)~='0' then c=0x7e8d9f end
        local off=floor(sin(g.t*5)*2)
        for i=-6,6 do bar(i,8-math.abs(i)+off,1,3,c) end
        bar(0,1+off,3,9,c)
        if room.boss then S.bell(x-dx*13,y-dy*12,1,true)
        elseif room.treasure and g.s.marks:sub(id,id)=='0' then S.chest(x-dx*12,y-dy*10) end
    end
end
function S.chest(x,y)
    box(x-10,y-7,21,16,2,ink)
    box(x-9,y-6,19,14,2,0xbc4e2e)
    rect(x-8,y-6,16,2,0xff9942)
    for _,i in ipairs{-7,5} do rect(x+i,y-6,3,14,gold) end
    rect(x-9,y-1,19,3,ink) rect(x-9,y,19,1,gold)
    rect(x-2,y-2,5,6,cream) rect(x,y,1,3,ink)
end
function S.animate(g)
    local t,d=g.t,g.s.depth
    local p=palettes[d]
    for i=1,30 do
        local x=i%2==1 and 6 or 311
        local y=37+(i*29+floor(t*19))%176
        rect(x+i%3,y,2,2+i%4,p[8])
        rect(17+(i*19+floor(t*18))%279,213+i%7,4,1,p[8])
    end
    for i,a in ipairs(lamps) do
        local x,y=a[1],a[2]-5
        for j=-4,4 do
            local h=8-math.abs(j)+floor(2*sin(t*16+i+j*.8))
            rect(x+j,y-h,1,h,0xee4e22)
            rect(x+j,y-h+2,1,h-1,0xffae22)
            if math.abs(j)<3 then rect(x+j,y-h+4,1,4,0xffffac) end
        end
        for j=1,3 do
            rect(x+sin(i+j+t*6)*4,y-8-(t*18+j*4)%11,1,2,gold)
        end
    end
    for i=1,18 do
        rect(19+(i*79+sin(t+i)*4)%280,54+(i*51-t*6)%149,1,1,d==1 and 0xa2c65a or p[8])
    end
    for dir,id in pairs(g.room.links) do gate(g,dir,id) end
    if g.clear and g.room.boss then
        local y=123+sin(t*3)*2
        rect(158,52,4,floor(y-52),ink) rect(159,52,1,floor(y-52),gold)
        oval(160,143,17,4,ink) S.bell(160,y,2,true)
    elseif g.room.treasure and not g.clear then S.chest(160,129) end
end

-- Sunset over the bell towers, framed by the dark forge arch.
function S.sky()
    for y=0,175,3 do rect(0,y,320,3,mix(0x171938,0xff8850,y/175)) end
    for i=1,60 do rect(i*73%320,i*i*7%102,1,1,cream) end
    oval(160,100,60,60,0xe87c55) oval(160,100,54,54,0xffb856)
    oval(160,100,49,49,0xffdf7c)
    for i=1,28 do
        local x,y=i*91%355-40,70+i*59%78
        rect(x,y,40+i%33,2,0xffb35d) rect(x+14,y-2,24,2,0xffb35d)
    end
    for k=1,3 do
        local c=({0xa44851,0x613451,0x302444})[k]
        for x=-20,320,14 do
            local y=104+k*17+floor(13*sin(x*.05+k)+8*sin(x*.21+k))
            rect(x,y,15,200-y,c)
            rect(x+2,y-4,9,4,c)
            if x%3==0 then
                rect(x+3,y-21,8,21,c) rect(x+5,y-28,4,8,c)
                rect(x+6,y-16,2,7,gold)
            end
        end
    end
    rect(0,189,320,51,ink)
    for _,x in ipairs{19,301} do
        rect(x-17,0,35,205,ink)
        for y=8,180,17 do
            box(x-15,y,31,16,2,0x2d233e)
            rect(x-13,y,26,1,0x664059)
        end
        for j=0,4 do
            local y=40-j*10
            rect(x-j*13,0,34+j*26,y,ink)
        end
        for j=0,2 do pillar(x,116+j*35,palettes[1]) end
    end
    for _,x in ipairs{58,262} do
        for y=0,87,6 do
            box(x-2,y,5,8,1,ink) rect(x-1,y,2,4,0xa55e40)
        end
        S.bell(x,99,2,true)
    end
end
return S
