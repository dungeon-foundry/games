local sound=require 'sound'
local C={}
local sin,cos,pi=math.sin,math.cos,math.pi
local function clamp(x,a,b) return math.max(a,math.min(b,x)) end
local function distance(a,b)
    return math.sqrt((a.x-b.x)^2+(a.y-b.y)^2)
end
local function angle(a,b) return math.atan2(b.y-a.y,b.x-a.x) end
local function blocked(g,x,y,r)
    for _,p in ipairs(g.room.blocks) do
        if math.abs(p.x-x)<r+10 and math.abs(p.y-y)<r+9 then return true end
    end
end
local function move(g,e,a,len)
    local r=e.r
    local x=clamp(e.x+cos(a)*len,16+r,304-r)
    local y=clamp(e.y+sin(a)*len,50+r,208-r)
    if not blocked(g,x,e.y,r) then e.x=x end
    if not blocked(g,e.x,y,r) then e.y=y end
end
local function sparks(g,e,c,n)
    for i=1,n do
        local a=i*2*pi/n+g.t
        local speed=28+i*37%85
        g.fx[#g.fx+1]={x=e.x,y=e.y,vx=cos(a)*speed,vy=sin(a)*speed,c=c,life=.14+i%4*.04}
    end
end
C.sparks=sparks
local hp={mite=3,archer=4,ram=7,caller=6,warden=50,siren=114,anvil=178}
local function spawn(g,kind,x,y,delay)
    local big=hp[kind]>10
    local life=hp[kind]+(big and 0 or g.s.depth-1)
    local e={x=x,y=y,kind=kind,hp=life,max=life,big=big,r=big and 15 or 7,
        cd=delay,face=pi,flash=0,stun=0,step=0}
    g.enemies[#g.enemies+1]=e
    return e
end

function C.wave(g)
    g.wave=g.wave+1
    g.waveStart=g.t
    for _,v in ipairs(g.room.vents) do v.phase=0 end
    local wave=g.room.waves[g.wave]
    if g.room.boss then
        local x=g.hero.x>160 and 90 or 230
        spawn(g,wave[1],x,129,1.1)
    else
        local spots={}
        for y=70,190,40 do
            for x=42,282,40 do
                local p={x=x,y=y}
                if distance(p,g.hero)>72 and not blocked(g,x,y,12) then spots[#spots+1]=p end
            end
        end
        for i,kind in ipairs(wave) do
            local p=table.remove(spots,1+(g.s.seed+g.room.id*31+i*131+g.wave*71)%#spots)
            local e=spawn(g,kind,p.x,p.y,.55+.16*i)
            sparks(g,e,0xffbc68,7)
        end
    end
end

local function hurt(g,source)
    local h=g.hero
    if h.safe>0 or h.hp<=0 then return end
    h.hp,h.safe,h.flash=h.hp-1,1.12,.24
    g.shake=.16
    move(g,h,angle(source,h),9)
    sparks(g,h,0xff6473,11)
    sound.play(g,'hurt')
end

local function hit(g,e,damage,chime)
    local h=g.hero
    if e.kind=='warden' and e.guard and not chime and cos(e.face-angle(e,h))>.1 then
        sparks(g,e,0x88ccee,5)
        return
    end
    e.hp,e.flash=e.hp-damage,.1
    sparks(g,e,e.hp<=0 and 0xffaa45 or 0xfff3ae,e.hp<=0 and 16 or 7)
    if not e.big then
        move(g,e,angle(h,e),chime and 25 or 7)
        if chime then e.wind,e.dash,e.stun=nil,nil,.9
        elseif not e.wind and not e.dash then e.stun=.09 end
    end
    if not chime then
        h.charge=math.min(100,h.charge+15+2*h.echo)
        g.freeze=.042
        sound.play(g,'hit')
    end
end

local function slash(g)
    local h=g.hero
    h.swing,h.reload,h.serial=.19,.32,h.serial+1
    local facing=h.face
    local nearest=h.reach+16
    for _,e in ipairs(g.enemies) do
        local d=distance(h,e)
        if d<nearest and (not h.moving or cos(facing-angle(h,e))>-.2 or d<16) then
            h.face,nearest=angle(h,e),d
        end
    end
    h.aim=h.face
    sound.play(g,'slash')
end

local function hero(g,dt)
    local h=g.hero
    h.safe,h.flash,h.rollCD=h.safe-dt,h.flash-dt,h.rollCD-dt
    h.reload,h.swing=h.reload-dt,h.swing-dt
    h.moving=g.dx~=0 or g.dy~=0
    if h.roll>0 then
        h.roll=h.roll-dt
        move(g,h,h.face,201*dt)
        if math.floor(g.t*60)%3==0 then sparks(g,h,0x88dedc,2) end
        return
    end
    if h.moving then h.face=math.atan2(g.dy,g.dx) end
    if g.roll and h.rollCD<=0 then
        h.roll,h.rollCD,h.safe,h.swing=.22,.67,math.max(h.safe,.34),0
        sound.play(g,'roll')
        return
    end
    if h.moving then move(g,h,h.face,dt*(h.swing>0 and 73 or 88)) end
    if g.chime and h.charge>=100 then
        g.pulse={x=h.x,y=h.y,t=0}
        h.charge,h.safe=0,math.max(h.safe,.44)
        sound.play(g,'chime')
    end
    if (g.hold or g.slash>0) and h.reload<=0 then slash(g) g.slash=0 end
    if h.swing>0 then
        for _,e in ipairs(g.enemies) do
            local d=distance(h,e)
            if e.struck~=h.serial and d<=h.reach+e.r and (d<13 or cos(h.aim-angle(h,e))>.16) then
                e.struck=h.serial
                hit(g,e,h.power,false)
            end
        end
    end
end

local function pulse(g,dt)
    local p=g.pulse
    if not p then return end
    p.t=p.t+dt
    local radius=p.t*330
    for _,e in ipairs(g.enemies) do
        if e.pulse~=p and distance(e,p)<radius+e.r then
            e.pulse=p
            hit(g,e,6+g.hero.echo,true)
        end
    end
    for i=#g.bullets,1,-1 do
        if distance(g.bullets[i],p)<radius then table.remove(g.bullets,i) end
    end
    if p.t>.34 then g.pulse=nil end
end

local function shots(g,e,n,spread,speed)
    for i=1,n do
        local a=e.face+(i-(n+1)/2)*spread
        g.bullets[#g.bullets+1]={x=e.x,y=e.y,vx=cos(a)*speed,vy=sin(a)*speed}
    end
end
local function blast(g,x,y,r,delay)
    g.blasts[#g.blasts+1]={x=x,y=y,r=r,t=delay}
end
-- Lock direction and targets during the wind-up. Recovery after each pattern
-- gives a safe opening even if the player doesn't have a charged chime.
local patterns={
    mite={'bite'},ram={'rush'},archer={'shot'},caller={'call','shot'},
    warden={'rush','slam','fan'},siren={'fan','rain','nova','rush'},
    anvil={'slam','rain','rush','nova','rain'}
}
local windup={bite=.36,rush=.73,shot=.65,call=.85,slam=.86,fan=.67,rain=.78,nova=.85}
local function prepare(g,e)
    local list=patterns[e.kind]
    e.step=e.step+1
    e.action=list[(e.step-1)%#list+1]
    e.wind=windup[e.action]
    e.guard=false
    if e.big then sound.play(g,'warn') end
    if e.action=='rain' then
        for i=-2,2 do
            local dx,dy=i*40,i*13
            if e.step%2==0 then dx,dy=dy,dx end
            blast(g,g.hero.x+dx,g.hero.y+dy,e.kind=='anvil' and 26 or 21,e.wind+math.abs(i)*.1)
        end
    elseif e.action=='slam' then
        blast(g,e.x,e.y,e.kind=='anvil' and 54 or 43,e.wind)
    end
end
local function release(g,e)
    local act=e.action
    e.wind=nil
    e.cd=e.big and (e.hp<e.max/2 and .95 or 1.32)-.12*(g.s.depth-1) or 1.2
    if act=='rush' then
        e.dash=.52
    elseif act=='bite' then
        if distance(g.hero,e)<25 then hurt(g,e) end
    elseif act=='shot' then
        shots(g,e,1,0,85+g.s.depth*9)
    elseif act=='call' then
        if #g.enemies<8 and distance(e,g.hero)>40 then spawn(g,'mite',e.x,e.y,.7)
        else shots(g,e,3,.32,76) end
    elseif act=='fan' then
        shots(g,e,5,.29,91)
    elseif act=='nova' or (act=='slam' and e.kind=='anvil') then
        shots(g,e,12,pi/6,68)
    end
end

local function enemy(g,e,dt)
    e.flash,e.stun=e.flash-dt,e.stun-dt
    e.moving=false
    if e.stun>0 then return end
    if e.wind then
        e.wind=e.wind-dt
        if e.wind<=0 then release(g,e) end
    elseif e.dash then
        e.dash=e.dash-dt
        move(g,e,e.face,dt*(e.big and 253 or 208))
        e.moving=true
        if distance(e,g.hero)<e.r+7 then hurt(g,e) end
        if e.dash<=0 then e.dash=nil end
    else
        local d=distance(e,g.hero)
        e.cd=e.cd-dt
        e.face=angle(e,g.hero)
        e.guard=e.kind=='warden' and e.cd<.56
        if e.cd<=0 and (e.kind~='mite' or d<=21) then
            prepare(g,e)
        elseif d>(e.kind=='mite' and 14 or e.kind=='archer' and 91 or e.kind=='caller' and 75 or 29) then
            e.moving=true
            local speed=e.kind=='mite' and 32+4*g.s.depth or e.big and 34 or 22
            move(g,e,e.face,dt*speed)
        end
    end
end

function C.tick(g,dt)
    if g.freeze>0 then g.freeze=g.freeze-dt return end
    g.t=g.t+dt
    g.shake=g.shake-dt
    hero(g,dt)
    g.slash,g.roll,g.chime=g.slash-dt,false,false
    pulse(g,dt)
    for i=#g.enemies,1,-1 do
        local e=g.enemies[i]
        if e.hp<=0 then table.remove(g.enemies,i)
        else enemy(g,e,dt) end
    end
    for i=#g.bullets,1,-1 do
        local b=g.bullets[i]
        b.x,b.y=b.x+b.vx*dt,b.y+b.vy*dt
        if distance(g.hero,b)<9 then hurt(g,b) table.remove(g.bullets,i)
        elseif b.x<16 or b.x>304 or b.y<50 or b.y>208 or blocked(g,b.x,b.y,2) then
            table.remove(g.bullets,i)
        end
    end
    for i=#g.blasts,1,-1 do
        local b=g.blasts[i]
        b.t=b.t-dt
        if b.t<=0 then
            if distance(g.hero,b)<b.r then hurt(g,b) end
            sparks(g,b,0xff9254,18)
            table.remove(g.blasts,i)
        end
    end
    if #g.enemies>0 then
        for i,v in ipairs(g.room.vents) do
            v.phase=(g.t-g.waveStart+(i-1)*.55)%3.3
            if v.phase>2.65 and distance(v,g.hero)<16 then hurt(g,v) end
        end
    end
    for i=#g.fx,1,-1 do
        local p=g.fx[i]
        p.life=p.life-dt
        if p.life<=0 then table.remove(g.fx,i)
        else p.x,p.y=p.x+dt*p.vx,p.y+dt*p.vy p.vy=p.vy+250*dt end
    end
end
return C
