local I = require "ink"
local rect,round,oval,line=I.rect,I.round,I.oval,I.line

local ink,slate,teal,mint,gold,white=0x100e28,0x343055,0x26898a,0x65efbb,0xffb33e,0xfff6b0

-- Keep the sky transparent. Two uneven headlands overlap the distant
-- scenery and step into the water behind the signals and village.
local function harbor(level,top,rock,shadow,bank,water,deep,light)
    I.sprite("harbor"..level,640,top,320,84)
    for y=40,83 do
        rect(0,y,320,1,I.mix(water,deep,(y-40)/44))
        local spread=6+(y-40)*.7
        rect(206+spread*math.sin(y*13),y,4+y*7%21,1,light)
    end
    for i=0,76 do
        rect(i*61%320,40+i*29%44,5+i%13,1,i%3==0 and light or water)
    end
    I.poly({0,6,36,23,59,14,80,26,99,21,121,31,135,28,165,40,
            195,24,206,28,234,11,266,25,293,18,320,5,320,41,0,41},rock)
    I.poly({0,14,31,29,44,27,73,34,88,30,112,36,134,37,158,43,82,46,0,44},shadow)
    I.poly({176,42,208,34,222,35,253,20,272,31,307,23,320,13,320,49,230,45},shadow)
    for x=26,106,40 do
        oval(x,38,19,5,bank)
        rect(x-3,24,7,15,ink)
        rect(x-5,21,11,8,ink)
        rect(x-3,23,7,4,rock)
    end
    I.poly({231,47,270,29,320,26,320,60},bank)
    for x=264,310,21 do
        rect(x-9,24,18,16,ink)
        rect(x-7,25,14,13,rock)
        I.poly({x-13,25,x,12,x+13,25},ink)
        I.poly({x-9,24,x,15,x+9,24},0xf16747)
        rect(x-5,28,4,5,white)
        rect(x+1,28,4,10,ink)
    end
    rect(221,47,59,4,ink)
    for x=224,262,11 do rect(x,43,3,14,ink) end
end

local function extras()
    -- Keep the existing key for the strawberry in every view.
    I.sprite("firefly",660,81,15,14)
    I.stamp(0,0,{
        ".....kk..kk....",
        "...kkggkkmgk...",
        "..kmgmgmmggrkk.",
        ".kkggggmggrrrk.",
        "krrkmgkgmksssrk",
        "krppkrrrkssysrk",
        "krpprryrsssssrk",
        "krprrssssysssrk",
        ".krryssrssssdk.",
        ".krrssrssyrddk.",
        "..krsssyrrddk..",
        "...kryrrrddk...",
        "....krrdddk....",
        ".....kkkkk.....",
    },{k=0x291832,m=0xaaed83,g=0x44b67c,r=0xe73050,s=0xff5151,
       y=0xffec94,p=0xffbbb2,d=0x9e2949})
    I.sprite("aura",680,81,19,19)
    oval(9,9,9,9,0xffed70)
    I.sprite("lamp",704,81,13,18)
    round(3,0,7,9,3,ink)
    rect(5,2,3,3,teal)
    round(0,4,13,14,3,ink)
    rect(2,5,9,1,0xff8974)
    rect(2,7,9,8,0xff8b27)
    rect(3,8,7,6,0xffec52)
    rect(5,8,3,5,0xffffef)
    rect(2,16,9,1,0xb05a43)
    I.sprite("boat",720,81,36,21)
    I.poly({0,11,35,11,28,20,7,20},ink)
    I.poly({4,13,31,13,26,18,8,18},0xeb5946)
    rect(4,13,26,2,white)
    rect(9,3,16,10,ink)
    rect(10,5,14,6,0xffcb70)
    rect(12,6,4,4,0x18517a)
    rect(18,6,4,4,white)
    rect(7,3,20,2,ink)
    rect(11,0,4,4,ink)
    I.sprite("signal",761,81,17,19)
    I.poly({4,18,6,5,11,5,13,18},ink)
    rect(6,9,5,8,white)
    rect(6,12,5,3,0xe85242)
    rect(3,2,11,8,ink)
    rect(5,4,7,4,gold)
    rect(6,4,4,3,0xffffed)
    I.sprite("fog",920,81,95,16)
    for i=0,6 do oval(10+i*12,9,12,4+i*3%5,0xc0ebe8) end
    I.sprite("haze",500,948,95,16)
    for i=0,6 do oval(10+i*12,9,12,4+i*3%5,0xffb785) end
    I.sprite("shine",850,81,7,7)
    I.star(3,3,0xffef99)
    I.sprite("tiny",860,81,3,3)
    rect(0,1,3,1,0xfffbde)
    rect(1,0,1,3,0xfffbde)
    I.sprite("crumb",865,81,2,2)
    rect(0,0,2,2,0xffb742)
    I.sprite("mote",870,81,1,1)
    rect(0,0,1,1,0xffdc90)
    I.sprite("puff",876,81,11,7)
    oval(3,4,3,2,0xffdeac)
    oval(6,3,3,3,0xfff0ce)
    oval(9,4,1,1,0xffe6c2)
    I.sprite("shade",889,81,16,3)
    oval(8,1,7,1,0x7d3634)
    I.sprite("heart",908,81,11,10)
    I.stamp(0,0,{"..rrr.rrr..",".rppprpppr.","rpfpppppppr","rpppppppppr",
                  ".rpppppppr.",".rrppppprr.","..rrppprr..","...rrprr...","....rrr....",".....r....."},
        {p=0xff7382,r=0xb43258,f=0xffdeb0})
    harbor(1,104,0x23627b,0x133650,0x102642,0x248695,0x102548,0x70e2d4)
    harbor(2,580,0x43699c,0x263e71,0x182b52,0x407fa9,0x142752,0x9beaff)
    harbor(3,664,0x97344a,0x61203d,0x361a35,0xc64e42,0x401936,0xffbb60)
    I.sprite("beam",966,104,54,78)
    I.poly({0,32,54,0,54,77,0,45},white)
    -- Tile the flat menu shade to leave room for the three coasts.
    I.sprite("dim",640,748,320,60)
    rect(0,0,320,60,0x0d1026)
end

local function stone(w,h)
    round(2,7,w-4,h-7,4,ink)
    for x=4,w-8,10 do
        rect(x,8,9,h-11,slate)
        rect(x,9,2,h-13,0x59577c)
        rect(x+1,h-6,7,3,0x222141)
    end
    if h>30 then
        for y=13,50,12 do
            rect(4,y,w-8,2,ink)
            rect(4,y+2,w-8,1,0x706189)
        end
        for _,x in ipairs{0,w-7} do
            rect(x,6,7,51,ink)
            rect(x+1,7,5,49,teal)
            rect(x+2,7,2,49,mint)
            for y=14,54,10 do rect(x+1,y,5,3,slate) end
        end
        for j=0,2 do
            line(17,25+j*6,23,19+j*6,gold,2)
            line(23,19+j*6,29,25+j*6,gold,2)
        end
    end
    round(0,0,w,10,3,ink)
    rect(2,2,w-4,6,0x994350)
    rect(2,1,w-4,4,gold)
    rect(3,1,w-6,2,white)
    for x=5,w-7,9 do rect(x,5,5,1,0xffca65) end
    for _,x in ipairs{7,w-11} do
        rect(x,7,4,5,teal) rect(x,7,2,4,mint)
        rect(x+4,7,2,2,mint)
    end
end

local function platforms()
    local x=0
    for _,w in ipairs{48,64,80} do
        I.sprite("stone"..w,x,948,w,19)
        stone(w,19)
        x=x+w
    end
    x=0
    for _,w in ipairs{32,40,128} do
        if w==128 then x=240 end
        I.sprite("stone"..w,x,996,w,19)
        stone(w,19)
        x=x+w
    end
    x=64
    for _,w in ipairs{32,40,48,64,80,24} do
        if w==64 then x=240 end
        I.sprite("ice"..w,x,970,w,25)
        round(0,0,w,12,3,ink)
        rect(2,1,w-4,9,0x3784da)
        rect(2,1,w-4,5,0x69edff)
        rect(3,1,w-6,2,0xf5ffff)
        for u=4,w-6,8 do
            local t=15+u*5%9
            I.poly({u-2,9,u+4,9,u,t},0x3884bc)
            line(u,9,u,t-3,0x8ffaff)
            line(u+4,3,u,7,0xf5ffff,2)
        end
        x=x+w
    end
    I.sprite("pivot",368,996,14,16)
    I.poly({0,16,7,0,14,16},ink)
    oval(7,8,4,4,0xff8049)
    oval(7,8,2,2,ink)
    I.sprite("plank",384,996,4,10)
    rect(0,0,4,10,ink)
    rect(0,1,4,6,0xc94736)
    rect(0,1,4,2,0xffe297)
    line(0,6,3,3,0xff9856)
    I.sprite("snow",390,996,5,5)
    rect(0,2,5,1,0xffffff)
    rect(2,0,1,5,0xffffff)
    I.sprite("forecast",420,996,58,18)
    round(0,0,58,18,6,ink)
    I.sprite("gust",398,996,18,7)
    line(0,3,17,3,0xafffff)
    line(13,0,16,3,0xffffff)
    line(13,6,16,3,0xffffff)
    I.sprite("pillar",192,948,48,60)
    stone(48,60)
    x=780
    for _,w in ipairs{32,40,48,64,24} do
        I.sprite("leaf"..w,x,936,w,22)
        oval(w/2,7,w/2-1,7,ink)
        oval(w/2,7,w/2-3,5,teal)
        rect(3,1,w-6,4,ink)
        rect(4,2,w-8,2,white)
        for i=0,w/8-2 do line(5+i*8,4,12+i*7,8,mint,2) end
        line(w/2-2,14,w/2+2,20,teal,2)
        x=x+w
    end
    I.sprite("stone24",0,970,24,19)
    stone(24,19)
    I.sprite("stone16",24,970,16,19)
    stone(16,19)
    I.sprite("crack",48,970,13,19)
    for _,offset in ipairs{2,0} do
        local color=offset==0 and ink or 0xff9563
        line(7+offset,0,3+offset,6,color,2)
        line(3+offset,6,8+offset,9,color,2)
        line(8+offset,9,4+offset,17,color,2)
        line(6+offset,12,0+offset,10,color,2)
    end
    I.sprite("bud",304,948,16,19)
    stone(16,19)
    I.star(7,11,0xff7c96)
    I.sprite("shore",640,958,320,24)
    stone(320,35)
    -- Water laps against the same stone pier in each light.
    for level,colors in ipairs{{teal,mint},{0x316598,0x93d9ed},{0x8c3341,0xff9a53}} do
        I.sprite("tide"..level,640,982+(level-1)*14,320,14)
        for i=0,19 do
            rect(i*16,i%4,16,14,colors[1])
            rect(i*16,i%4,16,2,colors[2])
            rect(i*16+3,7+i%5,7,1,colors[2])
        end
    end
    I.sprite("altar",640,824,140,130)
    I.poly({32,130,48,44,92,44,108,130},ink)
    I.poly({37,130,51,46,89,46,103,130},0x8db6cd)
    I.poly({48,130,58,46,80,46,87,130},0xffebc1)
    for y=71,123,36 do
        local d=math.floor((y-44)/6)
        rect(51-d,y,39+2*d,16,0xab3941)
        rect(59-d,y,23+d,16,0xf56342)
        round(65,y-10,10,16,4,ink)
        rect(68,y-7,4,9,gold)
    end
    round(37,13,66,47,4,ink)
    rect(41,16,58,37,0x2a4664)
    for x=45,91,14 do rect(x,18,6,31,0x5482a4) end
    rect(31,49,78,7,ink)
    rect(34,50,72,2,teal)
    stone(140,15)
    I.sprite("lens",783,81,30,22)
    oval(15,11,14,10,gold)
    oval(15,11,11,10,white)
    oval(15,11,6,10,0xffffff)
    I.sprite("height",380,948,56,18)
    round(0,0,56,18,6,ink)
    for i=0,7 do
        local angle=i*math.pi/4
        rect(9+7*math.cos(angle),9+7*math.sin(angle),2,2,gold)
    end
    oval(9,9,5,5,gold)
    line(6,10,9,7,ink) line(9,7,12,10,ink)
    line(34,5,30,12,mint)
    I.sprite("drop",440,948,2,13)
    rect(0,0,1,10,0xa7ffff)
    rect(0,10,2,3,0xf0ffff)
    I.sprite("bubble",446,948,6,6)
    oval(2,2,2,2,mint) oval(2,2,1,1,teal) rect(1,1,2,1,white)
end

return function()
    I.begin()
    require("scenery")()
    platforms()
    require("hunter")()
    extras()
    require("menu").paint()
    return I.finish()
end
