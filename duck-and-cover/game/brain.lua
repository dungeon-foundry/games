local brain={}
local directions={1,15,-1,-15}

-- A rival first checks the escape route for a proposed egg, including chains.
-- Away from fire it looks for treats and firing lanes, cutting through cover.
-- Each search finishes before the next rival thinks. Reuse the board-sized
-- scratch space, clearing only cells reached by the previous search.
local q,steps,first={},{},{}
local danger,proposed={},{}
local function search(g,p,when,target)
    for j=1,#q do
        steps[q[j]]=nil
        q[j]=nil
    end
    q[1],steps[p.cell],first[p.cell]=p.cell,0,nil
    local best,value,opening,obstacle
    local escape=when[p.cell] or g.sparks[p.cell]
    for _,i in ipairs(q) do
        local n=steps[i]
        local safe=not when[i] and not g.sparks[i] and g.tiles[i]=="."
        if safe then
            if escape then return first[i] end
            local cost=n*2+g.distance(i,target)*3
            if g.items[i] then cost=cost-13 end
            if not value or cost<value then best,value=first[i],cost end
        end
        for _,d in ipairs(directions) do
            local j=i+d
            if safe and g.tiles[j]=="+" then
                local cost=n+g.distance(j,target)*3
                if not obstacle or cost<obstacle then opening,obstacle=first[i],cost end
            end
            if not steps[j] and g:open(j,p) and not g.sparks[j] and
               (not when[j] or when[j]>(n+1)*p.speed+12) then
                first[j],steps[j]=first[i] or d,n+1
                q[#q+1]=j
            end
        end
    end
    -- A wall can make the closest tile a dead end. Route around it if the
    -- target is reachable, otherwise head for a crate that opens the way.
    if not escape then return best or (steps[target] and first[target]) or opening end
end

local function rival(g,p)
    if p.to then g.move(p,nil,p.speed) return end
    local target=g.at(g.player)
    for _,other in ipairs(g.enemies) do
        local i=g.at(other)
        if p~=other and g.distance(i,p.cell)<g.distance(target,p.cell) then target=i end
    end
    local when=g:danger(nil,danger)
    local d=search(g,p,when,target)
    if when[p.cell] then
        if not d and p.quack==0 and when[p.cell]<=16 then g:quack(p) end
    elseif p.laid<p.max and g:open(p.cell) and p.cd<=0 then
        local egg={cell=p.cell,range=p.range,rainbow=p.rainbow}
        local hit,crate=false,false
        g:blast(egg,function(i)
            if i==target then hit=true end
            if g.tiles[i]=="+" then crate=true end
        end)
        if hit or (crate and (not d or g:roll(3)==1)) then
            local way=search(g,p,g:danger(egg,proposed),target)
            -- A trapped rival can time its shield to blast its way out.
            if way or (not d and p.quack==0) then
                g:lay(p)
                p.cd=35+g:roll(30)
                d=way
            end
        end
    end
    if not d and target==p.cell then
        for _,dir in ipairs(directions) do
            if g:open(p.cell+dir,p) and not when[p.cell+dir] then d=dir break end
        end
    end
    g.move(p,d,p.speed)
end

-- A tell locks the target in place. The duck can move out of the marked tiles
-- or duck under the hit. Freezing an enemy pauses the tell too.
local function aim(g,p,target)
    local i=p.cell
    local cells={}
    local function mark(j)
        if g.tiles[j]=="." then cells[j]=true end
    end
    local function cross(j,r,rainbow)
        g:blast({cell=j,range=r,rainbow=rainbow},mark)
    end
    if p.kind=="c" then
        for _,d in ipairs(directions) do
            for n=1,5 do
                local j=i+d*n
                if not g:open(j) then break end
                if j==target then p.dash=d break end
            end
        end
        if not p.dash then return false end
    elseif p.kind=="f" then
        if g.distance(i,target)>3 then return false end
        cross(i,2,true)
    else
        local world=g.world
        p.pattern=p.pattern+1
        if world==1 then
            -- Duke jumps into a plus-shaped splash.
            p.land=target
            cross(target,1)
        elseif world==2 then
            -- Wobble rolls his entire row or column into jam.
            local dx,dy=target%15-i%15,math.floor(target/15)-math.floor(i/15)
            p.dash=math.abs(dx)>math.abs(dy) and (dx>0 and 1 or -1) or (dy>0 and 15 or -15)
            mark(i)
        elseif world==3 then
            -- Luna scatters starbursts on alternating wings.
            cross(p.pattern%2==1 and i or target,3,true)
        elseif world==4 then
            -- Sleetbeak drops two bands of icicles, with escape lanes in between.
            for y=1,9 do
                mark(y*15+target%15)
                mark(y*15+(target%15+3)%13+1)
            end
        else
            -- Fizzleplume conducts a firework finale in three beats.
            local beat=p.pattern%3
            if beat==1 then cross(i,5,true)
            elseif beat==2 then cross(target,2) cross(164-target,2,true)
            else
                for j=16,148 do
                    if (j%15+math.floor(j/15))%3==0 then mark(j) end
                end
            end
        end
    end
    if p.dash then
        -- Never extend a charge beyond its warning if a crate breaks.
        p.run=0
        for n=1,p.kind=="B" and 12 or 5 do
            local j=i+p.dash*n
            if not g:open(j) then break end
            mark(j)
            p.run=n
        end
    end
    p.marks,p.tell=cells,p.kind=="c" and 36 or 60
    g.sound("warn")
    return true
end

local function wander(g,p,target)
    local walk,value
    local chase=g:roll(3)~=1
    for _,d in ipairs(directions) do
        local i=p.cell+d
        if g:open(i,p) and not g.fire[i] then
            local cost=g:roll(6)
            if d==-p.face then cost=cost+3 end
            if chase then cost=cost+g.distance(i,target)*3 end
            if not value or cost<value then walk,value=d,cost end
        end
    end
    return walk
end

local pace={b=32,c=34,f=39,m=30,B=36}
function brain.update(g,p)
    p.cd=p.cd-1
    if p.kind=="duck" then rival(g,p) return end
    if p.tell then
        p.tell=p.tell-1
        if p.tell==0 then
            if not p.dash then
                for i in pairs(p.marks) do g.sparks[i]=20 end
            end
            if p.land and g:open(p.land) then p.cell=p.land end
            p.marks,p.tell,p.land=nil,nil,nil
            p.cd=p.kind=="B" and 102 or 148
            p.wait=p.run and 0 or 28
            g.sound("splash")
        end
        return
    end
    if p.run then
        if not p.to and (p.run==0 or not g:open(p.cell+p.dash)) then
            p.run,p.dash,p.wait=nil,nil,35
        else
            if not p.to then
                if p.kind=="B" then g.sparks[p.cell]=38 end
                p.run=p.run-1
            end
            g.move(p,p.dash,5)
        end
        return
    end
    if p.wait>0 then p.wait=p.wait-1 return end
    local d
    if not p.to then
        local target=g.at(g.player)
        if p.cd<=0 and (p.kind=="c" or p.kind=="f" or p.kind=="B") and aim(g,p,target) then return end
        d=wander(g,p,target)
        if not d then p.wait=15 return end
    end
    g.move(p,d,pace[p.kind]-math.min(10,math.floor(g.wave/2)))
    if not p.to and g:roll(4)==1 then p.wait=18 end
end
return brain
