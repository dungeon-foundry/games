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
    for j=0,3 do
        I.sprite("steam"..j,640+j*17,154,16,32)
        for i=0,31 do rect(7+4*math.sin(i/5+j*1.57),i,2,1,0xffedcb) end
    end
    -- Hovering dust and a ground shadow are separate from the baked scene.
    I.sprite("dim",0,720,320,240)
    rect(0,0,320,240,0x0d1026)
end

return function()
    I.begin()
    I.sprite("bakery",0,0,320,720)
    require("bakery")()
    I.sprite("mountain",320,0,320,960)
    require("bread")()
    require("mouse")()
    extras()
    require("menu").paint()
    return I.finish()
end
