local p = require 'pixel'
local oval, rect, box, line = p.oval, p.rect, p.box, p.line
local ink, cream = p.ink, 0xffe6ad
local brown, fur, sun = 0x803c37, 0xc36a3c, 0xf59a4f

local function paw(x,y)
    oval(x,y,5,5,ink)
    oval(x,y,4,4,brown)
    oval(x,y-1,4,3,fur)
    rect(x-2,y-3,3,1,sun)
    rect(x-2,y+2,1,2,brown)
    rect(x+1,y+2,1,2,brown)
end

local function leaf(x,y,d)
    oval(x+5*d,y-3,6,4,ink)
    line(x,y,x+10*d,y-7,1,ink)
    oval(x+5*d,y-3,5,3,0x25985b)
    line(x+2*d,y-3,x+9*d,y-6,2,0xa4ec48)
    line(x+d,y,x+6*d,y-3,1,0x175e4b)
end

local function otter(x,y,face)
    local cheer=face=='cheer'
    -- A paddle tail, overalls, belly and a knotted scarf.
    oval(x-10,y+16,13,6,ink)
    oval(x-10,y+15,12,4,brown)
    oval(x-15,y+14,6,2,fur)
    oval(x,y+12,14,14,ink)
    oval(x,y+12,12,13,brown)
    oval(x+1,y+11,11,12,fur)
    oval(x+2,y+13,8,10,cream)
    oval(x-7,y+23,6,3,ink)
    oval(x+8,y+23,6,3,ink)
    oval(x-7,y+22,5,2,brown)
    oval(x+8,y+22,5,2,brown)
    line(x-9,y+8,x-15,y+11,4,ink)
    line(x-9,y+8,x-14,y+11,2,0xff4843)
    oval(x,y+7,12,4,ink)
    oval(x,y+7,11,3,0xd73049)
    rect(x-8,y+6,17,2,0xff7250)
    rect(x+1,y+9,4,2,p.gold)
    for d=-1,1,2 do
        if cheer then
            line(x+d*10-3,y+10,x+d*20-3,y-2,7,ink)
            line(x+d*10-2,y+10,x+d*20-2,y-2,5,fur)
        end
        oval(x+d*14,y-19,6,6,ink)
        oval(x+d*14,y-19,5,5,fur)
        oval(x+d*14,y-18,3,4,brown)
        oval(x+d*14,y-18,2,2,0xff9b79)
    end
    oval(x,y-9,19,17,ink)
    oval(x,y-5,20,13,ink)
    oval(x,y-6,19,13,brown)
    oval(x,y-10,18,15,sun)
    oval(x,y-8,18,15,fur)
    oval(x,y-5,19,10,fur)
    -- Cream cheeks and muzzle.
    oval(x+1,y-2,15,9,0xf5b96e)
    oval(x+1,y-3,15,8,cream)
    oval(x+1,y-5,8,6,cream)
    for d=-1,1,2 do
        local u=x+2+9*d
        rect(u-2,y-16,4,1,brown)
        if face=='blink' then rect(u-2,y-9,5,2,ink)
        elseif cheer then
            line(u-3,y-10,u,y-13,2,ink)
            line(u,y-13,u+2,y-10,2,ink)
        else
            box(u-2,y-13,5,7,1,ink)
            rect(u-1,y-12,2,2,0xffffff)
            rect(u+1,y-8,1,1,0x5782a0)
        end
        oval(u+d*3,y-4,3,2,0xff8c77)
        rect(x+16*d-3,y-4,7,1,brown)
        line(x+16*d,y-2,x+20*d,y,1,brown)
    end
    if face=='pour' then
        oval(x+2,y+1,3,3,ink)
        oval(x+2,y+2,2,1,0xfb7183)
    else
        local h=cheer and 4 or 3
        oval(x+2,y,h+1,h,ink)
        oval(x+2,y+2,h-1,1,0xf76371)
        rect(x+1,y-2,2,2,0xffffff)
    end
    oval(x-1,y-4,4,2,0xfff6d5)
    oval(x+5,y-4,4,2,0xfff6d5)
    box(x-1,y-8,7,4,1,ink)
    rect(x+1,y-5,3,2,ink)
    rect(x,y-7,3,1,0x8691a3)
    if cheer then
        paw(x-20,y-3) paw(x+20,y-3)
    else
        paw(x-8,y+12) paw(x+11,y+10)
    end
    leaf(x-4,y-24,-1)
    line(x-4,y-25,x+1,y-30,2,ink)
    oval(x+2,y-30,5,3,ink)
    oval(x+2,y-30,4,2,0x55c944)
    rect(x,y-32,4,1,0xdcfc62)
end

local pink = {0xaf295c,0xfe5071,0xff91a1}
local petals = {pink,{0xb44628,0xff8a30,0xffc948},{0x683784,0xbf66ea,0xf3b5ff},
                {0x256894,0x31cfe3,0x9dffff},{0x61358f,0x7d8bff,0xd3c2ff},
                {0xb82e48,0xff592d,0xffb846},{0x357bb4,0xa8efff,0xffffff},
                {0x90239c,0xec57cd,0xffbbe0},{0xd4742a,0xffe8a4,0xfffffb}}
local function pot(x,y)
    box(x-13,y+8,27,17,3,ink)
    box(x-11,y+9,23,15,2,0x993c46)
    box(x-10,y+10,19,12,1,0xe15c3e)
    rect(x-9,y+11,3,9,0xff9451)
    box(x-16,y+5,33,8,2,ink)
    box(x-15,y+6,31,5,1,0xd24c37)
    rect(x-14,y+6,27,3,0xff9242)
    rect(x-12,y+6,6,1,0xffdb79)
    rect(x-1,y+16,5,3,0xfff0a3)
    rect(x,y+15,3,5,0xfff0a3)
    rect(x+1,y+17,1,1,0xe45734)
end

local function flower(x,y,face,world)
    local colors=petals[(world-1)%#petals+1]
    rect(x-2,y-13,5,20,ink)
    rect(x-1,y-12,2,19,0x66cc4b)
    leaf(x-1,y+5,-1) leaf(x+1,y+4,1)
    pot(x,y)
    if face=='sleep' then
        line(x,y-8,x-6,y-16,4,ink)
        oval(x-4,y-11,13,12,ink)
        oval(x-4,y-11,12,11,colors[1])
        oval(x-4,y-13,11,9,colors[2])
        oval(x-7,y-18,5,3,colors[3])
        rect(x-9,y-20,4,1,0xffebcc)
        for i=-1,1,2 do
            local u=x-4+i*5
            rect(u-2,y-11,5,1,ink)
            rect(u-1,y-10,3,1,ink)
            rect(u+i*2,y-12,1,1,ink)
            rect(u+i*2-2,y-8,4,2,0xffab88)
        end
        oval(x-4,y-7,1,1,ink)
        leaf(x-3,y+1,-1)
        leaf(x-3,y+1,1)
        return
    end
    local radius=face=='open' and 8 or 13
    y=y-15
    for layer=0,3 do
        for j=0,7 do
            local a=j*math.pi/4
            local u,v=x+math.cos(a)*radius,y+math.sin(a)*radius
            if layer==3 then oval(u-1,v-3,3,2,colors[3])
            else oval(u,v-layer,8-layer,8-layer,layer==0 and ink or colors[layer]) end
        end
    end
    oval(x,y,13,13,ink)
    oval(x,y,12,12,0xff972d)
    oval(x,y-1,11,11,0xffdf44)
    oval(x-4,y-8,4,2,0xfff88f)
    for d=-1,1,2 do
        local u=x+d*5
        if world==9 and face=='smile' then
            oval(u-1,y-4,2,2,0xcd2b49)
            oval(u+2,y-4,2,2,0xcd2b49)
            for i=0,3 do rect(u-3+i,y-3+i,8-2*i,1,0xcd2b49) end
        elseif face=='wink' and d==1 then
            line(u+2,y-5,u-2,y-3,2,ink)
            line(u-2,y-3,u+2,y-1,2,ink)
        else
            oval(u,y-3,4,5,ink)
            oval(u,y-3,3,4,0xffffff)
            oval(u-d,y-3,2,3,ink)
            rect(u-d,y-5,1,1,0xffffff)
        end
        oval(u+3*d,y+3,2,1,0xff7959)
    end
    box(x-5,y+2,11,6,2,ink)
    rect(x-4,y+2,9,2,ink)
    rect(x-3,y+2,3,2,0xffffff)
    rect(x+1,y+2,2,2,0xffffff)
    if world==9 or world%3==2 then
        rect(x-3,y+3,3,3,0xffffff)
        rect(x+1,y+3,2,3,0xffffff)
        oval(x,y+1,2,1,0xff6830)
    elseif world%3==0 then
        for d=-1,1,2 do
            oval(x+d*5,y+3,4,2,ink)
            line(x+d*7,y+3,x+d*10,y,1,ink)
        end
        rect(x-1,y+6,3,2,0xff6272)
    else
        box(x-1,y+6,6,5,1,ink)
        box(x,y+6,4,4,1,0xff6280)
        rect(x+2,y+6,1,2,0xbe3053)
    end
end

local F = {}
local poses={'idle','blink','pour','cheer','sleep','smile','wink','open'}
local quads={}
function F.load()
    F.sheet=love.graphics.newCanvas(56*#poses,64)
    for i,name in ipairs(poses) do
        quads[name]=love.graphics.newQuad((i-1)*56,0,56,64,F.sheet:getDimensions())
    end
end
function F.paint(world)
    p.bake(F.sheet,function()
        for i,name in ipairs(poses) do
            local draw=i<=4 and otter or flower
            draw((i-1)*56+27,37,name,world)
        end
    end)
end
function F.draw(name,x,y)
    love.graphics.setColor(1,1,1)
    love.graphics.draw(F.sheet,quads[name],math.floor(x+.5)-27,math.floor(y+.5)-37)
end
return F
