local I = require "ink"
local Peak = require "peak"
local rect,oval,round,line,poly = I.rect,I.oval,I.round,I.line,I.poly
local floor=math.floor

local edge,base,brown,crust,bake,honey,butter,flour =
    0x28162b,0x732f32,0xad4327,0xd66726,0xf68f2e,0xffbb4a,0xffdf82,0xfff6bd

local function rim(x,y,w)
    rect(x+5,y-1,w-10,1,edge)
    rect(x+4,y,w-8,2,butter)
    rect(x+5,y,w-11,1,flour)
    rect(x+7,y+1,math.min(13,w-14),1,flour)
    rect(x+w-13,y+1,4,1,flour)
    line(x+4,y,x+1,y+3,butter)
    line(x+w-5,y,x+w-2,y+3,honey)
end

local function speck(x,y)
    rect(x,y,3,2,crust)
    rect(x,y,2,1,brown)
    rect(x+1,y+2,2,1,honey)
end

local function baguette(x,y,w,thin)
    local h=thin and 10 or 18
    round(x-2,y-1,w+4,h+4,h/2+1,edge)
    round(x-1,y,w+2,h+2,h/2,base)
    round(x,y,w,h,h/2,brown)
    round(x+1,y,w-2,h-2,h/2-1,crust)
    round(x+1,y,w-3,h-5,h/2-2,bake)
    round(x+3,y,w-7,thin and 3 or 9,3,honey)
    if thin then
        for u=x+8,x+w-5,10 do
            line(u+2,y+2,u-2,y+7,crust,2)
            line(u,y+2,u-3,y+5,butter)
        end
    else
        for u=x+9,x+w-14,18 do
            poly({u,y+3,u+10,y+2,u+7,y+8,u-4,y+12,u,y+8},crust)
            poly({u,y+3,u+8,y+2,u+5,y+7,u-4,y+11},butter)
            line(u,y+3,u+6,y+3,flour,2)
            line(u+6,y+7,u-1,y+11,brown)
            rect(u+9,y+8,2,1,butter)
            rect(u+10,y+7,2,1,flour)
            speck(u+6,y+12)
            rect(u+12,y+4,2,1,bake)
        end
        line(x+3,y+5,x+1,y+9,butter)
        rect(x+w-7,y+9,3,2,honey)
        rect(x+8,y+15,7,1,bake)
    end
    local inset=thin and 0 or 3
    rim(x+inset,y,w-2*inset)
end

local function roll(x,y,w,swirl)
    local cx=x+floor(w/2)
    local h=swirl and 24 or 23
    round(x-2,y-1,w+4,h+4,11,edge)
    round(x,y,w,h+1,10,base)
    round(x,y,w,h-1,10,brown)
    round(x+1,y,w-3,h-3,9,crust)
    round(x+2,y,w-5,h-6,8,bake)
    round(x+4,y,w-11,h-10,6,honey)
    if swirl then
        local cy=y+11
        for _,pass in ipairs{{2,base,3},{0,brown,3},{-1,butter,2}} do
            for j=0,64 do
                local a=j*.18-2
                local r=1+j*.14
                rect(cx+1.6*r*math.cos(a),cy+r*math.sin(a)+pass[1],pass[3],pass[3],pass[2])
            end
        end
        rect(cx-12,y+8,3,2,flour)
        rect(cx+2,y+4,5,2,flour)
        speck(cx-13,y+16)
    else
        -- A split down the round crown, with little sesame seeds.
        oval(cx-6,y+9,10,7,0xffcb5b)
        oval(cx+7,y+9,8,7,0xffb039)
        poly({cx-4,y+2,cx+4,y+2,cx+2,y+8,cx-3,y+15,cx-2,y+8},crust)
        poly({cx-3,y+2,cx+2,y+2,cx,y+8,cx-4,y+13},butter)
        line(cx-2,y+3,cx-2,y+7,flour,2)
        line(x+6,y+4,x+2,y+9,butter,2)
        for _,seed in ipairs{{-11,7},{-7,5},{6,5},{10,8},{5,11},{-9,12}} do
            local u,v=cx+seed[1],y+seed[2]
            rect(u,v,2,2,bake)
            rect(u,v,2,1,flour)
            rect(u+1,v-1,1,1,flour)
        end
        speck(cx-5,y+16)
        speck(cx+9,y+14)
        rect(cx+1,y+16,4,1,honey)
    end
    rim(x+4,y,w-8)
end

local function toast(x,y,w)
    -- Lobed top, sliced crumb, and two ridged walls for kicking off.
    local function slice(d,h,c)
        round(x+d-2,y+d,w+4-2*d,22-d,math.max(3,10-d),c)
        round(x+2+d,y+11,w-4-2*d,h-11-d,math.max(2,7-d),c)
    end
    slice(-2,49,edge)
    slice(0,49,base)
    slice(0,46,brown)
    slice(1,45,crust)
    slice(2,43,bake)
    slice(4,44,0xd35d28)
    slice(5,43,0xf9a843)
    slice(6,42,0xffd074)
    round(x+9,y+6,w-19,32,5,0xffdc86)
    round(x+10,y+11,w-20,25,5,0xfcc46a)
    round(x+13,y+13,w-26,21,5,0xf6b05e)
    round(x+6,y+6,w-13,11,5,0xffe7a2)
    line(x+2,y+6,x+6,y+2,butter,2)
    rect(x+2,y+9,1,7,flour)
    for i=1,16 do
        local u,v=x+10+((i*37+i*i*11)%(w-23)),y+8+(i*19+floor(i*i/3))%29
        local size=(i%4==0) and 2 or 1
        oval(u,v+1,size,1,0xffdc83)
        oval(u,v,size,1,0xf5a859)
        rect(u-1,v-1,size,1,i%3==0 and 0xdb8042 or 0xee9946)
    end
    for _,a in ipairs{x+3,x+w-5} do
        rect(a,y+20,2,19,honey)
        for j=0,2 do
            rect(a-1,y+22+j*7,3,1,butter)
            rect(a-1,y+23+j*7,2,1,crust)
        end
    end
    rect(x+10,y+42,11,1,bake)
    rect(x+w-20,y+44,8,1,crust)
    rim(x+2,y,w-4)
end

local function waffle(x,y,w)
    -- The plate and the running syrup are behind the animated face.
    local cx=x+w/2
    oval(cx,y+53,78,10,edge)
    oval(cx,y+52,76,9,0x4e598a)
    oval(cx,y+51,76,8,0x7bb4cf)
    oval(cx,y+50,76,7,0xffefcb)
    oval(cx,y+50,70,5,0xb28b90)
    rect(cx-48,y+58,46,1,0xc1ebed)
    round(x-3,y-2,w+6,56,14,edge)
    round(x-1,y,w+2,53,13,base)
    round(x,y,w,51,12,brown)
    round(x+1,y,w-2,49,11,crust)
    round(x+2,y+1,w-4,46,11,honey)
    for j=0,2 do
        for i=0,8 do
            local u,v=x+5+i*14,y+4+j*14
            round(u-1,v,13,13,3,butter)
            round(u,v+1,11,10,2,crust)
            round(u+1,v+2,9,7,2,brown)
            round(u+1,v+4,9,6,2,bake)
            rect(u+2,v+5,7,4,0xffaf3d)
            rect(u+1,v-1,8,1,flour)
        end
    end
    for j=1,5 do
        local u=x+({1,12,39,99,113})[j]
        local d=({21,36,13,17,31})[j]
        round(u,y+1,10,d,5,base)
        round(u,y+1,9,d-2,4,0xb23b21)
        round(u+1,y+1,7,d-5,3,0xe55720)
        rect(u+2,y+d-11,2,4,0xff9641)
        rect(u+2,y+d-6,2,1,butter)
    end
    round(x+3,y,w-7,9,4,0xb13c21)
    round(x+4,y,w-9,6,3,0xeb6023)
    rect(x+12,y+3,22,1,honey)
    rect(x+64,y+3,14,1,honey)
    rim(x+4,y,w-8)
end

local function blanket(y)
    rect(0,y-1,320,36,edge)
    for j=0,4 do
        for i=-1,32 do
            local c=({0xf9d3a0,0xe7806b,0xb83f50})[1+i%2+j%2]
            if j>=2 then c=I.mix(c,0x59203b,.28) end
            rect(i*10,y+j*7,10,7,c)
            rect(i*10,y+j*7,1,7,I.mix(c,0x732744,.26))
            rect(i*10,y+j*7,10,1,I.mix(c,0xffdb94,.24))
        end
    end
    rect(0,y,320,1,0xffdfac)
    rect(0,y+14,320,2,0x76283f)
    for u=0,320,10 do
        oval(u+4,y+15,5,4,0x87283d)
        oval(u+4,y+14,5,3,0xffdda1)
        rect(u+3,y+15,3,1,0xcc715a)
    end
end

return function()
    for _,p in ipairs(Peak.ledges) do
        local x,y,w,k=p.x,p.y,p.w,p.kind
        if k=="blanket" then blanket(y)
        elseif k=="waffle" then waffle(x,y,w)
        elseif k=="toast" then toast(x,y,w)
        elseif k=="baguette" or k=="stick" then baguette(x,y,w,k=="stick")
        else roll(x,y,w,k=="swirl") end
    end
end
