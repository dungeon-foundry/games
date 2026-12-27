local I = require "ink"
local rect,round,oval,line=I.rect,I.round,I.oval,I.line

local function berry()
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
end

local function face(awake)
    for _,x in ipairs{15,65} do
        oval(x,8,9,8,0xffba44)
        oval(x,9,8,7,0xffcc4f)
        if awake then
            oval(x,7,4,6,0x481e2a)
            oval(x,6,3,4,0x331831)
            rect(x-2,3,3,3,0xfff9cd)
            rect(x+1,9,1,1,0xffcc80)
        else
            line(x-5,6,x-2,9,0x542131,2)
            line(x+4,6,x+1,9,0x542131,2)
            rect(x-2,9,5,2,0x542131)
        end
        oval(x+(x<40 and -7 or 7),15,6,3,awake and 0xff7261 or 0xf38640)
        rect(x+(x<40 and -9 or 5),14,3,1,0xffb080)
    end
end

local function extras()
    I.sprite("berry",660,81,15,14)
    berry()
    I.sprite("sleep",680,81,81,20)
    face(false)
    I.sprite("eyes",764,81,81,20)
    face(true)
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
    -- The butter puddle widens from the center, then curls at both ends.
    for j=0,10 do
        I.sprite("melt"..j,640+j%6*55,104+math.floor(j/6)*24,55,24)
        for pass=1,3 do
            local c=({0x872e24,0xffcb29,0xfff693})[pass]
            local h=({7,5,3})[pass]
            for i=-2-j*2,2+j*2 do
                local y=13-math.floor(i*i*.025+.5)
                rect(26+i,y+3-pass,3,h,c)
            end
        end
        oval(27,14,4,2,0xfff9b9)
    end
    I.sprite("dim",640,580,320,240)
    rect(0,0,320,240,0x0d1026)
end

local ink,slate,teal,mint,gold,white=0x100e28,0x343055,0x26898a,0x65efbb,0xffb33e,0xfff6b0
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
    for _,w in ipairs{32,40,112,128} do
        if w==128 then x=240 end
        I.sprite("stone"..w,x,996,w,19)
        stone(w,19)
        x=x+w
    end
    x=64
    for _,w in ipairs{32,40,48,64,80} do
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
    I.sprite("leaf",240,948,64,22)
    oval(32,7,31,7,ink)
    oval(32,7,29,5,teal)
    rect(3,1,58,4,ink)
    rect(4,2,56,2,white)
    for i=0,6 do line(5+i*8,4,12+i*7,8,mint,2) end
    line(30,14,34,20,teal,2)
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
    I.sprite("shore",640,960,320,40)
    stone(320,35)
    for i=0,20 do
        rect(i*16,22+i%4,16,17,teal)
        rect(i*16,21+i%4,16,2,mint)
        rect(i*16+3,28+i%5,7,1,mint)
    end
    -- Sun seal. The pat becomes its missing smile.
    I.sprite("altar",640,824,140,130)
    for i=0,19 do
        local a=i*math.pi/10
        local function ray(t,r) return 70+math.cos(t)*r,57+math.sin(t)*r end
        local u,v=ray(a-.13,46)
        local m,n=ray(a,65)
        local k,l=ray(a+.13,46)
        I.poly({u,v,m,n,k,l},0xff9a32)
        line(u,v,m,n,white,2)
    end
    oval(70,53,51,51,ink)
    oval(70,53,48,48,0xce5834)
    oval(70,52,45,45,gold)
    oval(70,49,41,40,0xffd961)
    oval(70,31,25,14,0xffeb84)
    stone(140,17)

    I.sprite("crown",344,948,34,21)
    I.poly({0,2,10,9,17,0,24,9,33,2,29,19,4,19},ink)
    I.poly({3,6,11,12,17,3,23,12,30,6,27,17,6,17},gold)
    rect(6,15,22,2,white)
    oval(17,12,3,3,0xe74156)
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
