local Peak = require "peak"
local Menu = require "menu"
local floor,sin,cos=math.floor,math.sin,math.cos
local function round(x) return floor(x+.5) end

local function pose(g)
    if g.win and g.win<21 then return "leap" end
    if g.win and g.win>=26 then return g.win<49 and "toss" or "cheer" end
    if g.wall and g.vy>=0 then return "wall" end
    if not g.ground then
        if g.vy< -1.3 then return "leap" end
        return g.vy<1.4 and "float" or "fall"
    end
    if g.land>8 then return "land" end
    if math.abs(g.vx)>.15 then return "run"..(floor(g.steps/6)%4+1) end
    if g.age%161>=154 then return "blink" end
    if g.age%103<11 then return "flick" end
    return "idle"
end

local function burst(draw,x,y,t,n)
    for i=1,n do
        local a=i*6.283/n
        local r=(12+4*(i%3))*t
        draw(i%3==0 and "tiny" or "crumb",x+round(cos(a)*r),y+round(sin(a)*r-11*t+9*t*t),false,1-t)
    end
end

local function harbor(a,draw,y)
    local g=a.game
    local ready=true
    draw("harbor"..g.route.level,0,y)
    for i,data in ipairs(a.saves) do
        local x=26+(i-1)*40
        if data.lit and (data~=a.data or not g.win or g.win>=30) then
            draw("aura",x-9,y+15,false,.42)
            draw("signal",x-8,y+19)
        else ready=false end
    end
    local t=ready and math.min(1,math.max(0,((g.win or 120)-30)/72)) or 0
    local x=round(77+137*t)
    draw("boat",x,y+49+round(2*sin(g.age/14)))
    if t==1 then draw("heart",x+13,y+23+round(sin(g.age/9)*2))
    else
        for i=0,3 do
            draw(g.route.level==3 and "haze" or "fog",round((g.age*.21+i*102)%410)-94,y+27+i%2*20,false,.58*(1-t))
        end
    end
end

local function summit(a,draw,cam)
    local g=a.game
    local altar=g.route.ledges[g.route.top]
    local y=altar.y-cam
    if y<=-130 then return end
    local t=g.win or 0
    if t>=26 then harbor(a,draw,156) end
    draw("altar",altar.x,y)
    if t>=30 then
        for _,side in ipairs{-1,1} do
            draw("beam",side==1 and 165 or 101,y-5,side<0,.76)
        end
        draw("lens",145,y+23)
        if t<54 then burst(draw,160,y+34,(t-30)/24,18) end
        for i=1,12 do
            if Peak.hasFirefly(g,i) then
                local side=i<=6 and -1 or 1
                local d=math.min(1,(t-30)/25)
                local x=160+side*round((22+(i-1)%6*14)*d)
                draw("firefly",x-7,y+28+round(12*sin(g.age/12+i*4)*d))
            end
        end
    end
end

-- Midground landmarks in travel order, from the fish to the temple.
local landmarks={
    "koi","relic1","koi","relic1","lanterns","koi","relic1",
    "relic2","lanterns","relic2","relic1","lanterns","relic2",
    "relic3","koi","relic3","relic2","relic3","koi","relic3",
    "relic4","relic3","relic4","relic1","relic4","lanterns",
    "relic5","relic4","relic5","lanterns","relic4","relic5","relic4",
    "lanterns","relic6","relic5","lanterns","relic6","lanterns",
}
local offsets={35,166,88,195,54,113,7}

local function scenery(g,draw,cam)
    local height=Peak.scroll-cam
    if g.route.level>1 then
        local frost=g.route.level==2
        draw("ridge"..g.route.level,0,-16+floor(height/900))
        -- Wrap only after all 166 rows have scrolled off the top.
        for i=0,3 do
            local left=i%2==0
            local y=(i*107+floor(height*.65)+90)%428-166
            draw("edge"..g.route.level,left and -10 or 266,y,not left)
        end
        local dir=g.snow or 0
        for i=1,28 do
            local x=(i*89+floor(g.age*(dir~=0 and dir*2 or .17)))%340-18
            local y=(i*47+floor((frost and 1 or -1)*g.age/(2+i%4)-cam*.7))%256-8
            local key=frost and (dir~=0 and i%3==0 and "gust" or "snow") or "crumb"
            draw(key,x,y,dir<0,dir~=0 and 1 or .55)
        end
        return
    end
    local zone=math.min(6,1+floor(height/2400))
    local scroll=height%2400
    local y=-32+floor(scroll/75)
    draw("view"..zone,0,y)
    if zone<6 and scroll>2040 then
        draw("view"..(zone+1),0,-32,false,(scroll-2040)/360)
    end
    local offset=round(height*.65)
    for i=floor(offset/240),floor(offset/240)+1 do
        local key=landmarks[i+1]
        if key then
            local x=offsets[i%7+1]
            local y=offset-i*240+46
            if key=="koi" then
                x=x+round(22*sin(g.age/78))
                y=y+round(5*cos(g.age/37))
            end
            draw(key,x,y,i%2==0,.76)
        end
    end
    for i=1,18 do
        local x=(i*89+round(4*sin(g.age/89+i)))%320
        local v=floor(g.age/(5+i%4))
        local key=zone==1 and i%3==0 and "bubble" or i%4==0 and "tiny" or "mote"
        if zone==3 and i%2==0 then
            x=i%4==0 and 77+i%25 or 241+i%31
            v=-floor(g.age*1.6)
            key="drop"
        end
        local h=(i*47-v-floor(cam*.8))%256-15
        draw(key,x,h,false,.58+.23*sin(g.age/47+i*3))
    end
end

local function height(g,draw)
    local n=math.min(60,1+floor((14400-g.y)/240))
    draw("height",6,6)
    draw("glyph"..floor(n/10),24,11)
    draw("glyph"..(n%10),30,11)
    draw("glyph6",45,11)
    draw("glyph0",51,11)
end

local function tracker(g,draw,x,y)
    draw("tracker",x,y)
    draw("firefly",x+3,y+2)
    local count=0
    for i=1,#g.route.fireflies do
        local found=Peak.hasFirefly(g,i)
        if found then count=count+1 end
        local mark=found and "found" or i<=g.passed and "missed" or "ahead"
        draw(mark,x+52+(i-1)*9,y+5)
    end
    draw("glyph"..floor(count/10),x+20,y+5)
    draw("glyph"..(count%10),x+26,y+5)
end

local function cracked(g,draw,p,y)
    local age=Peak.crackAge(g,p)
    local left=p.crack-age
    if left>0 then
        draw("stone48",p.x,y)
        draw("crack",p.x+17,y)
        if age>=0 then
            draw("crack",p.x+4,y,true)
            if age>=p.crack/2 then draw("crack",p.x+31,y,true) end
            draw("crumb",p.x+6+age%36,y+17+age%12)
        end
    end
    -- Dust falls away, then draws back together before the top returns.
    local t=left>0 and left or math.min(-left,Peak.rebuild+left)
    if t<18 then
        for i=0,3 do
            draw("puff",p.x+12*i,y+6+t+i%2*4,i%2==0,1-t/18)
        end
    end
end

local function platforms(g,draw,cam)
    local bud
    for index=g.route.near(cam+264),#g.route.terrain-1 do
        local p=g.route.terrain[index]
        local id=p.id
        local y=p.y-cam
        if y< -60 then break end
        if p.crack then
            cracked(g,draw,p,y)
        elseif p.delay then
            draw("pivot",p.x+p.w/2-7,y+3)
            local tilt=g.ground==id and g.tilt or 0
            for x=p.x,p.x+p.w-1,4 do
                draw("plank",x,y+Peak.slope(p,x+2,tilt))
            end
        elseif y<240 then
            if g.route.level==1 and p.kind=="stone" and p.w>=48 and id<g.route.top and id%3~=0 and p.y>240 then
                draw("trailing",p.x+4,y+12,id%2==0)
            end
            local sized=p.kind=="stone" or p.kind=="ice" or p.kind=="leaf"
            draw(sized and p.kind..p.w or p.kind,p.x,y)
            if p.kind=="shore" then draw("tide"..g.route.level,p.x,y+21) end
        end
        if p.firefly and not Peak.hasFirefly(g,p.firefly) then bud=p end
    end
    -- At most one fork is visible. Draw its firefly in front of low cover.
    if bud then
        local y=bud.y-cam
        local harder=g.route.level>1
        local top=y-(harder and 18 or 23)
        draw("aura",bud.x-1,top-3,false,.45+.25*sin(g.age/6))
        draw("firefly",bud.x+1,top+round(2*sin(g.age/17+bud.firefly)))
        if (g.age+bud.firefly*12)%98<18 then draw("shine",bud.x+12,top-4) end
        if harder then draw("brake",bud.x-10,y+20) end
    end
    if g.pick and g.age-g.pickAge<21 then
        local b=g.route.fireflies[g.pick]
        local t=(g.age-g.pickAge)/21
        burst(draw,b[1],b[2]-cam,t,10)
        for side=-1,1,2 do
            draw("shine",b[1]-3+side*round(19+8*t),b[2]-cam-round(10*t),false,1-t)
        end
    end
end

return function(a,draw)
    if a.mode=="choose" then return Menu.choose(a,draw) end
    local g=a.game
    local cam=round(g.camera)
    scenery(g,draw,cam)
    if cam>Peak.scroll-120 then harbor(a,draw,121+Peak.scroll-cam) end
    summit(a,draw,cam)
    if not g.win then platforms(g,draw,cam) end

    local x,y=round(g.x),round(g.y)-cam
    if g.ground then draw("shade",x-8,y-1,false,.58) end
    if g.land>0 then
        local d=12-g.land
        for side=-1,1,2 do
            local u=round(g.puffX)+side*(6+d)
            draw("puff",u-5,g.puffY-cam-5-floor(d/3),side==1,g.land/15)
            draw("crumb",u+side*2,g.puffY-cam-4-round(5*sin(d/4)),false,g.land/12)
        end
    end
    if g.win and g.win<28 then y=y-round(9*sin(g.win/28*math.pi)) end
    if g.win and g.win>=54 and (g.win-54)%104<21 then
        y=y-round(7*sin((g.win-54)%104*math.pi/21))
    end
    draw(pose(g),x-24,y-40,g.face<0)
    local lampX,lampY=x-15*g.face,y-28
    if g.win then
        local t=math.min(1,g.win/30)
        lampX,lampY=round(lampX+(160-lampX)*t),round(y-28+62*t)
    end
    if not g.win or g.win<30 then
        draw("aura",lampX-9,lampY-9,false,.36+.14*sin(g.age/6))
        draw("lamp",lampX-6,lampY-9)
    end
    if g.pick and g.age-g.pickAge<21 then
        local f=g.route.fireflies[g.pick]
        local t=(g.age-g.pickAge)/21
        draw("firefly",round(f[1]*(1-t)+lampX*t)-7,
            round((f[2]-cam)*(1-t)+lampY*t-24*sin(t*math.pi))-6)
    end
    if not g.win then height(g,draw) end
    if g.win and g.win>=Peak.replayAt then
        draw("again",119,194)
        if webLetter then Menu.letter(draw,"B",134,205) end
    elseif g.wall and g.vy>0 then
        local left=math.max(2,math.min(275,x-21-g.wall*17))
        draw("kick"..(-g.wall),left,y-65)
        if webLetter then Menu.letter(draw,"B",left+13,y-54) end
        draw("crumb",x+4*g.wall,y+g.age%9)
    elseif g.ground==3 then
        draw("hold",124,y-66)
        if webLetter then Menu.letter(draw,"B",137,y-55) end
    elseif g.ground==1 and x<133 then
        if a.mode=="play" then draw("title",68,93) end
        draw("intro",7,143)
        if webLetter then Menu.letter(draw,"B",53,154) end
    end
    -- Once the camera stops, keep the final leap clear until the beacon lights.
    local offset=cam==0 and (g.win or 0)<26 and 176 or 0
    Menu.draw(a,draw,offset)
    if a.mode=="play" then
        if g.snow and g.snow~=0 and not g.win then
            local dir=g.snow
            draw("forecast",65,6+offset)
            draw("gust",71,11+offset,dir<0)
            for i=1,g.warning or 0 do draw("snow",91+i*7,12+offset) end
            if not g.warning then draw("gust",97,11+offset,dir<0) end
        end
        tracker(g,draw,129,offset+(webStatus and a.data.locked and 25 or 6))
    elseif a.mode=="pause" then
        tracker(g,draw,81,206)
        draw("legend",81,224)
        draw("found",88,227)
        draw("missed",140,227)
        draw("ahead",196,227)
    end
end
