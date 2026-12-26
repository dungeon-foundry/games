local I = require "ink"
local rect,round,oval,line=I.rect,I.round,I.oval,I.line
local Menu={}
local ink,navy,gold,cream,muted=0x17142e,0x292340,0xffc257,0xffedc0,0x857699
-- Five columns, bottom bit at the top. All actions also have pictures.
local font={
    A={126,9,9,9,126}, B={127,73,73,73,54}, C={62,65,65,65,34}, D={127,65,65,65,62},
    E={127,73,73,73,65}, F={127,9,9,9,1}, G={62,65,73,73,122}, H={127,8,8,8,127},
    I={65,65,127,65,65}, J={32,64,65,63,1}, K={127,8,20,34,65}, L={127,64,64,64,64},
    M={127,2,12,2,127}, N={127,4,8,16,127}, O={62,65,65,65,62}, P={127,9,9,9,6},
    Q={62,65,81,33,94}, R={127,9,25,41,70}, S={38,73,73,73,50}, T={1,1,127,1,1},
    U={63,64,64,64,63}, V={31,32,64,32,31}, W={63,64,56,64,63}, X={99,20,8,20,99},
    Y={3,4,120,4,3}, Z={97,81,73,69,67}, ["0"]={62,81,73,69,62}, ["1"]={0,66,127,64,0},
    ["2"]={66,97,81,73,70}, ["3"]={34,65,73,73,54}, ["4"]={24,20,18,127,16},
    ["5"]={39,69,69,69,57}, ["6"]={62,73,73,73,50}, ["7"]={1,1,113,9,7},
    ["8"]={54,73,73,73,54}, ["9"]={38,73,73,73,62}, ["."]={0,96,96,0,0},
}

local function text(s,x,y,c,n)
    n=n or 1
    for i=1,#s do
        local glyph=font[s:sub(i,i)]
        if glyph then
            for j,bits in ipairs(glyph) do
                for k=0,6 do
                    if math.floor(bits/2^k)%2==1 then rect(x+(j-1)*n,y+k*n,n,n,c) end
                end
            end
        end
        x=x+6*n
    end
end

local caps={A={6,0,0x92e4b7},B={0,6,0xff9a86},X={0,-6,0xffdb72},Y={-6,0,0xb7b7ff}}
local function cap(letter,x,y)
    local p=caps[letter]
    x,y=x-p[1]/2,y-p[2]/2
    for k,q in pairs(caps) do
        if k~=letter then oval(x+q[1],y+q[2],2,2,muted) end
    end
    x,y=x+p[1],y+p[2]
    round(x-6,y-6,13,14,5,ink)
    round(x-5,y-5,11,11,4,p[3])
    if not webLetter then text(letter,x-2,y-3,ink) end
end

local function badge(w)
    round(0,0,w,25,9,ink)
    round(1,1,w-2,22,8,0xa96850)
    round(2,2,w-4,20,7,navy)
end

local function icon(name,x,y,c)
    if name=="play" then
        for i=0,8 do rect(x+i-4,y-5+math.floor(i*.63),1,11-2*math.floor(i*.63),c) end
    elseif name=="back" then
        line(x-5,y,x,y-5,c,2)
        line(x-5,y,x,y+5,c,2)
        rect(x-4,y,11,2,c)
    elseif name=="again" then
        line(x-5,y,x-5,y-4,c,2)
        line(x-5,y-1,x-1,y-1,c,2)
        line(x-4,y,x+1,y-5,c,2)
        line(x+1,y-5,x+5,y-2,c,2)
        rect(x+5,y-2,2,6,c)
        line(x+5,y+3,x+2,y+5,c,2)
        rect(x-2,y+5,5,2,c)
        rect(x-4,y+3,3,2,c)
    elseif name=="door" or name=="discard" then
        rect(x-7,y-6,2,13,c)
        rect(x-7,y-6,9,2,c)
        rect(x-7,y+5,9,2,c)
        if name=="door" then
            rect(x-2,y-1,9,3,c)
            line(x+3,y-4,x+7,y,c,2)
            line(x+3,y+4,x+7,y,c,2)
        else
            line(x,y-3,x+6,y+3,0xff7869,2)
            line(x+6,y-3,x,y+3,0xff7869,2)
        end
    elseif name=="stats" then
        for i=1,3 do rect(x-8+i*4,y+5-i*3,2,i*3,c) end
    elseif name=="on" or name=="off" then
        rect(x-6,y-2,4,5,c)
        for i=0,3 do rect(x-4+i,y-2-i,1,5+i*2,c) end
        if name=="on" then
            rect(x+2,y-2,1,5,c)
            rect(x+5,y-3,1,7,c)
        else
            line(x+1,y-2,x+5,y+2,0xff8274,2)
            line(x+1,y+2,x+5,y-2,0xff8274,2)
        end
    end
end

local function panel()
    round(0,0,208,176,15,ink)
    round(2,2,204,170,14,0xb2664a)
    round(3,3,202,166,13,gold)
    round(5,5,198,162,11,navy)
    rect(17,117,174,1,0x61506a)
    I.star(23,20,gold)
    I.star(185,20,gold)
    cap("A",34,131) icon("play",54,131,cream) text("PICK",67,128,cream)
    cap("B",122,131) icon("back",142,131,cream) text("BACK",155,128,cream)
end

local choices={
    {"play","RESUME"},{"again","REPLAY"},{"door","SAVE + EXIT"},
    {"again","TRY AGAIN"},{"back","BACK"},{"discard","QUIT UNSAVED"},
}
font["+"]={8,8,62,8,8}
function Menu.paint()
    I.sprite("title",640,500,184,25)
    badge(184)
    I.star(8,12,gold)
    text("SUNKEN SUMMIT",15,5,cream,2)
    I.star(175,12,gold)

    I.sprite("tracker",640,530,162,18)
    round(0,0,162,18,6,ink)
    line(32,11,35,5,0x65efbb)
    text("12",37,5,cream)
    I.sprite("found",804,530,7,7)
    line(0,3,2,5,0x65efbb,2)
    line(2,5,5,0,0x65efbb,2)
    I.sprite("missed",814,530,7,7)
    line(0,0,5,5,0xff876a,2)
    line(0,5,5,0,0xff876a,2)
    I.sprite("ahead",824,530,7,7)
    oval(3,3,2,2,0xb4bad6)
    oval(3,3,1,1,ink)
    I.sprite("legend",640,550,158,14)
    round(0,0,158,14,5,ink)
    text("FOUND",17,3,cream)
    text("MISSED",69,3,cream)
    text("AHEAD",125,3,cream)

    I.sprite("intro",640,190,108,25)
    badge(108)
    rect(11,10,14,5,muted)
    rect(16,5,5,15,muted)
    for i=0,3 do
        rect(8+i,12-i,1,i*2+1,cream)
        rect(28-i,12-i,1,i*2+1,cream)
    end
    cap("B",46,11)
    for j=0,3 do rect(57+j*3,15-j*2,2,2,gold) end
    line(64,7,69,7,gold,2)
    line(69,7,69,12,gold,2)
    text("JUMP",76,9,cream)
    I.sprite("hold",640,464,76,25)
    badge(76)
    cap("B",13,11)
    text("HOLD",26,9,cream)
    line(55,17,67,5,gold,2)
    rect(60,5,8,2,gold)
    rect(67,5,2,8,gold)
    I.sprite("again",754,190,82,25)
    badge(82)
    cap("B",15,11)
    icon("again",35,11,gold)
    text("AGAIN",46,9,cream)
    for i,k in ipairs{"on","off"} do
        I.sprite(k,840+i*24,190,22,20)
        round(0,0,22,20,7,ink)
        icon(k,10,9,cream)
    end
    for i,dir in ipairs{-1,1} do
        I.sprite("kick"..dir,912+(i-1)*48,190,43,25)
        badge(43)
        cap("B",13,11)
        local x=30+dir*4
        line(x,7,x-dir*8,15,gold,2)
        line(x,7,x-dir*6,7,gold,2)
        rect(x,7,2,7,gold)
    end

    I.sprite("panel",640,218,208,176)
    panel()
    I.sprite("pause",850,219,168,16)
    text("PAUSE",55,1,cream,2)
    I.sprite("failed",850,236,168,16)
    text("SAVE FAILED",19,1,0xff9e82,2)
    for i,row in ipairs(choices) do
        for j=0,1 do
            I.sprite("row"..i..j,850,254+((i-1)*2+j)*27,168,25)
            local c=j==1 and ink or cream
            round(0,0,168,25,7,j==1 and gold or 0x392f50)
            if j==1 then I.star(13,12,0xa74d2b) end
            icon(row[1],35,12,c)
            text(row[2],56,9,c)
        end
    end
    I.sprite("actions",640,398,180,22)
    cap("X",20,10) icon("stats",40,10,cream) text("STATS",53,7,cream)
    cap("Y",108,10) text("SOUND",145,7,cream)
    I.sprite("meter",640,425,168,13)
    round(0,0,168,13,4,ink)
    local chars="0123456789.FPSMAX"
    for j=1,#chars do
        local c=chars:sub(j,j)
        I.sprite("glyph"..c,640+j*7,442,5,7)
        text(c,0,0,cream)
    end
    if webLetter then
        for j,c in ipairs{"A","B","X","Y","Z","C"} do
            I.sprite("key"..c,640+j*7,452,5,7)
            text(c,0,0,ink)
        end
    end
end

-- The sheet is baked once. Draw just the lettering separately when the
-- player can switch between a keyboard and different controller layouts.
function Menu.letter(draw,k,x,y)
    local c=webFace(k)
    if c~=" " then draw("key"..c,x+caps[k][1]/2-2,y+caps[k][2]/2-3) end
end

function Menu.draw(a,draw,offset)
    if a.mode=="play" then
        if webStatus and a.data.locked then
            -- A locked record never reaches the browser's save hook.
            draw("meter",76,1+offset)
            draw("meter",76,6+offset)
            draw("failed",76,2+offset)
        end
        if a.toast>0 then draw(a.data.mute and "off" or "on",291,7+offset) end
        if a.meter and a.meter.label then
            draw("meter",76,224)
            local label=a.meter.label
            for i=1,#label do
                local c=label:sub(i,i)
                if c~=" " then draw("glyph"..c,160-#label*3+6*(i-1),227) end
            end
        end
        return
    end
    draw("dim",0,0,false,.68)
    draw("title",68,4)
    draw("panel",56,32)
    if webLetter then
        Menu.letter(draw,"A",90,163)
        Menu.letter(draw,"B",178,163)
    end
    draw(a.mode,76,45)
    local failed=a.mode=="failed"
    for i=1,3 do
        draw("row"..(failed and i+3 or i)..(a.row==i and 1 or 0),76,66+28*(i-1))
    end
    if not failed then
        draw("actions",70,175)
        if webLetter then
            Menu.letter(draw,"X",90,185)
            Menu.letter(draw,"Y",178,185)
        end
        draw(a.data.mute and "off" or "on",191,176)
    end
end
return Menu
