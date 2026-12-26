local p = require 'pixel'
local hose = require 'hose'
local game = require 'game'
local gardens = require 'gardens'
local U = {}
local oval, rect, box, line, text=p.oval,p.rect,p.box,p.line,p.text
local ink,paper=p.ink,p.paper
local buttons={A=0xff7862,B=0xffd249,X=0x70dbff,Y=0xa1ed70}
local positions={A={4,0},B={0,4},X={0,-4},Y={-4,0}}

function U.button(x,y,k)
    oval(x,y+1,9,9,ink)
    oval(x,y-1,8,8,0xfffcdd)
    oval(x,y,8,8,buttons[k])
    local label=webLetter and webFace(k) or k
    if label==' ' then
        for key,pos in pairs(positions) do
            local r=key==k and 3 or 1
            oval(x+pos[1],y+pos[2],r,r,ink)
        end
    else text(label,x,y,ink,2) end
end

function U.arrow(x,y,d,c)
    -- 1 up, 2 right, 3 down, 4 left
    for i=0,5 do
        if d%2==1 then rect(x-i,y+(d-2)*(3-i),2*i+1,1,c)
        else rect(x+(3-d)*(3-i),y-i,1,2*i+1,c) end
    end
end

function U.icon(id,x,y,c)
    if id=='put' then
        rect(x-7,y+3,15,4,c)
        rect(x-5,y+2,11,3,ink)
        rect(x-1,y-7,3,6,c)
        U.arrow(x,y-2,3,c)
    elseif id=='rotate' then
        box(x-6,y-6,13,13,3,c)
        box(x-4,y-4,9,9,2,ink)
        rect(x+1,y-7,7,10,ink)
        U.arrow(x+2,y-5,2,c)
    elseif id=='undo' then
        box(x-2,y-4,9,11,2,c)
        rect(x-3,y-1,7,5,ink)
        rect(x-3,y-4,4,3,c)
        U.arrow(x-4,y-3,4,c)
    elseif id=='water' then p.drop(x,y)
    elseif id=='next' then U.arrow(x,y,2,c) U.arrow(x+5,y,2,c)
    end
end

function U.frame(x,y,w,h)
    box(x,y+2,w,h,4,ink)
    box(x,y,w,h,4,ink)
    box(x+1,y+1,w-2,h-2,3,0xcd6b37)
    box(x+1,y+1,w-2,h-4,3,0xffdb79)
    box(x+3,y+3,w-6,h-7,2,ink)
end

function U.die(x,y)
    box(x-9,y-9,19,19,3,paper)
    for i=-1,1,2 do
        for j=-1,1,2 do oval(x+i*5,y+j*5,1,1,ink) end
    end
    oval(x,y,2,2,0xe34954)
end

function U.speaker(x,y,mute)
    rect(x-8,y-3,6,7,paper)
    for i=0,5 do rect(x-5+i,y-2-i,1,5+i*2,paper) end
    if mute then
        line(x+3,y-3,x+8,y+2,2,0xff6767)
        line(x+3,y+2,x+8,y-3,2,0xff6767)
    else
        line(x+4,y-5,x+7,y-1,2,paper)
        line(x+4,y+4,x+7,y-1,2,paper)
    end
end

function U.header(g)
    U.frame(5,5,94,29)
    box(8,9,36,20,3,0xffe491)
    if g.number==gardens.remix then
        U.die(19,19)
        text(g.streak,35,19,ink)
    else text(g.number,26,19,ink,2) end
    if g.mute then
        box(100,9,21,21,5,ink)
        U.speaker(110,19,true)
    end
    if g.warning then
        box(196,9,22,21,3,ink)
        text('!',207,19,0xff725e,2)
    end
    local won=g.mode=='won' and g.flow.stars or g.best[g.number] or 0
    for i=1,3 do
        local landed=g.mode~='won' or g.bloom>=.5+.12*(i-1)
        p.star(39+i*16,19,i<=won and landed)
    end
    U.frame(222,5,93,29)
    for j=0,2 do
        local x=237+31*j
        local s=j==0 and 26 or 20
        box(x-s/2,19-s/2,s,s,3,j==0 and 0xffffff or 0x7d8ca0)
        box(x-s/2+1,20-s/2,s-2,s-2,2,j==0 and 0xffe17a or 0xf0cd91)
        if j>0 then U.arrow(x-15,19,4,0xffefa0) end
    end
    hose.draw(237,19,g.piece,1,24)
    hose.draw(268,19,game.next(g,1),1,18)
    hose.draw(299,19,game.next(g,2),1,18)
end

local play={{'A','put','PUT'},{'X','rotate','TURN'},{'B','undo','BACK'},{'Y','water','TEST'}}
local pouring={{'Y','next','SKIP'}}
local endBed={{'A','next','NEXT'},{'B','undo','BACK'}}
function U.footer(g,key)
    U.frame(6,208,308,27)
    local items=g.mode=='run' and pouring or g.mode=='won' and endBed or play
    local compact=g.mode~='play'
    local hot=key or items[1][1]
    for i,item in ipairs(items) do
        local x=compact and 41+(i-1)*120 or 21+(i-1)*63
        if g.mode=='run' then x=101 end
        local k,id,label=unpack(item)
        local replay=id=='water' and g.flow.ready
        if replay then label='REPLAY' end
        if k==hot then box(x-10,211,replay and 73 or compact and 72 or 60,20,3,0x366362) end
        U.button(x,221,k)
        U.icon(id,x+19,221,paper)
        text(label,x+(replay and 44 or compact and 46 or 39),221,k==hot and p.gold or paper)
    end
    box(276,213,24,10,4,0x788797)
    rect(284,215,3,6,paper)
    rect(290,215,3,6,paper)
    text(webLetter and not webPad() and 'ESC' or 'START',288,227,paper)
end
return U
