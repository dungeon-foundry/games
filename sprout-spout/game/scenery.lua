local p = require 'pixel'
local oval, rect, box, line = p.oval, p.rect, p.box, p.line
local ink,gold=p.ink,p.gold
local S = {}
-- Four sky bands, two hills, four leaf shades, ground and glints.
local gardens={
    {0x59c9ee,0x88e2ff,0xa7f3ff,0xdefff6,0x5196b1,0x74c9a1,0x226958,0x269453,0x61c343,0xb3e94c,0x90d844,0xccf171},
    {0x5ca9fb,0x6acff0,0x83efda,0xc0fff0,0x5586ac,0x3ab4a2,0x165474,0x137f79,0x43c972,0xb6f07d,0x24adbd,0x76ecda},
    {0xff94a9,0xffbec4,0xffd9c6,0xfff0d7,0xa5749b,0xc88daf,0x8c426e,0xc54c83,0xff7daa,0xffc7cf,0x9aca78,0xe6e986},
    {0x4abde8,0x64e2fa,0xb2f7ff,0xfff4ce,0x48a5ba,0x62c5af,0x23627c,0x1d9882,0x6bc962,0xace852,0xffd283,0xffefa8},
    {0x937be5,0xc998ed,0xffb3bc,0xffdbac,0x595c9e,0x787abe,0x234c69,0x287a77,0x56b5a2,0x9aefd0,0x6fceb4,0xbcf4b4},
    {0xf78355,0xffa45a,0xffcb74,0xffea8c,0xb35154,0xda7550,0x803046,0xc3403e,0xfc6f30,0xffc339,0xe09b3f,0xffcc57},
    {0x5676c5,0x819ee0,0xafd9f4,0xe7fbfe,0x587dab,0x8399c8,0x3c4773,0x617cb6,0x9ccbee,0xfcfffe,0xb7e6fb,0xe7ffff},
    {0x202252,0x38316c,0x503b86,0x6f56a0,0x403875,0x77529f,0x22284b,0x264d6e,0x387494,0x65b3b0,0x36487b,0x5667a3},
    {0xa66be6,0xf591b8,0xffbda2,0xffeaca,0xcf7597,0xf0af87,0x494171,0x226d65,0x4ab47c,0xa9d942,0x71cb85,0xc0e690}
}

local function cloud(x,y)
    box(x-21,y-2,41,7,3,0x97e2f5)
    box(x-19,y-4,38,7,2,0xffffef)
    oval(x-10,y-4,6,5,0xffffef)
    oval(x,y-6,9,8,0xffffef)
    oval(x+9,y-3,6,5,0xffffef)
end

local function bush(x,y,r,t)
    oval(x,y,r,r,t[7])
    oval(x-r*.5,y,r*.65,r*.74,t[7])
    oval(x+r*.6,y,r*.63,r*.66,t[7])
    for i=-1,1 do
        local u,v=x+i*math.floor(r*.6),y-2+math.abs(i)*3
        local a=math.floor(r*(i==0 and .9 or .6))
        oval(u,v,a,a,t[8])
        oval(u,v-math.floor(a*.28),a-1,math.floor(a*.68),t[9])
        oval(u-1,v-math.floor(a*.7),math.floor(a*.6),math.floor(a*.28),t[10])
    end
end

local function blossom(x,y,c)
    rect(x-1,y-3,3,7,c)
    rect(x-3,y-1,7,3,c)
    rect(x-1,y-1,3,3,0xf57d38)
    rect(x-1,y-1,2,2,0xffdb40)
end

local function windmill(x,y)
    box(x-10,y-4,21,32,1,0x416575)
    box(x-8,y-7,17,34,2,0xffe6ae)
    rect(x+4,y-5,5,33,0xe68c66)
    for i=0,10 do
        rect(x-2-i,y-13+i,5+i*2,2,0x994556)
        rect(x-1-i,y-13+i,3+i*2,1,0xfa6b4f)
    end
    box(x-4,y+12,7,10,1,0x674557)
    rect(x-8,y+8,19,2,0xa75753)
    for i=0,3 do
        local a=i*math.pi/2+.49
        local u,v=math.cos(a),math.sin(a)
        line(x,y,x+16*u,y+16*v,2,0x98534c)
        line(x+6*u-2,y+6*v-2,x+15*u-2,y+15*v-2,5,0xdd975d)
        line(x+6*u-1,y+6*v-2,x+15*u-1,y+15*v-2,4,0xfff9d8)
    end
    oval(x,y,3,3,0x894958)
    oval(x,y,2,2,0xffbd54)
end

local function peaks(t)
    for x=75,280,52 do
        local y=x%9+3
        for i=0,48 do
            rect(x-i,y+i,2*i+1,1,i<11 and 0xfff3e5 or t[6])
            rect(x,y+i,i+1,1,i<9 and 0xb9dbff or t[5])
        end
    end
end

local function landmark(world,x)
    if world==1 then windmill(x,24)
    elseif world==2 then
        rect(x,10,2,30,ink)
        for i=0,21 do
            rect(x-i,14+i,i,1,i%10<6 and 0xfff5c5 or 0xff8054)
            rect(x+3,17+i,math.floor(i*.65),1,0xffffff)
        end
        box(x-22,37,43,9,4,0x7d4255)
        rect(x-20,38,38,3,0xf8924c)
    elseif world==3 then
        for i=0,2 do
            local y=12+i*11
            rect(x-6-i,y,13+i*2,15,0x87314b)
            rect(x-3-i,y,7+i*2,14,0xffdb97)
            for k=0,6 do rect(x-2*k-i,y+k,1+4*k+2*i,1,0x423358) end
            rect(x-12-i,y+7,25+i*2,2,0xe95754)
        end
        oval(x,10,2,2,gold)
    elseif world==4 then
        box(x-7,17,15,32,1,0x915465)
        rect(x-6,17,12,32,p.paper)
        rect(x-6,28,12,7,0xef5447)
        box(x-7,10,15,10,2,ink)
        rect(x-4,12,9,6,gold)
        rect(x-9,19,19,2,ink)
        for i=0,6 do rect(x-i,4+i,2*i+1,1,0xf35c44) end
    elseif world==9 then
        local flags={0xd82a64,0x346ced,0xffce2b,0x46c796}
        for j=-4,4 do
            local u,y=160+j*14,17-j*j
            line(u-7,y+j,u+7,y-j,2,ink)
            for k=0,9 do
                local r=5-math.floor(k/2)
                rect(u-r,y+2+k,2*r+1,1,flags[j%4+1])
            end
        end
        oval(160,20,11,11,0x913764)
        oval(160,20,10,10,ink)
        p.star(160,20,true)
    elseif world==6 or world==7 then
        rect(x+9,11,5,17,0x7c4349)
        rect(x-14,22,29,25,0x98404d)
        rect(x-12,22,25,23,0xdd4d3e)
        rect(x-5,33,11,15,0x7b3949)
        rect(x-2,24,5,5,0xffdd6c)
        for i=0,17 do
            rect(x-i,7+i,2*i+1,3,world==7 and 0xffffff or 0x603953)
            if i>=4 then rect(x-i+4,10+i,2*i-7,2,0xc73c42) end
        end
    end
end

local function landscape(b)
    local world=b.world
    local t=gardens[world]
    local rng=love.math.newRandomGenerator(world*397)
    local function random(a,z) return rng:random(a,z) end
    for i=1,4 do rect(0,(i-1)*15,320,15,t[i]) end
    if world==8 then
        for i=1,40 do
            local x,y=random(94,222),random(2,38)
            if i%7==0 then p.spark(x,y,0xfffbc3) else rect(x,y,1,1,p.paper) end
        end
        oval(166,20,16,16,0xfff5a1)
        oval(172,15,13,13,t[1])
    else
        oval(135,22,18,18,0xfff497)
        oval(135,22,15,15,0xffdd59)
        cloud(104,17) cloud(201,29) cloud(257,12)
    end
    for x=0,320,43 do
        oval(x,65,41,random(21,35),t[5])
        oval(x+18,75,47,random(20,36),t[6])
    end
    if world==5 or world==7 then peaks(t) end
    landmark(world,171)
    rect(0,68,320,172,t[11])
    for x=-4,328,18 do bush(x,random(54,63),random(11,17),t) end
    for y=76,193,9 do
        for j=1,30 do
            local x,v=random(1,317),y+random(1,5)
            rect(x,v,random(3,10),2,t[12])
            rect(x+2,v-1,3,1,t[12])
            rect(x-2,v+2,4,1,t[9])
        end
    end
    for _,x in ipairs{0,279} do
        if world==2 then
            for i=1,6 do
                local u,v=x+random(1,38),60+i*20
                oval(u,v,10,5,t[7])
                oval(u,v-1,10,4,t[9])
                line(u,v-2,u+10,v,2,t[11])
                if i%2==0 then blossom(u-2,v-5,0xff7e9f) end
            end
        elseif world==4 then
            for j=0,2 do
                rect(x+6*j,64+j*6,42-j*6,6,j==2 and 0xfff6dc or 0x5edcdd)
            end
            for j=1,7 do
                local u,v=x+random(1,38),random(96,179)
                oval(u,v,4,2,0xe78b55)
                oval(u,v-1,3,2,p.paper)
                rect(u-1,v-2,2,2,0xff9a87)
            end
        else
            rect(x,80,42,5,0x995245)
            rect(x,80,42,2,0xffcf78)
            for i=0,2 do
                local u=x+6+13*i
                box(u,71,9,21,3,0xa95943)
                box(u+1,70,7,20,3,0xffca72)
                rect(u+2,73,2,15,0xffefa0)
                rect(u+3,80,2,2,0xc5784e)
            end
        end
    end
    for _,x in ipairs{0,318} do
        rect(x-7,23,15,65,0x7d4942)
        rect(x-4,23,6,66,0xbb6a43)
        bush(x,19,38,t)
        bush(x+random(-5,5),43,24,t)
        for j=1,10 do blossom(x+random(-27,27),random(31,53),0xffb7ac) end
        bush(x,95,11,t)
        bush(x,150,13,t)
        for j=1,(world==2 or world==4) and 0 or 12 do
            local u,v=x+random(-38,38),random(92,184)
            if world==7 then p.spark(u,v,0xffffff)
            elseif world==8 then
                oval(u,v,4,4,t[9]) oval(u,v,2,2,gold) rect(u,v-1,2,2,p.paper)
            elseif world==6 then
                oval(u,v,5,4,t[7]) oval(u,v,4,3,0xff722d) rect(u,v-5,2,3,0x668645)
            else
                rect(u,v,1,5,t[7])
                blossom(u,v,j%2==1 and 0xffffff or 0xff6270)
            end
        end
    end
    rect(0,195,320,45,0x0e707a)
    rect(0,199,320,41,0x20adb1)
    for x=0,320,12 do
        local y=random(190,195)
        oval(x,y,12,6,0x814247)
        oval(x,y-4,12,6,0xbf7742)
        oval(x,y-7,12,6,t[8])
        oval(x,y-10,12,7,t[10])
    end
    for j=1,90 do
        rect(random(0,319),random(202,239),random(3,15),1,j%3==0 and 0xb6fff0 or 0x49dee1)
    end
    for x=0,320,319 do
        bush(x,202,18,t)
        blossom(x==0 and 7 or 311,196,0xff625d)
    end
end

local function rock(x,y,r)
    oval(x,y+5,r,r-5,0xa95637)
    box(x-r,y-r+3,2*r+1,2*r-2,5,ink)
    box(x-r+1,y-r+4,2*r-1,2*r-5,5,0x645473)
    box(x-r+2,y-r+4,2*r-3,2*r-8,4,0x9587a2)
    box(x-r+3,y-r+4,r+2,r-2,3,0xc1bad0)
    rect(x-r+6,y-r+5,4,2,0xffedd7)
    line(x+3,y+1,x+6,y-2,1,0x645473)
    line(x+6,y-2,x+8,y-2,1,0x645473)
    rect(x-4,y+r-1,3,1,0x423e60)
end

-- A handful of moving pixels between the two signs.
function S.air(world,time)
    local x=201+math.floor(math.cos(time*1.3)*10)
    local y=16+math.floor(math.sin(time*2.7)*6)
    if world==7 or world==8 or world==3 or world==9 then
        for i=1,9 do
            local u=112+(i*29+math.sin(i+time)*4)%100
            local v=(i*17+time*8)%40
            if world==9 then rect(u,v,2,2,i%2==0 and gold or p.paper)
            elseif world==3 then rect(u,v,3,2,0xff5d89)
            elseif world==7 then rect(u,v,2,2,0xffffff)
            elseif math.sin(time*3+i)>.2 then p.spark(u,v,p.paper) end
        end
    else
        oval(x,y-3,3,math.sin(time*27)>0 and 4 or 2,0xffffff)
        oval(x,y,5,3,ink)
        oval(x,y,4,2,gold)
        rect(x,y-2,2,5,ink)
        rect(x-3,y-1,1,2,ink)
        rect(x+5,y,2,1,ink)
    end
end

function S.draw(b,l)
    landscape(b)
    local x,y,w,h,s=l.x,l.y,l.w,l.h,l.s
    box(x-6,y-5,w+12,h+14,6,ink)
    box(x-5,y-4,w+10,h+11,5,0x783c39)
    box(x-5,y-4,w+10,h+9,4,0xd78142)
    box(x-4,y-4,w+8,h+7,3,0xffc167)
    box(x-2,y-2,w+4,h+4,2,0x8e4737)
    local rng=love.math.newRandomGenerator(721)
    for row=1,b.h do
        for col=1,b.w do
            local i=(row-1)*b.w+col
            local u,v=x+(col-1)*s,y+(row-1)*s
            local soil=(row+col)%2==0 and 0xe7a15f or 0xf0af6b
            box(u,v,s,s,3,0xba663f)
            box(u+1,v+1,s-2,s-4,2,0xffd787)
            box(u+1,v+3,s-2,s-6,2,soil)
            for _=1,math.floor(s/6) do
                local a,c=u+rng:random(4,s-6),v+rng:random(5,s-7)
                rect(a,c,2,1,0xd4874e)
                rect(a,c+1,2,1,0xffcc79)
            end
            if b.rocks[i] then rock(u+s/2,v+s/2,math.floor(s*.37)) end
        end
    end
    for _,u in ipairs{x-3,x+w+2} do
        for _,v in ipairs{y-2,y+h+2} do
            oval(u,v,2,2,0x894239)
            rect(u-1,v-1,2,2,0xffe7a4)
        end
    end
end
return S
