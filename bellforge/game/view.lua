local G=require 'game'
local rooms=require 'rooms'
local P=require 'pixel'
local S=require 'scenery'
local actors=require 'actors'
local lg=love.graphics
local rect,box,oval,line,text,ring=P.rect,P.box,P.oval,P.line,P.text,P.ring
local sin,cos,pi=math.sin,math.cos,math.pi
local ink,navy,gold,cream,mint,red=0x100f22,0x262540,0xffbd47,0xfff0cf,0x65ffe1,0xff5062
local V={}
local bg,stage,sky,cached
function V.load()
    lg.setDefaultFilter('nearest','nearest')
    bg,stage,sky=lg.newCanvas(320,240),lg.newCanvas(320,240),lg.newCanvas(320,240)
    P.bake(sky,S.sky)
    cached=nil
end

local function face(k) return webFace and webFace(k) or k end
local function heart(x,y,full)
    local c=full and red or 0x554561
    rect(x-3,y-3,3,2,c) rect(x+1,y-3,3,2,c)
    for i=0,3 do rect(x-3+i,y-1+i,7-i*2,1,c) end
    if full then rect(x-2,y-2,1,1,cream) end
end
local function badge(k,x,y)
    local c=k=='A' and gold or k=='B' and red or k=='X' and mint or 0x8c86ab
    box(x-6,y-6,13,13,4,c) text(face(k),x,y,ink)
end
local function action(k,x,y,label)
    badge(k,x,y)
    if k=='A' then
        line(x+10,y+3,x+17,y-4,2,cream) line(x+10,y-1,x+14,y+3,1,gold)
    elseif k=='B' then ring(x+14,y,4,mint) rect(x+9,y-2,6,2,mint)
    else ring(x+14,y,5,mint,2) ring(x+14,y,2,cream) end
    text(label,x+23+(#label*6-1)/2,y,cream)
end

local function map(g,x,y,w,h)
    local function point(r) return x+(r.x-1)*w,y+(r.y-1)*h end
    for _,r in ipairs(g.map) do
        local u,v=point(r)
        if r.links[2] then rect(u,v,w,1,0x9b85a1) end
        if r.links[3] then rect(u,v,1,h,0x9b85a1) end
    end
    for i,r in ipairs(g.map) do
        local u,v=point(r)
        local done=g.s.marks:sub(i,i)~='0'
        local c=done and 0x4abcae or r.boss and red or r.treasure and gold or 0x776b8f
        if i==g.s.room then
            rect(u-3,v-2,7,5,cream)
            rect(u-2,v-1,5,3,sin(g.clock*8)>0 and mint or ink)
        elseif r.boss then
            rect(u-1,v-2,3,5,c) rect(u-2,v-1,5,3,c)
        else rect(u-2,v-1,5,3,c) end
    end
end
local function hud(g)
    local h=g.hero
    rect(0,0,320,29,ink) rect(0,28,320,1,0x755242)
    for i=1,h.max do heart(9+(i-1)%9*9,8+math.floor((i-1)/9)*8,h.hp>=i) end
    local ready=h.charge>=100
    badge('X',98,14)
    box(108,11,45,7,1,0x3b4163)
    rect(109,12,math.floor(h.charge*.43),5,ready and cream or mint)
    text(ready and 'READY!' or 'CHIME',130,6,ready and gold or mint)
    rect(109,21,math.floor(43*(1-math.max(h.rollCD,0)/.67)),2,0xa299e2)
    S.bell(165,14,1,true)
    text(g.s.depth..'/3',193,14,gold,2)
    map(g,231,4,13,5)
    rect(0,220,320,20,ink) rect(0,220,320,1,0x845341)
    action('A',13,230,'SLASH') action('B',82,230,'ROLL') action('X',144,230,'CHIME')
    if G.canRing(g) then text(face('A')..' RING BELL',256,230,gold)
    elseif g.clear and g.room.boss then text('BELL AT CENTER',256,230,gold)
    elseif g.room.treasure and not g.clear then text(face('A')..' OPEN CHEST',256,230,gold)
    elseif g.clear then text('FOLLOW ARROWS',258,230,mint)
    elseif g.room.boss then text(g.room.waves[1][1]:upper(),258,230,red,2)
    else text('WAVE '..g.wave..'/'..#g.room.waves,256,230,cream) end
    if g.t<1.6 and g.s.room==1 and not g.clear then
        box(93,56,134,14,3,ink)
        text(rooms.names[g.s.depth],160,63,gold)
    end
end

local function arc(x,y,r,a,width,c,size)
    local steps=math.ceil(r*width*2)
    for i=0,steps do
        local b=a-width+i*2*width/steps
        rect(x+cos(b)*r,y+sin(b)*r,size,size,c)
    end
end
local function warnings(g)
    for _,v in ipairs(g.room.vents) do
        local t=#g.enemies>0 and v.phase or 0
        local c=t>2.65 and 0xffcc48 or t>1.85 and red or 0x6e4a4b
        oval(v.x,v.y,14,10,ink)
        for i=-2,2 do
            local len=8-math.abs(i)*2
            rect(v.x+i*5-1,v.y-len,3,len*2,c)
            if t>2.65 then
                local h=9+math.floor(4*sin(g.t*24+i))
                rect(v.x+i*5-2,v.y-h,4,h,0xff612f)
                rect(v.x+i*5-1,v.y-h+3,2,h-2,cream)
            end
        end
        if t>1.85 then ring(v.x,v.y,16,c) text('!',v.x,v.y-15,cream,2) end
    end
    for _,b in ipairs(g.blasts) do
        ring(b.x,b.y,b.r,red) ring(b.x,b.y,b.r-1,gold,3)
        ring(b.x,b.y,b.r*math.max(0,1-b.t),red,3)
        text('!',b.x,b.y,cream,2)
    end
    for _,e in ipairs(g.enemies) do
        if e.wind then
            if e.action=='rush' or e.action=='shot' or e.action=='fan' then
                local n=e.action=='fan' and 2 or 0
                for j=-n,n do
                    local a=e.face+j*.29
                    for i=10,e.action=='rush' and 128 or 90,5 do
                        local x,y=e.x+cos(a)*i,e.y+sin(a)*i
                        if x<16 or x>304 or y<50 or y>208 then break end
                        rect(x,y,2,2,e.wind<.24 and cream or red)
                    end
                end
            elseif e.action=='bite' or e.action=='nova' then
                ring(e.x,e.y,e.action=='bite' and 24 or 32,red,3)
            end
        end
    end
end

local function fight(g)
    for _,e in ipairs(g.enemies) do
        actors.draw(e.kind,e.x,e.y,g.t,e.face,e.moving,e.flash>0,
            e.wind and math.min(1,1-e.wind) or e.dash and 1 or 0)
        if e.guard then arc(e.x,e.y,20,e.face,1.3,mint,2) end
        if e.wind then
            local y=e.y-(e.big and 31 or 18)
            box(e.x-4,y-6,9,12,2,ink)
            text('!',e.x,y,e.wind<.24 and cream or red,2)
        end
        if e.big then
            box(105,33,110,9,3,ink)
            rect(108,36,math.ceil(104*e.hp/e.max),3,red)
        elseif e.hp<e.max then
            rect(e.x-6,e.y+10,13,3,ink)
            rect(e.x-5,e.y+11,math.ceil(11*e.hp/e.max),1,red)
        end
    end
    local h=g.hero
    local attack=h.swing>0 and 1-h.swing/.19 or 0
    if h.roll>0 then
        ring(h.x,h.y,13,mint,2)
        for i=-1,1 do
            local x=h.x-16*cos(h.face)+i*4*sin(h.face)
            local y=h.y-16*sin(h.face)-i*4*cos(h.face)
            line(x,y,x-9*cos(h.face),y-9*sin(h.face),1,mint)
        end
    end
    if attack>0 then
        local a=h.aim+(attack-.5)*2.8
        local span=math.min(attack*1.4,.85)
        arc(h.x,h.y,h.reach,a-span,span,gold,2)
        arc(h.x,h.y,h.reach-2,a-span*.7,span*.7,cream,2)
        arc(h.x,h.y,h.reach-5,a-span*.45,span*.45,gold,1)
    end
    actors.draw('hero',h.x,h.y,g.t,attack>0 and h.aim or h.face,h.moving,
        h.flash>0 or h.safe>0 and g.t>.7 and math.floor(g.t*12)%2==1,attack)
    for _,b in ipairs(g.bullets) do
        oval(b.x,b.y,5,5,ink) oval(b.x,b.y,4,4,red) oval(b.x,b.y,2,2,cream)
    end
    if g.pulse then
        local p=g.pulse
        ring(p.x,p.y,p.t*330,mint)
        ring(p.x,p.y,p.t*317,cream,2)
    end
    for _,p in ipairs(g.fx) do
        rect(p.x,p.y,p.life>.1 and 2 or 1,2,p.c)
    end
end
local function title(g)
    P.blit(sky,0,0)
    for i=1,28 do rect(35+(i*79+sin(i+g.clock)*5)%250,16+(i*31-g.clock*9)%170,2,2,cream) end
    local word=g.panel=='victory' and 'YOU WIN!' or 'BELLFORGE'
    for i=-2,2 do
        text(word,160+i,46,ink,5) text(word,160,46+i,ink,5)
    end
    text(word,160,47,0x913439,5) text(word,160,44,gold,5)
    text(word,160,42,cream,5)
    box(78,64,164,15,4,ink)
    text(g.panel=='victory' and 'ALL THREE BELLS SING!' or 'WAKE THE THREE BELLS',160,72,gold)
    for i=-1,1 do
        S.bell(160+i*28,95+sin(g.clock*3+i)*2,1,i+2<g.s.depth)
    end
    lg.push()
    lg.translate(160,123) lg.scale(2,2)
    actors.draw('hero',0,0,g.clock,0,false,false,0)
    lg.pop()
end
local function panel(g)
    local p=g.panel
    local top=155
    if p~='title' and p~='victory' then
        lg.setColor(.024,.02,.1,.69) lg.rectangle('fill',0,0,320,240)
        box(41,32,238,181,6,ink) box(43,34,234,177,5,0xa96443)
        box(44,35,232,175,5,navy) box(48,39,224,167,4,ink)
        local names={pause='PAUSED',lost='TRY AGAIN!',leave='LEAVE UNSAVED?',new='START OVER?',
            treasure='PICK A GIFT',bell='BELL AWAKE!'}
        text(names[p],160,57,gold,2)
        top=118
        if p=='pause' then
            map(g,78,73,11,8)
            text(rooms.names[g.s.depth],207,77,cream)
            text('GOLD  CHEST',207,90,gold)
            text('RED   BELL',207,101,red)
        elseif p=='lost' then
            text('ROLL THROUGH RED ATTACKS',160,85,cream)
            text('TRY ROOM REFILLS YOUR HEARTS',160,99,mint)
        elseif p=='treasure' then
            S.chest(160,84)
            local desc={'','MORE REACH AND POWER','RAISE YOUR HEART LIMIT','CHARGE FASTER AND HIT HARDER'}
            if g.cursor>0 then text(desc[g.room.offers[g.cursor]],160,106,mint) end
        elseif p=='bell' then
            S.bell(160,87,2,true)
            text(rooms.names[g.s.depth],160,111,cream)
            top=132
        else
            text(p=='new' and 'REPLACE THIS RUN?' or 'SAVE FAILED',160,87,red)
        end
    end
    if p=='victory' or p=='bell' then
        for i=1,36 do
            local x,y=(i*41+sin(g.clock*4+i)*6)%320,(i*71+g.clock*32)%207
            if x<70 or x>250 then
                rect(x,y,2,3,i%2==0 and gold or mint)
            end
        end
    end
    for i,label in ipairs(G.options(g)) do
        local y=top+(i-1)*18
        local selected=g.cursor==i
        box(84,y-8,152,17,3,ink)
        box(85,y-7,150,15,2,selected and gold or navy)
        if selected then
            for j=-3,3 do rect(91,y+j,5-math.abs(j),1,ink) end
        end
        text(label,160,y,selected and ink or cream,#label<=10 and 2 or 1)
    end
    rect(0,215,320,25,ink)
    for _,b in ipairs{{'X',0,-12},{'B',0,12},{'Y',-13,0},{'A',13,0}} do
        badge(b[1],32+b[2],217+b[3])
    end
    if g.cursor==0 then text('UP/DOWN TO CHOOSE',118,226,mint)
    else action('A',62,226,'PICK') end
    if p=='pause' or p=='leave' or p=='new' then action('B',129,226,'BACK')
    elseif p=='title' then text('START PAUSE',157,226,mint) end
    text(g.s.mute and 'SELECT SOUND ON' or 'SELECT MUTE',253,226,cream)
end

function V.draw(g)
    local splash=g.panel=='title' or g.panel=='victory' or not g.room or g.s.depth==4
    if not splash and cached~=g.room then
        cached=g.room
        P.bake(bg,function() S.build(g) end)
    end
    P.bake(stage,function()
        if splash then title(g)
        else
            lg.push()
            if g.shake>0 then lg.translate(math.floor(2*sin(g.t*117)),math.floor(2*cos(g.t*91))) end
            P.blit(bg,0,0) S.animate(g)
            warnings(g) fight(g)
            lg.pop()
            hud(g)
        end
        if g.panel then panel(g) end
        if g.warning then box(2,30,40,13,3,ink) text('SAVE !',22,37,red) end
        if g.s.mute and not g.panel then
            box(211,8,12,12,3,ink)
            line(214,11,219,16,1,red) line(219,11,214,16,1,red)
        end
    end)
    lg.setColor(1,1,1)
    lg.draw(stage,0,0,0,2,2)
end
return V
