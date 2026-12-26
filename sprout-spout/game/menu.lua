local p = require 'pixel'
local ui = require 'ui'
local game = require 'game'
local gardens = require 'gardens'
local friends = require 'friends'
local M = {}
local oval,rect,box,line,text=p.oval,p.rect,p.box,p.line,p.text
local ink,paper,gold=p.ink,p.paper,p.gold

local function icon(id,x,y,c)
    if id=='beds' then
        for i=-1,1,2 do
            for j=-1,1,2 do box(x+i*4-3,y+j*4-3,7,7,1,c) end
        end
    elseif id=='quit' then
        rect(x-10,y-8,11,17,c)
        rect(x-8,y-6,7,15,ink)
        rect(x-6,y-1,12,3,c)
        ui.arrow(x+7,y,2,c)
    elseif id=='save' then
        box(x-7,y-7,15,15,2,c)
        rect(x-3,y-7,8,6,ink)
        rect(x+1,y-6,2,4,c)
        rect(x-4,y+2,9,6,ink)
        rect(x-3,y+3,7,3,c)
    elseif id=='lock' then
        box(x-5,y-7,11,12,3,c)
        box(x-3,y-5,7,9,2,ink)
        box(x-7,y-1,15,10,1,c)
        rect(x-1,y+2,3,4,ink)
    elseif id=='stick' then
        box(x-8,y+3,17,5,1,c)
        line(x,y+3,x+3,y-4,2,c)
        oval(x+4,y-5,4,4,c)
    elseif id=='pad' then
        rect(x-3,y-9,7,19,c)
        rect(x-9,y-3,19,7,c)
        rect(x-1,y-1,3,3,ink)
    else ui.icon(id,x,y,c) end
end

local function choice(y,id,label,active)
    if active then
        box(153,y-11,139,23,3,gold)
        box(155,y-9,135,19,2,ink)
        ui.arrow(162,y,2,gold)
    end
    local c=active and gold or paper
    if id=='quit' then icon('save',181,y,c) icon(id,204,y,c)
    elseif id=='discard' then
        icon('save',181,y,c)
        line(174,y+6,186,y-7,2,0xff6564)
        icon('quit',204,y,c)
    elseif id=='mute' or id=='sound' then ui.speaker(191,y,id=='mute')
    else icon(id,191,y,c) end
    text(label,249,y,c,2)
end

local function back()
    ui.button(95,197,'A')
    ui.arrow(112,197,2,paper)
    ui.button(200,197,'B')
    ui.icon('undo',219,197,paper)
end

local function help(g)
    text('PAUSE',160,36,paper,2)
    rect(143,52,1,129,0x596884)
    ui.button(84,69,'X')   icon('rotate',84,50,0x70dbff)
    ui.button(84,117,'B')  icon('undo',84,136,gold)
    ui.button(59,93,'Y')   icon(g.mode=='run' and 'next' or 'water',38,93,paper)
    ui.button(109,93,'A')  icon('put',130,93,0xff7862)
    icon('pad',49,165,paper)
    icon('stick',79,165,paper)
    for i=1,4 do
        ui.arrow(112+({0,8,0,-8})[i],165+({-8,0,8,0})[i],i,0xa0e880)
    end
    choice(61,'next','GO',g.choice==1)
    choice(88,'beds','BEDS',g.choice==2)
    choice(115,'rotate','AGAIN',g.choice==3)
    choice(142,g.mute and 'mute' or 'sound','SOUND',g.choice==4)
    choice(169,'quit','QUIT',g.choice==5)
    back()
end

local function map(g)
    local limit=game.unlocked(g)
    local page=math.ceil(g.pick/gardens.page)
    if g.pick==gardens.remix then
        ui.die(160,63)
        text('MIX',160,88,gold,2)
        p.star(121,118,true)
        text(g.streak,152,118,paper,2)
        p.star(121,150,true) p.star(105,150,true) p.star(89,150,true)
        text(g.record,152,150,gold,2)
    else
        icon('beds',114,36,gold)
        text(page..' / '..gardens.count/gardens.page,171,36,paper,2)
        for j=0,gardens.page-1 do
            local n=(page-1)*gardens.page+j+1
            local x,y=64+64*(j%4),72+45*math.floor(j/4)
            box(x-29,y-21,58,42,4,g.pick==n and gold or 0x58657c)
            box(x-27,y-19,54,38,3,g.pick==n and 0x277567 or ink)
            if n>limit then icon('lock',x,y,0x697b94)
            else
                text(n,x,y-8,paper,2)
                for k=1,3 do p.star(x+(k-2)*16,y+9,k<=(g.best[n] or 0)) end
            end
        end
    end
    if limit>gardens.page then
        ui.arrow(25,114,4,gold) ui.arrow(295,114,2,gold)
    end
    back()
end

local function finish(g)
    local stars=0
    for _,n in ipairs(g.best) do stars=stars+n end
    text('YAY!',160,43,gold,3)
    for i=-1,1 do p.star(160+i*20,72+math.abs(i)*5,true) end
    for i=0,11 do
        local x,y=36+i%3*13,46+math.floor(i/3)*31
        if i%2==0 then p.spark(x,y,p.paper) p.spark(320-x,y,gold) end
    end
    for i=-1,1 do
        local x=70+i*6
        line(x-2,77,x,69+math.abs(i)*2,4,gold)
        rect(x,69+math.abs(i)*2,2,2,0xff805a)
    end
    box(61,77,20,4,1,gold)
    friends.draw('cheer',70,115)
    friends.draw('wink',250,114)
    icon('beds',111,105,0x98eb8b)
    text(gardens.count..'/'..gardens.count,168,105,paper,2)
    p.star(110,132,true)
    text(stars..'/'..gardens.count*3,168,132,gold,2)
    ui.button(73,178,'A') ui.die(97,178) text('MIX',132,178,paper,2)
    ui.button(199,178,'B') icon('beds',222,178,paper)
end

function M.draw(g)
    p.color(0x10213e,.6)
    love.graphics.rectangle('fill',0,0,320,240)
    ui.frame(12,18,296,201)
    if g.panel=='pause' then help(g)
    elseif g.panel=='map' then map(g)
    elseif g.panel=='finish' then finish(g)
    else
        local error=g.panel=='error'
        local change=g.panel=='change'
        text(error and 'SAVE !' or change and 'BEDS ?' or 'AGAIN ?',160,53,gold,2)
        if error then
            icon('save',79,115,0xff7162)
            text('!',103,115,0xff7162,3)
            choice(99,'rotate','SAVE',g.choice==1)
            choice(134,'discard','QUIT',g.choice==2)
        else
            friends.draw('pour',80,119)
            choice(99,'undo','BACK',g.choice==1)
            choice(134,change and 'beds' or 'rotate','GO',g.choice==2)
        end
        back()
    end
end
return M
