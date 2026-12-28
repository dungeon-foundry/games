local R={
    names={'MOSS FOUNDRY','CRYSTAL WORKS','EMBER FURNACE'},
    bosses={'warden','siren','anvil'},
    -- Clockwise, starting at north. Door coordinates also serve as waypoints.
    doors={{160,56},{298,129},{160,202},{22,129}}
}
function R.opposite(d) return (d+1)%4+1 end

-- Keep the expedition identical across Lua 5.1 and LuaJIT, independent of FX.
local function random(seed)
    return function(n)
        seed=seed*48271%2147483647
        return seed%n+1
    end
end

local function furnish(r,depth,rand)
    r.blocks,r.vents,r.waves={},{},{}
    r.style=rand(6)
    if r.treasure then
        local skip=rand(3)
        r.offers={2+skip%3,2+(skip+1)%3}
        return
    end
    if r.boss then
        r.waves={{R.bosses[depth]}}
    else
        local roster={{'mite','mite','archer','ram'},{'mite','archer','ram','caller'},
            {'ram','caller','archer','ram','mite'}}
        local count=r.id==1 and 1 or 1+rand(2)+(depth==3 and 1 or 0)
        for i=1,count do
            local wave={}
            for j=1,(r.id==1 and depth+1 or depth+1+rand(2)) do
                local kind=roster[depth][rand(#roster[depth])]
                if j==1 or (r.id==1 and depth==1) then kind='mite' end
                if kind=='caller' and j~=2 then kind='archer' end
                wave[j]=kind
            end
            r.waves[i]=wave
        end
    end
    -- Central cross and four entrance aprons always stay open.
    local spots={{93,90},{227,90},{93,168},{227,168}}
    local function place(list)
        local p=table.remove(spots,rand(#spots))
        list[#list+1]={x=p[1]+rand(29)-15,y=p[2]+rand(11)-6}
    end
    if not r.boss and r.id>1 then
        for i=1,rand(3)-1 do place(r.blocks) end
    end
    local n=depth-1
    if r.id>2 and not r.boss and rand(3)==1 then n=n+1 end
    for i=1,math.min(#spots,n) do place(r.vents) end
end

-- Separate the incoming door from the next spine door. Keep every
-- entrance apron clear, including the side doors on vertical runs.
local function crossing(r)
    local x
    if r.links[2]==r.id+1 then x=194
    elseif r.links[4]==r.id-1 or r.id==1 then x=126
    elseif r.links[2] or r.links[4] then return end
    local half=x and 3 or 6
    for i=-half,half do
        r.vents[#r.vents+1]={x=x or 160+i*22,y=x and 129+i*22 or 129,row=true}
    end
end

function R.generate(seed,depth)
    local rand=random((seed+depth*977)%2147483646+1)
    local map,grid={},{}
    local function connect(a,b)
        local d=a.x<b.x and 2 or a.x>b.x and 4 or a.y<b.y and 3 or 1
        a.links[d],b.links[R.opposite(d)]=b.id,a.id
    end
    local function add(x,y,from)
        local r={x=x,y=y,id=#map+1,links={}}
        grid[x+10*y],map[r.id]=r,r
        if from then connect(from,r) end
        return r
    end
    -- A winding spine. Later descents have longer vertical corridors.
    local tail=add(1,rand(5))
    for x=1,6 do
        local len=rand(2)+depth-2
        local sign=rand(2)==1 and 1 or -1
        if tail.y+sign*len>5 or tail.y+sign*len<1 then sign=-sign end
        for _=1,math.min(len,sign==1 and 5-tail.y or tail.y-1) do
            tail=add(x,tail.y+sign,tail)
        end
        tail=add(x+1,tail.y,tail)
    end
    tail.boss=true
    map.goal=tail.id
    -- Grow side passages from free cells beside the main route.
    local branches={}
    for i=2,tail.id-1 do
        local r=map[i]
        for _,delta in ipairs{{1,0},{-1,0},{0,1},{0,-1}} do
            local x,y=r.x+delta[1],r.y+delta[2]
            if x>=1 and x<=7 and y>=1 and y<=5 and not grid[x+10*y] then
                branches[#branches+1]={x,y,r}
            end
        end
    end
    local treasures=0
    while #branches>0 and treasures<depth+1 do
        local b=table.remove(branches,rand(#branches))
        if not grid[b[1]+10*b[2]] then
            local chest=add(b[1],b[2],b[3])
            chest.treasure=true
            treasures=treasures+1
        end
    end
    for _,r in ipairs(map) do
        furnish(r,depth,rand)
        if r.id<map.goal and (depth>1 or r.id>1) then crossing(r) end
    end
    return map
end
return R
