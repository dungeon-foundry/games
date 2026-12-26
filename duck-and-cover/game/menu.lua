local I=require "ink"
local G=love.graphics
local A=require "art"
local maps=require "worlds"
local rect,box,oval,line,star=I.rect,I.box,I.oval,I.line,I.star
local dark,white,gold,mint,blue=I.ink,I.white,I.gold,I.mint,I.blue
local text,center,sprite=I.text,I.center,A.draw
local floor,sin=math.floor,math.sin

local function panel(x,y,w,h)
    box(x-2,y-2,w+4,h+6,dark)
    box(x,y,w,h,"66709d")
    box(x+1,y+1,w-2,h-3,"29294f")
    rect(x+4,y+1,w-8,1,"97a8c9")
    for _,u in ipairs{x+3,x+w-5} do
        rect(u,y+4,2,2,blue) rect(u,y+h-6,2,2,"686a9e")
    end
end

local function backdrop()
    rect(0,0,320,240,"4bc7ea")
    rect(0,45,320,90,"61d7f0")
    rect(0,78,320,54,"90e7ed")
    rect(0,104,320,32,"c7f6da")
    oval(36,87,27,27,"fff990") oval(36,87,22,22,"ffdf58")
    for j=0,17 do
        local y=116+sin(j*3.4)*9
        oval(j*19,y,19,21,"3aaf9f")
        oval(j*19,y+10,22,20,"288f95")
        oval(j*19+5,y+17,18,16,"66c868")
    end
    rect(0,133,320,107,"127599") rect(0,130,320,11,"32c6c1")
    rect(0,130,320,2,"baffd8") rect(0,141,320,14,"1a9db3")
    oval(72,196,85,19,"0e536d") oval(72,190,82,19,dark)
    oval(72,188,80,18,"a9573e") oval(72,183,80,17,"f49e42")
    oval(72,179,80,17,"258951") oval(72,176,79,16,"81d947")
    oval(72,174,75,14,"ccf151")
    for _,v in ipairs{{11,175},{17,188},{30,182},{121,185},{140,175},{6,157}} do
        local x,y=v[1],v[2]
        line(x,y,x-5,y-6,"31a149") rect(x,y-5,2,6,"269753")
        oval(x,y-7,4,3,white) rect(x-2,y-8,4,3,"ff9e22")
    end
end

local scenery
local function scene(t)
    scenery=scenery or I.layer(nil,backdrop)
    G.setColor(1,1,1)
    G.draw(scenery)
    for j=0,4 do
        sprite("cloud",(j*107-floor(t/13))%402-45,17+j*16,false,2)
    end
    for i=0,58 do
        local x=(i*83+floor(t/4))%340-12
        local y=133+i*47%86
        if y<148 or y>215 or x>157 then
            rect(x,y,i%9+4,1,i%4==0 and "cefff4" or "40d2cd")
        end
    end
end

local function hero(x,y,hat,t,size)
    local bounce=floor(2*sin(t/15))
    local pose=t%233>225 and 4 or t%177<22 and 5 or 1
    oval(x,y+size*10,size*10,3,"679b35")
    sprite("duck1"..pose,x,y+bounce,false,size)
    sprite("hat"..hat,x,y+bounce-11*size,false,size)
    if t%177<24 then
        for j=-1,1 do
            local dx=x+size*11+3
            line(dx,y+j*4,dx+5,y+j*7,gold)
        end
    end
end

local function headline(s,x,y,size,c)
    for dx=-2,2,2 do
        for dy=-2,4,2 do center(s,x+dx,y+dy,dark,size) end
    end
    center(s,x,y+2,"ed772e",size)
    center(s,x,y,c,size)
    center(s,x+1,y,c,size)
end

local homeIcons={"peep","battle","wave","star","hat","pad","exit"}
local pauseIcons={"play","retry","pad","sound","clock","home","exit"}
local errorIcons={"retry","back","no"}
local function choice(s,x,y,w,active,icon)
    if active then
        box(x,y,w,15,"be6539") box(x,y-1,w,14,gold)
        rect(x+3,y,w-6,1,"fff5a4")
        A.arrow(x+6,y+6,dark)
    end
    box(x+12,y-1,18,15,dark)
    if icon=="exit" then
        sprite("disk",x+18,y+6) sprite("door",x+25,y+6)
    else sprite(icon,x+20,y+6) end
    text(s,x+34,y+3,active and dark or white)
end

local captions={yes="Pick",back="Back",door="To Exit",play="Play",home="Menu",retry="Replay",lock="Locked"}
local function controls(accept,other,side,action)
    rect(0,221,320,19,dark)
    sprite(accept,11,230) A.button("egg",30,230)
    text(action or captions[accept],45,227,white)
    sprite(other,121,230) A.button("kick",140,230)
    text(captions[other],155,227,white)
    if side then
        sprite(side,233,230)
        text("SELECT",248,227,white)
    else
        sprite("pad",252,230)
        A.chevrons(252,230,18,blue)
    end
end

local function preview(a)
    local d,t,row=a.data,a.time,a.row
    local y=175
    local phase=floor(t/40)%3
    if row==1 then
        sprite("egg11",179,y)
        A.arrow(197,y,gold)
        if phase==0 then
            sprite("crate"..math.ceil(d.stage/6).."0",217,y) sprite("peep",217,y-1)
        elseif phase==1 then sprite("range",217,y,false,2)
        else sprite("peep",217,y+sin(t/6),false,2) end
        A.arrow(240,y,gold)
        A.gate(266,y,phase==2,t)
        if floor(d.stars/2^(d.stage-1))%2==1 then sprite("star",291,y) end
        center(t%300<180 and maps[d.stage][1] or maps.worlds[math.ceil(d.stage/6)],233,192,white)
        local stage=(d.stage-1)%6+1
        for j=1,6 do rect(202+9*j,202,6,2,j==stage and gold or j<stage and mint or "645981") end
    elseif row==2 then
        sprite("duck11",181,y)
        sprite("range",202,y)
        for j=1,d.rivals do sprite("duck"..(j+1).."1",206+22*j,y+sin(t/6+j)*2,true) end
        center("<  RIVALS  >   "..d.wins.." WINS",233,194,white)
    elseif row==3 then
        sprite("wave",183,y,false,2)
        A.arrow(209,y,gold)
        for j=1,phase+1 do sprite("b"..(j%2),210+20*j,y+sin(t/7+j)) end
        center("ENDLESS / BEST "..d.waves,233,194,white)
    elseif row==4 then
        sprite("time",180,y,false,2)
        for j=1,5 do sprite("star",191+17*j,y+sin(t/8+j)*3) end
        center("15 STARS IN 90 SEC",233,194,white)
    elseif row==5 then
        for j=1,4 do sprite("hat"..((phase*3+j)%10+1),148+34*j,y+sin(t/8+j)) end
        center("WIN HATS + DRESS UP",233,194,white)
    elseif row==6 then
        A.button("egg",178,y) sprite("egg11",202,y)
        A.button("quack",248,y) sprite("shield",274,y,false,2)
        center("BUTTONS + TIPS",233,194,white)
    else
        sprite("disk",193,y,false,2) A.arrow(229,y,gold) sprite("door",267,y,false,2)
        center("KEEP STAGE + HATS",233,194,white)
    end
end

local function home(a)
    local d,t=a.data,a.time
    scene(t)
    headline("DUCK",76,10,5,white)
    headline("& COVER",76,55,3,gold)
    star(13,54,gold) star(140,46,white)
    hero(72,144,d.hat,t,3)
    sprite("peep",128,172+sin(t/10),true,2)
    sprite("egg1"..(1+floor(t/18)%3),24,166,true,2)
    panel(153,10,160,201)
    for j,label in ipairs(a.home) do
        local y=20+19*(j-1)
        local active=j==a.row
        choice(label,157,y,151,active,homeIcons[j])
        local suffix
        if j==2 or (j==1 and d.cleared>0) then
            local c=active and dark or blue
            center(j==1 and d.stage or d.rivals,285,y+3,c)
            A.chevrons(285,y+6,15,c)
        elseif j==1 then suffix="1"
        elseif j==3 then suffix=d.waves
        elseif j==4 then suffix=d.score
        elseif j==5 then suffix=maps.hats[d.hat] end
        if suffix then text(suffix,302,y+3,active and dark or blue,1,1) end
    end
    rect(163,156,140,1,"56608b")
    preview(a)
    controls("yes","door",d.mute==0 and "sound" or "mute",a.row<=4 and "Play" or a.row==7 and "Save + Exit" or "Open")
end

local guides={
    {title="Duck School",rows={
        {"A  EGG","Lay a timed egg"},
        {"D-PAD/STICK","Turn to hide"},
        {"B  KICK","Kick an egg or stun"},
        {"X  QUACK","Shield + stun"},
        {"Y  POP","Use the remote"},
        {"START","Pause / Save + Exit"},
        {"SELECT","Sound on / off"},
    }},
    {title="Peep Patrol",rows={
        {"NEST","Blast it. Pick up the peep"},
        {"FOES","Catch them in a blast"},
        {"GATE","Clear foes + save peeps"},
        {"LOCK","Pop this crate for the gate"},
        {"STARS","Win without getting hit"},
        {"BATTLE","Escape the fizzy flood"},
        {"CHAOS","Grab 15 stars before time"},
    }},
    {title="Treats",rows={
        {"egg","Lay another egg"},{"range","Longer blasts"},{"speed","Faster feet"},
        {"punch","Break crates with B"},{"freeze","Freeze foes for 5 seconds"},
        {"remote","Y pops your eggs early"},{"ghost","Slip through crates + eggs"},
        {"rainbow","Also blast diagonally"},{"heart","Get two hearts back"},
    }},
}

local function help(a)
    local page=guides[a.page]
    local tick=a.time
    panel(12,9,296,201)
    center(page.title,160,20,gold,2)
    if a.page==1 then
        local actions={"egg","move","kick","quack","remote","start","select"}
        local art={"egg11","speed","boot","shield","remote","pause","sound"}
        for j,v in ipairs(page.rows) do
            local y=25+j*22
            local key=actions[j]
            if j==2 then
                rect(21,y-2,11,5,white) rect(24,y-5,5,11,white)
                oval(40,y,5,5,"67658e") oval(41,y-1,3,3,white)
            elseif j<6 then A.button(key,33,y)
            else
                box(20,y-3,11,7,j==7 and white or "67658e")
                box(34,y-3,11,7,j==6 and white or "67658e")
            end
            A.arrow(50,y,gold)
            sprite(art[j],65,y)
            text(v[1],84,y-3,mint)
            text(v[2],154,y-3,white)
        end
    elseif a.page==2 then
        local first={"crate10","egg11","peep","lock","heart","wave","time"}
        local last={"peep","b0","gate","gate","star","duck11","star"}
        for j,v in ipairs(page.rows) do
            local y=25+j*22
            sprite(first[j],33,y)
            if j==1 then sprite("peep",33,y) end
            A.arrow(51,y,gold)
            if last[j]=="gate" then A.gate(68,y,true,tick)
            else sprite(last[j],68,y) end
            if j==2 and tick%80>39 then sprite("range",68,y,false,2) end
            text(v[1],87,y-3,mint)
            text(v[2],136,y-3,white)
        end
    else
        local phase=floor(tick/30)%3
        for j,v in ipairs(page.rows) do
            local y=28+j*17
            sprite(v[1],35,y)
            A.arrow(51,y,blue)
            text(v[2],130,y-3,white)
            if j==1 then
                for n=1,phase+1 do sprite("egg",56+n*13,y) end
            elseif j==2 then
                for n=0,phase+1 do sprite("range",68+n*11,y) end
            elseif j==3 then
                sprite("peep",67+floor(tick/2)%39,y)
            elseif j==4 or j==6 then
                A.button(j==4 and "kick" or "remote",71,y)
                sprite(phase==2 and "range" or j==4 and "punch" or "egg",97,y)
            elseif j==5 then
                sprite("b0",78,y,false,.75)
                rect(71,y-5,15,12,blue,.45)
                sprite("freeze",87,y-2)
            elseif j==7 then
                box(78,y-6,13,13,"d47736") sprite("ghost",65+floor(tick/2)%42,y)
            elseif j==8 then
                for k=-1,1 do star(82+k*6,y+k*5,gold) star(82+k*6,y-k*5,I.red) end
            else
                for k=0,2 do sprite("heart",72+k*10,y) end
            end
        end
    end
    for j=1,3 do box(142+j*9,198,5,5,j==a.page and gold or "615a89") end
    controls(a.page==3 and "yes" or "play","back",nil,a.page==3 and "Done" or "Next")
end

local function finale(a)
    local t=a.time
    scene(t)
    headline("HOME SAFE!",157,14,4,white)
    for j=0,3 do
        local r=(t+j*15)%60
        if r<38 then
            local x,y=26+j*83,76+18*(j%2)
            for k=1,12 do
                local angle=k*math.pi/6+j
                star(x+r*math.cos(angle),y+r*math.sin(angle)+r*r/60,A.spectrum[(k+j)%7+2])
            end
        end
    end
    hero(72,134,7,t,4)
    panel(156,74,148,69)
    center("30 / 30",230,85,gold,2)
    for j=1,5 do sprite("hat"..(j+2),156+j*25,115) end
    center("STAR CROWN WON!",230,127,mint)
    for j=0,6 do
        local x=330-(j*30+floor(t/4))%210
        sprite("peep",x,175+math.sin(j+t/7)*3,true,2)
    end
    controls("retry","home")
end

local function results(a)
    local g=a.game
    if g.mode=="adventure" and g.level==30 and g.state=="won" then finale(a) return end
    local won=g.state=="won"
    local title=won and "Stage Clear!" or "Try Again!"
    local line1=won and "Peep parade!" or "X shields you from blasts"
    local advance=won and g.mode=="adventure"
    local again=advance and "Next Stage" or won and "Replay" or "Retry"
    if g.mode=="survival" then
        title="Wave "..g.wave
        line1="Best clear / "..a.data.waves
    elseif g.mode=="battle" then
        title=won and "Top Duck!" or #g.enemies==0 and "Tie!" or "Outquacked!"
        line1=a.data.wins.." battle wins"
    elseif g.mode=="chaos" then
        title=won and "Star Duck!" or "Time to shine"
        line1=won and ("Score "..g.score.." / Best "..a.data.score) or g.stars.."/15 stars"
    elseif won then
        line1=g.hits==0 and "Clean splash! + Star" or (g.rescued==1 and "One peep home safe" or g.rescued.." peeps home safe")
    end
    panel(54,47,212,145)
    center(title,160,59,gold,2)
    sprite(won and "yes" or "no",68,65)
    center(line1,160,79,white)
    if a.reward then
        sprite("hat"..a.reward,160,115,false,2)
        center("Won / "..maps.hats[a.reward],160,132,mint)
        sprite("hat",91,134)
    else
        sprite("duck1"..(won and 5 or 4),160,125,false,2)
        sprite("hat"..g.player.hat,160,103,false,2)
    end
    choice(again,100,151,124,true,advance and "play" or "retry")
    A.button("egg",84,157)
    A.button("kick",84,177)
    sprite("home",120,177)
    text("Main Menu",134,174,blue)
    if won then
        for j=1,38 do
            local x,y=j*79%320,(a.time+j*31)%240
            if y<42 or y>198 or x<48 or x>272 then star(x,y,j%2==1 and mint or gold) end
        end
    end
end

return function(a)
    local screen=a.screen
    if screen=="home" then home(a)
    elseif screen=="hats" then
        scene(a.time)
        hero(72,134,a.hat,a.time,5)
        panel(155,30,158,156)
        center("HATS",234,46,gold,2)
        center(maps.hats[a.hat],234,81,white)
        A.chevrons(233,84,54,blue)
        sprite("hat"..a.hat,234,119,false,3)
        local unlocked=a:unlocked(a.hat)
        sprite(unlocked and "yes" or "lock",234,143)
        center(unlocked and "A  WEAR IT!" or a.hint[a.hat],234,159,mint)
        controls(unlocked and "yes" or "lock","home",nil,unlocked and "Wear")
    elseif screen~="play" then
        rect(0,0,320,240,"101331",.72)
        if screen=="help" then help(a)
        elseif screen=="result" then results(a)
        else
            local pause=screen=="pause"
            panel(66,26,188,182)
            center(pause and "Paused" or "Save Failed",160,43,gold,2)
            sprite(pause and "pause" or "no",pause and 108 or 83,50)
            controls("yes",pause and "play" or "back",a.data.mute==0 and "sound" or "mute")
            if not pause then
                center("Keep both save files.",160,72,white)
                center("Retry or leave unsaved.",160,84,white)
            end
            for j,label in ipairs(a[screen]) do
                local y=pause and 47+j*17 or 86+j*19
                local icon=(pause and pauseIcons or errorIcons)[j]
                if icon=="sound" then
                    label=label..(a.data.mute==0 and " On" or " Off")
                    if a.data.mute==1 then icon="mute" end
                elseif icon=="clock" then label=label..(a.meter and " On" or " Off") end
                choice(label,84,y,152,a.row==j,icon)
            end
            center(pause and "Retry starts fresh" or "B  Go back",160,192,blue)
        end
    end
    if a.muteTime and a.time<a.muteTime then
        box(119,28,82,14,dark)
        sprite(a.data.mute==1 and "mute" or "sound",129,35)
        center(a.data.mute==1 and "Sound Off" or "Sound On",167,32,mint)
    end
    if screen~="play" and screen~="failure" then
        local message,icon
        if a.data.locked then message,icon="Save locked / Restore backup","no"
        elseif a.failed then message,icon="Save failed / Retry on exit","no"
        elseif a.data.recovered then message,icon="Recovered backup","yes" end
        if message then
            box(58,205,204,15,dark)
            center(message,175,209,white)
            sprite("disk",70,212) sprite(icon,85,212)
        end
    end
end
