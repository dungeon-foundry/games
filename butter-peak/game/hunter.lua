local I = require "ink"
local rect,round,oval,line=I.rect,I.round,I.oval,I.line
local ink,ochre,sun,shade=0x11142e,0xd59b48,0xffd480,0x985434
local leather,sole=0x873f32,0xffbc69

local function pat(x,y)
    round(x,y,14,9,2,ink)
    rect(x+1,y+2,12,6,0xff9f25)
    rect(x+1,y+1,11,6,0xffeb4e)
    rect(x+1,y+1,10,3,0xfffdac)
    rect(x+2,y+1,6,1,0xffffff)
    rect(x+11,y+2,2,3,0xffca33)
    rect(x+2,y+5,3,1,0xfffa88)
end

-- Hair, lamp strap, brow, nose and stubble in profile.
local function head(x,y,blink)
    I.stamp(x-5,y,{
        "...kkkkkkk....",
        ".kkhhhhhbbk...",
        "khbbbbbkkkkkk.",
        "kssssssktwwtk.",
        "kkkkkkkktwwtk.",
        "kbbbbrrkkkkkk.",
        "kbbppbppbbbk..",
        "kbbprbpwwkkk..",
        ".kbrrbpppkppk.",
        ".kkbbrpppppppk",
        "..krbbrppbbkk.",
        "..krrbbbbbbk..",
        "...kkkkkkkk...",
    },{k=ink,b=0x48303a,h=0x805047,s=0x568395,t=0x79f6fc,
       w=0xffffff,p=0xffc087,r=0xce704c})
    if blink then rect(x+2,y+7,4,2,0xffc087) rect(x+2,y+8,4,1,ink) end
end

local function pack(x,y,butter)
    round(x-6,y-2,12,15,3,ink)
    round(x-5,y-1,10,13,2,0x39536a)
    if butter then pat(x-8,y-9) end
    -- Double coil with a short binding at the shoulder.
    oval(x,y+6,5,7,ink)
    oval(x,y+6,4,6,0xff8745)
    oval(x,y+6,3,5,leather)
    oval(x,y+6,2,4,0xffc071)
    oval(x,y+6,1,3,ink)
    rect(x-2,y-1,5,3,0x254058)
    rect(x-1,y-1,3,2,0x82c9bf)
end

-- Bend at the middle joint. Coordinates mark the centers of the joints.
local function limb(x,y,u,v,a,b,c)
    line(x-3,y-3,u-3,v-3,ink,6)
    line(u-3,v-3,a-3,b-3,ink,6)
    line(x-2,y-2,u-2,v-2,c,4)
    line(u-2,v-2,a-2,b-2,c,4)
end

local function hunter(pose)
    local run=pose:sub(1,3)=="run"
    local leap,fall,wall=pose=="leap",pose=="fall",pose=="wall"
    local land,toss,cheer=pose=="land",pose=="toss",pose=="cheer"
    local x=wall and 20 or 24
    local y=land and 7 or (pose=="run2" or pose=="run4") and 4 or
            (leap or pose=="flick") and 1 or 2
    local lean=land and 4 or (run or leap) and 3 or wall and -2 or 1
    local shoulder=x+lean

    local function leg(knee,bend,heel,bottom,near)
        limb(x,y+23,x+knee,bend,x+heel,bottom-4,near and 0x476482 or 0x2d3b59)
        local foot=x+heel
        round(foot-3,bottom-6,6,7,1,ink)
        round(foot-3,bottom-3,8,4,1,ink)
        rect(foot-2,bottom-5,4,5,leather)
        rect(foot,bottom-2,4,2,leather)
        rect(foot-2,bottom-5,4,1,0xe68c47)
        rect(foot+2,bottom-2,2,1,sole)
    end
    if pose=="run1" or leap then
        leg(5,leap and 24 or 29,6,leap and 32 or 39)
        leg(-4,30,-10,36,true)
    elseif pose=="run3" then
        leg(-4,30,-10,36)
        leg(5,29,6,39,true)
    elseif pose=="run2" or pose=="run4" then
        leg(3,31,-4,35,pose=="run2")
        leg(1,31,0,39,pose=="run4")
    elseif pose=="float" or wall then
        leg(7,25,6,34)
        leg(-2,29,-7,37,true)
    elseif land then
        leg(8,31,4,39)
        leg(2,32,-5,39,true)
    else
        leg(4,30,4,39)
        leg(-2,30,-5,fall and 36 or 39,true)
    end

    local function arm(elbow,dy,hand,h,near)
        limb(shoulder,y+14,x+elbow,y+dy,x+hand,y+h,near and ochre or shade)
        round(x+hand-3,y+h-2,6,5,2,ink)
        rect(x+hand-2,y+h-1,4,2,leather)
        rect(x+hand-1,y+h-1,3,1,sole)
        if near then
            line(shoulder-2,y+12,x+elbow-2,y+dy-2,sun)
            rect(x+elbow-1,y+dy,2,2,shade)
        end
    end
    local stride=pose=="run1" or leap or pose=="float"
    if toss or cheer then arm(9,13,14,6)
    elseif wall then arm(7,14,8,7)
    elseif stride then arm(10,17,15,12)
    elseif fall then arm(9,13,14,10)
    else arm(6,18,pose=="run3" and -1 or 7,22) end

    line(shoulder-5,y+11,x-5,y+15,ink,11)
    line(shoulder-4,y+12,x-4,y+15,ochre,9)
    line(shoulder+2,y+13,x+2,y+20,sun,2)
    rect(x-5,y+22,10,3,ink)
    rect(x+1,y+22,3,2,sole)
    pack(shoulder-10,y+12,not (toss or cheer))
    round(shoulder-5,y+10,11,5,2,ink)
    rect(shoulder-4,y+11,9,3,0xb23b34)
    rect(shoulder-3,y+13,6,1,0xff7243)
    head(shoulder,y,pose=="blink")

    if toss then arm(-5,10,-8,4,true)
    elseif cheer then arm(-6,13,-8,7,true)
    elseif wall then arm(3,18,8,16,true)
    elseif stride or fall then arm(-3,19,-9,fall and 14 or 21,true)
    elseif pose=="run3" then arm(8,18,14,13,true)
    elseif land then arm(-1,18,5,21,true)
    else arm(-2,18,2,21,true) end
end

return function()
    for i,pose in ipairs{"idle","blink","flick","run1","run2","run3","run4",
                         "leap","float","fall","wall","land","toss","cheer"} do
        I.sprite(pose,640+(i-1)%8*48,math.floor((i-1)/8)*40,48,40)
        hunter(pose)
    end
    I.sprite("pat",640,81,14,9)
    pat(0,0)
end
