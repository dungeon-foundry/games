-- Input-only test pilot. It can inspect the board, but never changes the run.
local directions={1,15,-1,-15}
local keys={[1]="right",[-1]="left",[15]="down",[-15]="up"}
local function travel(g,start,hazards,goal)
    local p=g.player
    local q,dist,first={start},{[start]=0},{}
    local best,cost
    for _,i in ipairs(q) do
        if not hazards[i] and (i~=start or goal) then
            local score=dist[i]+(goal and g.distance(i,goal) or 0)
            if not cost or score<cost then best,cost=first[i],score end
        end
        for _,d in ipairs(directions) do
            local j=i+d
            if not dist[j] and g:open(j,p) and
               (not hazards[j] or hazards[j]>p.speed*(dist[i]+1)+8) then
                q[#q+1]=j
                dist[j]=dist[i]+1
                first[j]=first[i] or d
            end
        end
    end
    return best
end

local function route(g,start,when)
    local goals={}
    local p=g.player
    for i,item in pairs(g.items) do
        if item=="nest" or item=="star" then goals[i]=-7
        elseif item=="gate" and g:unlocked() then goals[i]=-50
        elseif item~="gate" and g.tiles[i]=="." and not g:unlocked() then
            goals[i]=(item=="heart" and p.hp<4 or item=="egg" or item=="remote") and -4 or 2
        end
    end
    for _,e in ipairs(g.enemies) do
        if g.mode~="chaos" then goals[g.at(e)]=g.nests>0 and 4 or 0 end
    end
    local q,dist,first={start},{[start]=0},{}
    for _,i in ipairs(q) do
        for _,d in ipairs(directions) do
            local j=i+d
            if g.tiles[j]~="#" then
                local blocked=not g:open(j,p)
                local risk=when[j] and when[j]<p.speed+5 and 10 or 0
                local v=dist[i]+1+(blocked and 7 or 0)+risk
                if not dist[j] or dist[j]>v then
                    q[#q+1]=j
                    dist[j]=v
                    first[j]=first[i] or d
                end
            end
        end
    end
    local target,value
    for i=16,148 do
        if goals[i] and dist[i] and i~=start then
            local cost=goals[i]+dist[i]
            if not value or cost<value then target,value=i,cost end
        end
    end
    if target then return first[target],target end
end

local function pilot(g)
    local tap={}
    local p=g.player
    local i=g.at(p)
    local when=g:danger()
    for j in pairs(g.sparks) do when[j]=0 end
    local touch=false
    local nearby={}
    local x,y=g.position(p)
    -- Leave time to clear a waking foe and get around the next corner.
    local escape=2*p.speed
    for _,e in ipairs(g.enemies) do
        if e.marks then for j in pairs(e.marks) do when[j]=math.min(when[j] or 999,e.tell) end end
        local a,b=g.position(e)
        if e.kind~="duck" and e.stun<=escape and g.frozen<=escape then
            if (a-x)^2+(b-y)^2<1.1 then touch=true end
            if p.quack>0 and p.shield<=escape and p.safe<=escape then
                nearby[g.at(e)]=true
                if e.to then nearby[e.to]=true end
            end
        end
    end
    if p.quack==0 and p.safe<8 and (touch or (when[i] or 999)<6 or (when[p.to] or 999)<6) then tap.quack=true end
    if p.to then return tap end
    local d,goal=route(g,i,when)
    for j in pairs(nearby) do when[j]=0 end
    local flee=when[i] and (when[i]<85 or not goal)
    if p.laid<p.max and g:open(i) and not flee then
        local attack=d and g.tiles[i+d]=="+" and not g:open(i+d,p)
        g:blast({cell=i,range=p.range,rainbow=p.rainbow},function(j)
            if g.tiles[j]=="+" and (j==goal or (g.mode=="chaos" and g.items[j]=="star")) then attack=true end
            for _,e in ipairs(g.enemies) do
                if g.at(e)==j or e.to==j then attack=true end
            end
        end)
        if attack then
            tap.egg=true
            g:blast({cell=i,range=p.range,rainbow=p.rainbow},function(j) when[j]=when[j] or 132 end)
            flee=true
        end
    end
    if flee then d=travel(g,i,when,goal) or d
    elseif when[i] or (d and when[i+d] and when[i+d]<60) then
        d=travel(g,i,when,goal)
    elseif p.remote and p.laid>0 and (not d or not when[i+d]) then tap.remote=true end
    if d and g:open(i+d,p) and not nearby[i+d] then tap[keys[d]]=true end
    return tap
end
return pilot
