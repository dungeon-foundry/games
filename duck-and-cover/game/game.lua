local maps = require "worlds"
local brain = require "brain"
local Game = {grace=150}
Game.__index = Game
local fireTicks=25

-- Cells have a one-tile solid rim. Positions interpolate between two centers.
local directions = {1, 15, -1, -15}
local keys = {"right", "down", "left", "up"}
local diagonals = {-16, -14, 14, 16}
local hidden = {o="nest", [">"]="gate", e="egg", r="range", s="speed", p="punch",
                t="freeze", d="remote", g="ghost", a="rainbow", h="heart"}
local labels = {nest="PEEP SAVED!", egg="EXTRA EGG", range="LONGER BLAST", speed="FAST FEET",
                punch="B BREAKS CRATES", freeze="FROZEN FOES", remote="Y POP EGGS",
                ghost="WALK THROUGH CRATES", rainbow="DIAGONAL BLAST", heart="HEART", star="STAR!"}
local function actor(cell,kind)
    return {cell=cell, kind=kind, face=1, t=0, hp=1, safe=0, wait=0, stun=0, cd=90}
end

local function duck(cell, color, hat)
    local p = actor(cell,"duck")
    p.hp, p.speed, p.range, p.max, p.laid = 2, 12, 2, 1, 0
    p.shield, p.quack, p.ghost, p.kick = 0, 0, 0, 0
    p.color, p.hat = color, hat
    return p
end

-- Keep arena decisions independent of rendering and particle timing.
function Game:roll(n)
    self.seed = self.seed*16807%2147483647
    return 1+self.seed%n
end

function Game:spawn(i,kind)
    local p=actor(i,kind)
    if kind=="B" then
        p.hp, p.cd, p.pattern = 3+math.floor(self.world/2), 80, 0
        p.maxHp=p.hp
        self.boss=p
    end
    self.enemies[#self.enemies+1]=p
end

function Game.new(mode,level,hat,sound,seed)
    local adventure=mode=="adventure"
    local g=setmetatable({
        mode=mode, level=level, time=0, sound=sound, state="play", seed=seed,
        tiles={}, items={}, eggs={}, fire={}, blasts={}, sparks={}, enemies={}, nests=0, rescued=0,
        effects={}, trail={}, frozen=0, revision=0, stars=0, wave=0, hits=0, chain=0,
    },Game)
    local map=adventure and maps[level] or maps.arenas[g:roll(#maps.arenas)]
    g.name=map[1]
    g.world=adventure and math.ceil(level/6) or g:roll(5)
    for i=0,164 do g.tiles[i]="#" end
    local starts={}
    for y=1,9 do
        for x=1,13 do
            local i, c=y*15+x, map[y+1]:sub(x,x)
            if c=="@" then
                g.player=duck(i,1,hat)
            elseif c=="D" then
                starts[#starts+1]=i
            elseif hidden[c] then
                g.items[i]=hidden[c]
                if c=="o" then g.nests=g.nests+1 end
                if c==">" then g.gate=i end
                c="+"
            elseif c~="+" and c~="#" and c~="." then
                g:spawn(i,c)
            end
            g.tiles[i]=(c=="#" or c=="+") and c or "."
            if mode=="chaos" and c=="+" then g.items[i]="star" end
        end
    end
    if mode=="battle" then
        for j=1,level do
            local p=duck(starts[4-j],j+1,({9,5,8})[j])
            p.speed,p.face=14,-1
            g.enemies[j]=p
        end
    elseif mode=="survival" then
        g:nextWave()
    elseif mode=="chaos" then
        g.player.max,g.player.speed=3,10
        g.tempo=0
        for j,i in ipairs(starts) do g:spawn(i,({"b","c","m"})[j]) end
    end
    return g
end

function Game.at(p)
    return p.t>=0.5 and p.to or p.cell
end

function Game.position(p)
    local i,d=p.cell,p.face
    local x,y=i%15,math.floor(i/15)
    if math.abs(d)==1 then x=x+p.t*d else y=y+p.t*d/15 end
    return x,y
end

function Game.distance(i,j)
    return math.abs(i%15-j%15)+math.abs(math.floor(i/15)-math.floor(j/15))
end

function Game:open(i,p)
    if p and (p.kind=="m" or (p.ghost or 0)>0) then return self.tiles[i]~="#" end
    return self.tiles[i]=="." and not self.eggs[i]
end

function Game:effect(i,kind,text)
    self.effects[#self.effects+1]={cell=i,kind=kind,text=text,age=0}
end

function Game:notice(text)
    self.message,self.untilTick=text,self.time+105
end

function Game.move(p,d,duration)
    if d then p.to,p.face=p.cell+d,d end
    if not p.to then return end
    p.t=p.t+1/duration
    if p.t>=0.99999 then
        p.cell,p.t,p.to=p.to,0,nil
    end
end

-- Buffer button turns until the next center. A stick turn lasts only this
-- tick, renewed by the live direction. A released flick can start one step.
local function steer(g,p,held,tap)
    local stick=held.stick or (not p.to and tap.stick)
    for j,key in ipairs(keys) do
        if tap[key] or stick==key then
            p.turn,p.buffer,p.last=directions[j],stick and 1 or p.speed,key
        end
    end
    if p.turn then
        p.buffer=p.buffer-1
        if p.buffer<0 then p.turn=nil end
    end
    if p.to then
        if p.turn==-p.face and g:open(p.cell,p) then
            p.to,p.cell,p.face,p.t=p.cell,p.to,-p.face,1-p.t
            p.turn=nil
        end
    else
        local d
        if p.turn and g:open(p.cell+p.turn,p) then
            d,p.turn=p.turn,nil
        else
            for j,key in ipairs(keys) do
                if held[key] and g:open(p.cell+directions[j],p) then
                    d=directions[j]
                    if p.last==key then break end
                end
            end
        end
        if not d and p.turn then p.face=p.turn end
        return d
    end
end

function Game:lay(p)
    local i=Game.at(p)
    if p.laid>=p.max or not self:open(i) then return end
    if p==self.player then self:effect(i,"lay") end
    self.eggs[i]={cell=i, owner=p, fuse=132, range=p.range, rainbow=p.rainbow}
    p.laid=p.laid+1
    self.sound("egg")
end

-- Forecasts, danger stripes and actual fire all trace the same rays.
local function ray(tiles,egg,d,visit)
    local i=egg.cell
    local diagonal=math.abs(d)==14 or math.abs(d)==16
    local dx=(d==16 or d==-14) and 1 or -1
    for _=1,egg.range do
        if diagonal and (tiles[i+dx]=="#" or tiles[i+d-dx]=="#") then break end
        i=i+d
        if tiles[i]=="#" then break end
        visit(i,d)
        if tiles[i]=="+" then break end
    end
end
function Game:blast(egg,visit)
    visit(egg.cell,0)
    for _,d in ipairs(directions) do ray(self.tiles,egg,d,visit) end
    if egg.rainbow then for _,d in ipairs(diagonals) do ray(self.tiles,egg,d,visit) end end
end

function Game:danger(extra,when)
    when=when or {}
    for i in pairs(when) do when[i]=nil end
    if next(self.eggs) or extra then
        -- Propagate the earliest fuse through each chain. Strict improvement
        -- also stops a ray that loops back through the same egg.
        local t
        local function warn(i)
            if not when[i] or t<when[i] then
                when[i]=t
                if self.eggs[i] then self:blast(self.eggs[i],warn) end
            end
        end
        for i,egg in pairs(self.eggs) do t=egg.fuse warn(i) end
        if extra then
            t=math.min(132,when[extra.cell] or 132)
            self:blast(extra,warn)
        end
    end
    for i in pairs(self.fire) do when[i]=0 end
    return when
end

function Game:breakCrate(i)
    self.tiles[i]="."
    self.revision=self.revision+1
    self:effect(i,"chips")
end

local function kick(g,p)
    local here=Game.at(p)
    local i=here+p.face
    local egg=g.eggs[i] or g.eggs[here]
    p.kick=13
    g.sound("kick")
    if egg then
        egg.dir,egg.slide=p.face,0
    elseif p.punch and g.tiles[i]=="+" then
        g:breakCrate(i)
    else
        for _,foe in ipairs(g.enemies) do
            if Game.at(foe)==i and foe.kind~="B" then foe.stun=50 end
        end
    end
end

function Game:quack(p)
    p.shield,p.quack=63,180
    self:effect(Game.at(p),"quack")
    self.sound("quack")
    if p==self.player then
        for _,foe in ipairs(self.enemies) do
            if Game.distance(Game.at(foe),Game.at(p))<=3 and foe.kind~="B" then
                foe.stun=math.max(foe.stun,95)
            end
        end
    end
end

local function explode(g,egg,broken,blast)
    g.eggs[egg.cell]=nil
    egg.owner.laid=egg.owner.laid-1
    g.chain=g.chain+1
    g:effect(egg.cell,"boom")
    g:blast(egg,function(i,d)
        blast[i]=true
        g.fire[i]={life=fireTicks,dir=d,rainbow=egg.rainbow}
        if g.tiles[i]=="+" then broken[i]=true end
        if g.eggs[i] then explode(g,g.eggs[i],broken,blast) end
    end)
end

local function fuses(g)
    for i,f in pairs(g.fire) do
        f.life=f.life-1
        if f.life==0 then g.fire[i]=nil end
    end
    for i,t in pairs(g.sparks) do
        if t==1 then g.sparks[i]=nil else g.sparks[i]=t-1 end
    end
    local moving
    for i,egg in pairs(g.eggs) do
        egg.fuse=egg.fuse-1
        if egg.fuse==42 then g.sound("fizz") end
        if egg.dir then
            egg.slide=egg.slide-1
            if egg.slide<=0 then
                moving=moving or {}
                moving[#moving+1]=egg
            end
        end
    end
    if moving then
        for _,egg in ipairs(moving) do
            local i=egg.cell+egg.dir
            if g:open(i) and not g.fire[egg.cell] then
                g.eggs[egg.cell],g.eggs[i]=nil,egg
                egg.cell,egg.slide=i,5
            else
                egg.dir=nil
            end
        end
    end
    -- All simultaneous chains see the same cover, even when two ends hit it.
    local broken
    for i,egg in pairs(g.eggs) do
        if egg.fuse<=0 or g.fire[i] then
            broken=broken or {}
            g.chain=0
            -- One plume per tile, but each independent chain can hit the
            -- player until its own flames expire or the bubble catches it.
            local blast={}
            g.blasts[blast]=g.time+fireTicks
            explode(g,egg,broken,blast)
            if g.chain>1 then g:effect(i,"points",g.chain.." CHAIN!") end
            g.sound(g.chain>1 and "chain" or "pop")
        end
    end
    if broken then for i in pairs(broken) do g:breakCrate(i) end end
end

function Game:unlocked()
    return self.nests==0 and #self.enemies==0
end

local function collect(g,p)
    local i=Game.at(p)
    local item=g.items[i]
    if not item or g.tiles[i]~="." then return end
    if item=="gate" then
        if g:unlocked() then g.state="won"
        elseif not g.message then g:notice("SAVE PEEPS + CLEAR FOES") end
        return
    elseif item=="nest" then g.rescued,g.nests=g.rescued+1,g.nests-1
    elseif item=="star" then g.stars=g.stars+1
    elseif item=="egg" then p.max=math.min(5,p.max+1)
    elseif item=="range" then p.range=math.min(6,p.range+1)
    elseif item=="speed" then p.speed=math.max(8,p.speed-2)
    elseif item=="heart" then p.hp=math.min(5,p.hp+2)
    elseif item=="freeze" then g.frozen=300
    elseif item=="ghost" then p.ghost=480
    else p[item]=true end
    g.items[i]=nil
    g:effect(i,"glint")
    if p==g.player then
        g:effect(i,"pickup",item=="nest" and "peep" or item)
        g.sound(item=="nest" and "peep" or "pick")
        if item~="star" then g:notice(labels[item]) end
    end
end

-- Replenish away from the duck. Never close the cell an actor is entering.
local function vacant(g)
    local cells,occupied={},{}
    for _,p in ipairs(g.enemies) do
        occupied[p.cell]=true
        if p.to then occupied[p.to]=true end
    end
    for i=16,148 do
        if g:open(i) and not occupied[i] and not g.items[i] and not g.fire[i] and
           Game.distance(i,Game.at(g.player))>=5 then cells[#cells+1]=i end
    end
    return cells
end

local function refill(g,n)
    local cells=vacant(g)
    local drops={"egg","range","speed","punch","freeze","heart","rainbow","ghost","remote"}
    for _=1,math.min(n,#cells) do
        local i=table.remove(cells,g:roll(#cells))
        g.tiles[i]="+"
        g.items[i]=g.mode=="chaos" and "star" or drops[g:roll(#drops)]
        g:effect(i,"glint")
    end
    g.revision=g.revision+1
end

function Game:nextWave()
    if self.wave>0 and self.wave%5==0 then self.world=self.world%5+1 end
    self.wave=self.wave+1
    local cells=vacant(self)
    local kinds={"b","c","f","m"}
    for j=1,math.min(2+math.floor(self.wave/2),9,#cells) do
        local i=table.remove(cells,self:roll(#cells))
        local kind=kinds[self:roll(math.min(self.wave,4))]
        if j==1 and self.wave%5==0 then kind="B" end
        self:spawn(i,kind)
        self:effect(i,"glint")
    end
    self:notice("WAVE "..self.wave)
end

local function arcade(g)
    if g.mode=="battle" then
        if #g.enemies==0 then g.state="won" end
        if g.time>=3600 and g.time%600==0 then
            local depth=(g.time-3600)/600
            g:notice("FIZZY FLOOD!")
            for i=16,148 do
                local x,y=i%15,math.floor(i/15)
                if math.min(x-1,y-1,13-x,9-y)==depth and g.tiles[i]~="#" then
                    g.sparks[i]=9999
                end
            end
        end
    elseif g.mode=="survival" and #g.enemies==0 then
        if not g.interlude then
            g.interlude=96
            g:notice("WAVE "..g.wave.." CLEAR!")
            g.player.hp=math.min(5,g.player.hp+1)
            g.sound("peep")
        end
        g.interlude=g.interlude-1
        if g.interlude==0 then
            g.interlude=nil
            g:nextWave()
            local crates=0
            for _,tile in pairs(g.tiles) do if tile=="+" then crates=crates+1 end end
            refill(g,math.max(0,20-crates))
        end
    elseif g.mode=="chaos" then
        local p=g.player
        if g.stars>=15 then g.state="won"
        elseif g.time>=5400 then g.state="lost"
        elseif g.time%480==1 then
            g.tempo=g.tempo%4+1
            p.rainbow=g.tempo==1
            p.range=g.tempo==3 and 6 or 3
            p.remote=g.tempo==3
            if g.tempo==2 then p.ghost=480 end
            if g.tempo==4 then g.frozen=300 end
            g:notice(({"RAINBOW TIME!","GHOST DUCK!","Y MEGA POP!","DEEP FREEZE!"})[g.tempo])
            if g.time>1 then
                refill(g,4)
                local cells=vacant(g)
                if #g.enemies<4 and #cells>0 then g:spawn(cells[g:roll(#cells)],"b") end
            end
        end
    end
end

local function timers(g,p)
    p.shield=math.max(0,p.shield-1)
    p.quack=math.max(0,p.quack-1)
    -- Keep the ghost exit open until both feet have left solid cover.
    if p.ghost>1 or (p.ghost==1 and g.tiles[p.cell]=="." and (not p.to or g.tiles[p.to]==".")) then
        p.ghost=p.ghost-1
    end
    p.kick=math.max(0,p.kick-1)
end

local function foes(g)
    local p=g.player
    local a,b=Game.position(p)
    local hurt=false
    for j=#g.enemies,1,-1 do
        local foe=g.enemies[j]
        foe.safe=math.max(0,foe.safe-1)
        if foe.kind=="duck" then timers(g,foe) end
        if foe.stun>0 then foe.stun=foe.stun-1
        elseif g.frozen==0 then brain.update(g,foe) end
        local i=Game.at(foe)
        if foe.kind=="duck" then collect(g,foe) end
        if (g.fire[i] or (foe.kind=="duck" and g.sparks[i])) and foe.safe==0 and (foe.shield or 0)==0 then
            foe.hp,foe.safe=foe.hp-1,64
            g:effect(i,"poof")
            g.sound("bonk")
            if foe.hp==0 then
                table.remove(g.enemies,j)
                if foe==g.boss then g.boss=nil end
                if g.mode=="chaos" and not g.items[i] then g.items[i]="star" end
            end
        end
        if foe.hp>0 and foe.kind~="duck" and foe.stun==0 and g.frozen==0 then
            local x,y=Game.position(foe)
            local size=foe.kind=="B" and 0.8 or 0.59
            if (x-a)^2+(y-b)^2<size^2 then hurt=true end
        end
    end
    return hurt
end

function Game:tick(held,tap)
    if self.state~="play" then return end
    self.time=self.time+1
    if self.untilTick==self.time then self.message=nil end
    for j=#self.effects,1,-1 do
        local fx=self.effects[j]
        fx.age=fx.age+1
        if fx.age>36 then table.remove(self.effects,j) end
    end
    self.frozen=math.max(0,self.frozen-1)
    local p=self.player
    timers(self,p)
    local d=steer(self,p,held,tap)
    if d then p.face=d end
    if tap.egg then self:lay(p) end
    if tap.kick and p.kick==0 then kick(self,p) end
    if tap.quack and p.quack==0 then self:quack(p) end
    if tap.remote and p.remote then
        for _,egg in pairs(self.eggs) do if egg.owner==p then egg.fuse=0 end end
    end
    Game.move(p,d,p.speed)
    if self.mode=="adventure" and p.to and self.time%3==0 then
        local point=self.trail[15] or {}
        point[1],point[2]=Game.position(p)
        self.trail[15]=nil
        table.insert(self.trail,1,point)
    end
    fuses(self)
    local hurt=foes(self)
    local i=Game.at(p)
    p.safe=math.max(0,p.safe-1)
    local danger=hurt or self.sparks[i]
    for blast,expires in pairs(self.blasts) do
        if self.time>=expires then self.blasts[blast]=nil
        elseif blast[i] then
            danger=true
            if p.shield>0 then self.blasts[blast]=nil end
        end
    end
    if danger and p.shield>0 then
        self.blocked=self.time
    elseif danger and p.safe==0 then
        p.hp,p.safe=p.hp-1,Game.grace
        -- A bump scatters nearby grumps and buys room to get away.
        for _,foe in ipairs(self.enemies) do
            if foe.kind~="B" and foe.kind~="duck" and Game.distance(i,Game.at(foe))<=2 then foe.stun=80 end
        end
        self.hits=self.hits+1
        self.sound("ouch")
        if p.hp==0 then self.state="lost" return end
    end
    collect(self,p)
    if self.mode~="adventure" then arcade(self) end
end
return Game
