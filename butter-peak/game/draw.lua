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

local function summit(g,draw,cam)
    local y=Peak.ledges[Peak.top].y-cam
    local t=g.win or 0
    for i=1,3 do
        local v=(g.age+i*35)%100
        draw("steam"..(floor(g.age/9+i)%4),45+i*34,y-35-floor(v*.45),false,.39*sin(v*.0314))
    end
    draw(t>=54 and "eyes" or "sleep",81,y+14)
    if t>=26 and t<48 then
        local v=(t-26)/21
        draw("pat",round(90+v*24),y-32+round(60*v-39*sin(v*math.pi)))
    elseif t>=48 then
        draw("melt"..math.min(10,floor((t-48)*.7)),94,y+24)
    end
    if t>=54 then
        draw("heart",107,y-40+round(sin(g.age/13)*2))
        if t<84 then burst(draw,121,y+27,(t-54)/30,22) end
        for i,x in ipairs{61,141,157,173} do
            if Peak.hasBerry(g,i) then draw("berry",x,y-13) end
        end
    end
end

return function(a,draw)
    local g=a.game
    local cam=round(g.camera)
    draw("bakery",0,-round(cam*2/3))
    for i=1,17 do
        local x=(i*89+round(4*sin(g.age/89+i)))%320
        local y=(i*47-floor(g.age/(5+i%4))-floor(cam*.8))%240
        draw(i%7==0 and "tiny" or "mote",x,y,false,.32+.24*sin(g.age/47+i*3))
    end
    draw("mountain",0,-cam)
    for i,b in ipairs(Peak.berries) do
        if b[2]>cam-12 and b[2]<cam+252 and not Peak.hasBerry(g,i) then
            local y=b[2]-cam+round(2*sin(g.age/17+i))
            draw("berry",b[1]-7,y-7)
            local flicker=(g.age+i*12)%98
            if flicker<12 then draw("shine",b[1]+4,y-11)
            elseif flicker<27 then draw("tiny",b[1]+6,y-9) end
        end
    end
    if g.pick and g.age-g.pickAge<21 then
        local b=Peak.berries[g.pick]
        burst(draw,b[1],b[2]-cam,(g.age-g.pickAge)/21,10)
    end
    if cam<180 then summit(g,draw,cam) end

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
    if g.win and g.win>=Peak.replayAt then
        draw("again",119,194)
        if webLetter then Menu.letter(draw,"B",134,205) end
    elseif g.wall and g.vy>0 then
        local left=math.max(2,math.min(275,x-21-g.wall*17))
        draw("kick"..(-g.wall),left,y-65)
        if webLetter then Menu.letter(draw,"B",left+13,y-54) end
        draw("crumb",x+4*g.wall,y+g.age%9)
    elseif g.ground==1 and x<133 then
        draw("intro",7,143)
        if webLetter then Menu.letter(draw,"B",53,154) end
    end
    Menu.draw(a,draw)
end
