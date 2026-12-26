local I = require "ink"
local rect,round,oval,line=I.rect,I.round,I.oval,I.line
local ink,shadow,blue,sky,ice,cream,pink,rose =
    0x11142e,0x2451a6,0x318eeb,0x62d5ff,0xd0ffff,0xfff0cc,0xffac99,0xd26079

local function pat(x,y)
    round(x,y,14,9,2,ink)
    rect(x+1,y+2,12,6,0xff9f25)
    rect(x+1,y+1,11,6,0xffeb4e)
    rect(x+1,y+1,10,3,0xfffdac)
    rect(x+2,y+1,6,1,0xffffff)
    rect(x+11,y+2,2,3,0xffca33)
    rect(x+2,y+5,3,1,0xfffa88)
end

local function paw(x,y,w)
    round(x-1,y-1,w+2,5,2,ink)
    round(x,y,w,3,1,rose)
    rect(x,y,w-1,2,pink)
    rect(x+1,y,2,1,cream)
end

local function tail(x,y,up,running)
    for k=1,2 do
        local c,n= k==1 and ink or pink, k==1 and 3 or 1
        local u,v=x+k-2,y+k-2
        local h=up and 4 or 0
        local bend=running and -3 or 3
        line(u,v,u-5,v+bend,c,n)
        line(u-5,v+bend,u-9,v+bend,c,n)
        line(u-9,v+bend,u-12,v-1-h,c,n)
        line(u-12,v-1-h,u-12,v-5-h,c,n)
        line(u-12,v-5-h,u-10,v-7-h,c,n)
        line(u-10,v-7-h,u-8,v-7-h,c,n)
        line(u-8,v-7-h,u-7,v-5-h,c,n)
    end
end

local function mouse(pose)
    local run=pose:sub(1,3)=="run"
    local low=pose=="land" or pose=="run2" or pose=="run4"
    local leap,fall,wall=pose=="leap",pose=="fall",pose=="wall"
    local happy=pose=="cheer" or pose=="toss"
    local x=run and 25 or wall and 21 or 24
    local y=low and 27 or leap and 22 or fall and 23 or 24
    local lifted=pose=="flick" or leap or pose=="run3" or pose=="cheer"
    tail(x-7,32,lifted,run or fall)
    -- Far ear and hind feet, then the round blue coat and scarf.
    oval(x,y-6,5,6,ink)
    oval(x,y-6,4,5,blue)
    oval(x,y-7,3,3,pink)
    local stride=pose=="run1" or leap or pose=="float"
    local hip=low and 33 or leap and 29 or 31
    line(x-4,hip,x-(stride and 11 or 6),stride and 33 or 35,ink,4)
    line(x-3,hip,x-(stride and 10 or 5),stride and 33 or 35,blue,2)
    paw(x-(stride and 13 or 7),stride and 33 or 36,6)
    oval(x-2,hip,8,6,ink)
    oval(x-2,hip,7,5,shadow)
    oval(x-2,hip-1,6,5,blue)
    oval(x+1,hip+1,4,3,ice)
    if pose=="run3" then paw(x-11,34,5)
    else paw(x+(stride and 3 or 0),leap and 33 or 36,5) end
    if run or leap or fall then
        local dy=fall and -4 or pose=="run3" and 2 or 0
        line(x-6,y+4,x-14,y+3+dy,ink,4)
        line(x-6,y+5,x-14,y+4+dy,0xeb4858,2)
    end
    round(x-8,y+4,14,5,2,ink)
    round(x-7,y+5,12,3,1,0xe84450)
    rect(x-5,y+5,7,1,0xff9a62)

    -- Muzzle, eyebrow and a single white catchlight.
    oval(x,y-1,9,8,ink)
    oval(x,y-1,8,7,blue)
    oval(x+1,y-3,6,5,sky)
    rect(x-2,y-7,5,1,ice)
    oval(x+6,y+1,6,4,ink)
    oval(x+5,y,6,4,sky)
    oval(x+6,y+2,5,2,cream)
    rect(x+7,y+1,4,1,cream)
    oval(x+11,y,2,1,ink)
    rect(x+11,y-1,1,1,pink)
    rect(x-1,y+1,4,2,rose)
    rect(x,y+1,3,1,pink)
    if pose=="blink" or pose=="land" or happy then
        line(x+3,y-2,x+5,y-4,ink)
        line(x+5,y-4,x+7,y-2,ink)
    else
        oval(x+5,y-3,2,3,ink)
        rect(x+4,y-5,2,2,0xffffff)
        rect(x+6,y-2,1,1,0x4777ac)
    end
    if fall then rect(x+6,y+2,2,2,ink)
    else rect(x+5,y+3,3,1,ink) rect(x+8,y+2,1,1,ink) end
    line(x+1,y+2,x-3,y+1,cream)
    line(x+1,y+3,x-3,y+4,cream)

    local u,v=x-7,y-6-(lifted and 2 or 0)
    oval(u,v,6,7,ink)
    oval(u,v,5,6,blue)
    oval(u,v-1,5,5,sky)
    rect(u-2,v-5,4,1,ice)
    oval(u,v,4,4,shadow)
    oval(u,v,3,4,rose)
    oval(u,v,3,3,pink)
    rect(u-1,v-2,2,1,cream)
    rect(u+2,v+2,2,2,sky)
    if pose=="toss" then
        paw(x-12,y+1,4)
        paw(x+10,y-6,4)
    elseif happy then
        paw(x-11,y+3,4)
        paw(x+7,y+5,4)
    else
        -- The pat is held above the nose. Let it lag by a pixel in the air.
        local px=x+(wall and -4 or 0)
        local py=y-17-(fall and 2 or pose=="float" and 1 or 0)
        line(x-5,y+4,px-3,py+9,shadow,3)
        line(x-5,y+3,px-3,py+10,sky,2)
        pat(px,py)
        paw(px+9,py+7,3)
        paw(px-2,py+7,4)
        if wall then paw(x+6,y+6,4) end
    end
end

return function()
    for i,pose in ipairs{"idle","blink","flick","run1","run2","run3","run4",
                         "leap","float","fall","wall","land","toss","cheer"} do
        I.sprite(pose,640+(i-1)%8*48,math.floor((i-1)/8)*40,48,40)
        mouse(pose)
    end
    I.sprite("pat",640,81,14,9)
    pat(0,0)
end
