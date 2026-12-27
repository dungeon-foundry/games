local P=require 'pixel'
local B=require 'board'
local G=require 'game'
local lg=love.graphics
local rect,box,oval,line,text=P.rect,P.box,P.oval,P.line,P.text
local navy,white,gold,mint=0x102843,0xfffae0,0xffda4a,0x68ffbe
local V={}
local function star(x,y,c)
    for i,w in ipairs{1,1,2,6,5,4,3,4,4,2} do
        if i<9 then rect(x-w,y+i-6,2*w+1,1,c)
        else rect(x-4,y+i-6,w-1,1,c) rect(x+5-w,y+i-6,w-1,1,c) end
    end
end
local function check(x,y,c)
    line(x-5,y,x-2,y+3,2,c) line(x-2,y+3,x+4,y-4,2,c)
end

local function harbor()
    rect(0,0,320,240,0x146995)
    rect(0,0,320,122,0x1889ab)
    rect(0,0,320,80,0x27aaba)
    rect(0,0,320,55,0x6ad4d3)
    rect(0,0,320,43,0xffdfac)
    rect(0,0,320,33,0xffab86)
    for x=0,320,14 do
        local h=(x*17%13)
        rect(x,42-h,14,h+1,0x84b0b4)
        rect(x+3,40-h,6,2,0x84b0b4)
        rect(x+2,43,9,2+h%3,0x4ab4bc)
    end
    for i=1,240 do
        local x,y=(i*93+i*i*7)%327-8,48+(i*79)%191
        rect(x,y,4+i%12,1+i%2,y<92 and 0x52c9cd or y<122 and 0x229db4 or 0x197ea3)
    end
    -- Striped light and its rocky spit.
    for i=0,4 do oval(3+i*6,45,7,3+i%3,0x25506c) end
    box(11,14,13,28,2,navy)
    rect(13,16,9,24,white)
    rect(13,24,9,6,0xe34839)
    rect(13,36,9,4,0xe34839)
    rect(16,18,3,4,navy) rect(16,31,3,3,navy)
    box(9,8,17,9,1,navy) rect(12,10,11,4,gold) rect(15,10,5,4,white)
    box(11,4,13,5,2,0xc3403c) rect(16,1,2,4,navy)
    for i=1,3 do rect(3+i*3,45+i*3,29-i*4,1,0xa0e3db) end
end

local function boat(x,y)
    oval(x,y+5,16,3,0x104975)
    rect(x-2,y-26,2,25,navy)
    for i=0,17 do
        rect(x,y-23+i,1+math.floor(i*.68),1,i<11 and white or 0xff7954)
        rect(x-4-math.floor(i*.45),y-23+i,1+math.floor(i*.45),1,0xffe6ac)
    end
    rect(x-1,y-26,9,3,0xff5746)
    box(x-15,y-4,30,8,3,navy) rect(x-15,y-4,30,2,white)
    rect(x-12,y-2,24,3,0xdb4941)
    rect(x-9,y+6,21,1,0x88e0de)
end

local function post(x,y)
    box(x-4,y-3,9,11,2,navy)
    rect(x-3,y-1,6,7,0x824138) rect(x-3,y,2,5,0xd78a52)
    rect(x-4,y+1,9,2,0xfbc176)
    oval(x,y-3,5,3,navy) oval(x,y-3,4,2,0xffcd83) oval(x,y-3,2,1,0xad5a39)
end

local function deck(x,y,i,edge)
    if edge then
        rect(x,y+24,26,10,0x0f4768)
        rect(x,y+24,26,7,navy) rect(x+1,y+24,24,5,0x874631)
        rect(x+2,y+26,22,1,0xc57442)
    end
    rect(x,y,26,26,0x97604b)
    for j=0,2 do
        local v=y+j*8+1
        rect(x+1,v,25,8,(i+j)%3==0 and 0xe7a869 or 0xf0b875)
        rect(x+1,v,25,1,0xffd993) rect(x+1,v+7,25,1,0xcf8d57)
        rect(x+4+(i*7+j*3)%10,v+4,6,1,0xe09e61)
        rect(x+2,v+3,1,1,0x996149) rect(x+24,v+3,1,1,0x996149)
    end
end
local function dock(x,y)
    oval(x,y,10,10,0x7d492d) oval(x,y,10,9,navy)
    oval(x,y,8,8,0x38f9f0) oval(x,y,5,5,0x146184)
    oval(x,y,3,3,0xb7784d)
    for i=-1,1,2 do
        rect(x-1,y+i*7-1,3,3,white) rect(x+i*7-1,y-1,3,3,white)
    end
end
local function crate(x,y,done)
    box(x-12,y-12,25,26,3,navy)
    box(x-10,y-10,21,22,1,0x793222)
    rect(x-10,y-10,21,19,0xe46a2e)
    rect(x-8,y-7,17,14,0x783623)
    for j=-7,5,4 do
        rect(x+j,y-6,3,12,0xb74d25) rect(x+j,y-6,1,11,0xd96124)
    end
    line(x-8,y-7,x+5,y+5,4,0x85341e)
    line(x-8,y-7,x+5,y+5,3,0xff9733)
    line(x-8,y+5,x+5,y-7,4,0x803021)
    line(x-8,y+4,x+5,y-8,3,0xffb643)
    line(x-7,y+4,x+5,y-8,1,0xffdd76)
    rect(x-10,y-10,21,2,0xffc653) rect(x-10,y-11,21,1,0xffe28d)
    rect(x-10,y+7,21,2,0xff9832)
    for _,u in ipairs{-10,8} do
        for _,v in ipairs{-10,7} do
            rect(x+u,y+v,3,3,0x63302a) rect(x+u+1,y+v,2,2,0xffd275)
        end
    end
    if done then
        oval(x,y,9,9,navy) oval(x,y,8,8,0x00805a) check(x,y,mint)
    end
end

local function puffin(x,y,face,t)
    oval(x,y+10,11,3,0x995738)
    lg.push() lg.translate(x,y) lg.scale(face,1)
    for _,u in ipairs{-6,1} do
        box(u,7,8,5,1,navy) rect(u+1,8,6,3,0xff7125)
    end
    if t%2<.85 then lg.translate(0,-1) end
    box(-9,-7,17,17,4,navy) box(-4,0,10,9,2,0xe2e7db)
    box(-9,0,7,7,2,0x284974) rect(-8,2,2,3,0x47638a)
    rect(-7,0,14,2,0xf34f30) rect(-8,1,4,3,0xe23922)
    oval(-1,-5,9,8,navy)
    box(-5,-10,11,10,3,white)
    box(1,-8,3,5,1,navy) rect(1,-8,1,2,0xffffff)
    rect(-3,-4,3,2,0xffac79)
    for i=0,7 do rect(5+i,-8+i,1,9-i,navy) end
    for i=0,5 do rect(6+i,-6+i,1,6-i,i<2 and gold or 0xff7320) end
    rect(7,-2,4,1,0xe74116)
    box(-9,-17,16,8,3,navy) box(-8,-16,14,7,2,gold)
    rect(-6,-15,6,2,0xfffa98) rect(-8,-12,14,2,0xf89a19)
    box(-12,-11,22,4,1,navy) rect(-11,-10,20,2,0xffc21b)
    rect(-8,-10,14,1,0xfff685)
    lg.pop()
end

local function special(x,y,tile)
    if tile=='~' then
        box(x-13,y-13,26,26,2,0x367db2)
        box(x-12,y-12,24,23,2,0x76e0ff)
        rect(x-10,y-11,20,2,0xdfffff)
        line(x-10,y+2,x+1,y-9,3,0xbbfaff)
        line(x-6,y+6,x+6,y-6,1,white)
        line(x+3,y+8,x+9,y+2,2,0xceffff)
    elseif tile=='o' then
        box(x-13,y-13,26,26,2,0x72392a)
        box(x-11,y-10,22,22,2,0x0b1936)
        for i=-9,7,5 do
            rect(x+i,y-12,3,2,gold) rect(x+i,y+10,3,2,gold)
        end
        rect(x-8,y+5,9,2,0x265687) rect(x+1,y+2,6,2,0x265687)
    elseif tile=='!' then
        box(x-12,y-10,25,22,3,navy)
        box(x-10,y-9,21,17,3,0x9d306a)
        box(x-10,y-10,21,15,3,0xff75b9)
        for j=-5,5 do
            local r=5-math.abs(j)
            rect(x-r,y-2+j,2*r+1,1,navy)
        end
    end
end

local function gate(x,y,open)
    for _,u in ipairs{-12,9} do
        rect(x+u,y-12,4,25,navy)
        for v=-10,8,6 do rect(x+u+1,y+v,2,3,open and mint or 0xff77c4) end
    end
    if not open then
        for i=-7,6,6 do
            rect(x+i,y-11,4,22,navy) rect(x+i+1,y-11,2,21,0xc83579)
        end
        for _,v in ipairs{-12,8} do
            rect(x-11,y+v,23,5,navy) rect(x-10,y+v+1,21,2,0xff77c4)
        end
        for j=-6,6 do
            local r=6-math.abs(j)
            rect(x-r,y+j,2*r+1,1,0xff90cd)
            if r>=2 then rect(x-r+2,y+j,2*r-3,1,navy) end
        end
    end
end

local scenery,room
function V.load()
    lg.setDefaultFilter('nearest','nearest')
    scenery=lg.newCanvas(320,240)
end

local function face(k) return webFace and webFace(k) or k end
local function panel(g)
    lg.setColor(.02,.08,.2,.6) lg.rectangle('fill',0,0,320,240)
    box(47,36,226,172,6,navy) box(50,39,220,166,5,0x22547a)
    local map=g.panel=='rooms'
    local leave=g.panel=='leave'
    text(leave and 'LEAVE UNSAVED?' or map and 'ROOMS' or 'PAUSE',160,55,gold,2)
    if map then
        for i=1,20 do
            local x,y=88+(i-1)%5*36,79+math.floor((i-1)/5)*28
            box(x-16,y-12,32,25,2,i==g.cursor and gold or navy)
            text(i<=#g.best+1 and i or '-',x,y-2,i==g.cursor and navy or white,2)
            if g.best[i] then
                lg.push() lg.translate(x,y+7) lg.scale(.65)
                local c=i==g.cursor and navy or (g.best[i]==2 and gold or mint)
                if g.best[i]==2 then star(0,0,c) else check(0,0,c) end
                lg.pop()
            end
        end
    else
        for i,item in ipairs(leave and G.leave or G.menu) do
            local y=61+i*24
            if g.cursor==i then box(76,y-10,168,20,3,gold) end
            if g.readonly and i==4 then item='EXIT' end
            text(item,160,y,g.cursor==i and navy or white,2)
        end
    end
    for k,pos in pairs({B={0,8},A={9,0},X={0,-8},Y={-9,0}}) do
        local x,y=73+pos[1],186+pos[2]
        oval(x,y,4,4,navy)
        text(face(k),x,y,white)
    end
    local restart=leave and '' or '   '..face('X')..' RESTART'
    text(face('A')..' PICK   '..face('B')..' BACK'..restart,177,186,white)
end

function V.draw(g)
    local t=love.timer.getTime()
    local b,s=g.b,g.s
    local x0,y0=160-13*b.w,121-13*b.h
    local function xy(i) return x0+(i%16-1)*26+13,y0+(math.floor(i/16)-1)*26+13 end
    if room~=b then
        room=b
        P.bake(scenery,function()
            harbor()
            for u=20,260,40 do
                for j=0,39 do
                    local v=222+math.floor(7*math.sin(math.pi*j/40))
                    rect(u+j,v,1,4,navy) rect(u+j,v+1,1,2,j%4==0 and 0xcf8553 or 0xffc880)
                end
                post(u,223)
            end
            post(300,223)
            for i=17,16*b.h+b.w do
                if b[i] then
                    local x,y=xy(i)
                    deck(x-13,y-13,i,not b[i+16])
                    special(x,y,b[i])
                    if b[i]=='.' then dock(x,y) end
                    if b[i]=='#' then
                        box(x-13,y-14,26,27,3,navy) box(x-11,y-13,22,23,2,0x33536c)
                        box(x-11,y-13,22,18,2,0x65819a) rect(x-9,y-12,18,2,0x9bb7be)
                        post(x,y-4)
                    end
                    if not b[i+16] and not b[i+1] then post(x+12,y+11) end
                    if not b[i+16] and not b[i-1] then post(x-13,y+11) end
                end
            end
        end)
    end
    lg.push() lg.scale(2)
    P.blit(scenery,0,0)
    for i=1,3 do
        local u,v=302+i*4-12,24+i*5+math.floor(math.sin(t*3+i))
        line(u-4,v-2,u,v,1,navy) line(u,v,u+4,v-2,1,navy)
    end
    boat(302,67+math.floor(math.sin(t*2)*2))
    boat(16,192+math.floor(math.cos(t*2)*2))
    for i=1,34 do
        local x,y=(i*85+math.floor(t*4))%320,55+i*53%166
        if x<x0-9 or x>320-x0+4 or y>240-y0+15 then rect(x,y,5+i%6,1,0x73ced4) end
    end
    local motion=g.motion
    local from=motion and motion.age<G.step and g.history[motion.index]
    if from then s=g.history[motion.index+1] or g.s end
    local moving=from and s.to
    local floorState=from or s
    if b.gate then
        local x,y=xy(b.gate)
        gate(x,y,B.open(b,floorState))
    end
    for i in pairs(floorState.filled) do
        local x,y=xy(i)
        for j=-9,9,6 do
            rect(x+j-2,y-13,5,26,0x995332)
            rect(x+j-2,y-12,4,23,0xffce81)
            rect(x+j-1,y-10,2,2,navy) rect(x+j-1,y+8,2,2,navy)
        end
    end
    local x,y=xy(s.player)
    if from then
        local p=motion.age/G.step
        local function between(i,j)
            local a,b=xy(i)
            local u,v=xy(j)
            return math.floor(a+(u-a)*p+.5),math.floor(b+(v-b)*p+.5)
        end
        x,y=between(from.player,s.player)
        if moving then crate(between(s.player,moving)) end
    end
    for i in pairs(s.boxes) do
        local x,y=xy(i)
        if moving~=i then
            crate(x,y,b[i]=='.')
            if i==b.plate then
                box(x-7,y-6,15,13,2,navy)
                for j=-5,5 do
                    local r=5-math.abs(j)
                    rect(x-r,y+j,2*r+1,1,0xff83c4)
                end
            end
        end
    end
    puffin(x,y,s.face or 1,t)
    box(34,3,252,22,4,navy)
    text('ROOM',53,14,white) text(g.n,79,14,gold,2)
    text('PUSH',108,14,white) text(s.pushes,138,14,mint,s.pushes<100 and 2 or 1)
    star(168,14,gold) text('PAR',191,9,gold) text(b.par,191,18,white,2)
    box(211,6,71,16,3,0x295a7e) text(face('B')..' UNDO',246,14,white)
    if not from and B.won(b,s) then
        local a=motion and motion.age-G.step
        if a and a<1 then
            for i=1,28 do
                local u=x+math.cos(i*5)*a*(40+i*3)
                local v=y-8-a*(90+i*4)+a*a*240
                rect(u,v,2,3,({mint,white,gold,0xff7361})[1+i%4])
            end
        end
        box(59,213,202,24,4,navy)
        if s.pushes<=b.par then star(75,225,gold) else check(75,225,mint) end
        text('DONE!  '..face('A')..' '..(g.n==20 and 'ROOMS' or 'NEXT'),166,225,white,2)
    end
    if g.panel then panel(g) end
    if g.warning then box(1,1,29,23,2,navy) text('SAVE',16,8,gold) text('!',16,18,gold,2) end
    lg.pop()
end
return V
