-- Visit all side rooms and take one of the two gifts on offer. Alternate
-- successful dodges and missed tells, hold slash.
local G,R=require 'game',require 'rooms'
local function fight(seed,d,base,careful)
    local map=R.generate(seed,d)
    local marks=string.rep('1',map.goal-1)..'0'
    local gifts=''
    for i=map.goal+1,#map do
        gifts=gifts..map[i].offers[1+(seed+i)%2]
    end
    local state=G.new{depth=d,room=map.goal,entry=4,marks=marks..gifts,
        base=base,hp=4,seed=seed,mute=true}
    G.press(state,'slash')
    local h,e=state.hero,state.enemies[1]
    h.hp=h.max
    state.hold=true
    for frame=1,1800 do
        local dx,dy=e.x-h.x,e.y-h.y
        local distance=math.sqrt(dx*dx+dy*dy)
        local function steer(v)
            if distance<25 or math.abs(v)<distance*.4 then return 0 end
            return v<0 and -1 or 1
        end
        state.dx,state.dy=steer(dx),steer(dy)
        local dodge=e.wind and e.wind<.16 and (careful or (seed+e.step)%2==0)
        if h.rollCD<=0 and (dodge or (not e.wind and distance<25)) then G.press(state,'roll') end
        local before=h.hp
        G.update(state,1/30)
        if state.clear then return base..gifts,frame/30,h.max-before,e.step end
        if state.panel then return nil,frame/30,h.max,e.step end
    end
    error('guardian stalled')
end

local n=80
local losses={0,0,0}
local time,hits,attacks={0,0,0},{0,0,0},{0,0,0}
for seed=1,n do
    local base='-'
    for d=1,3 do
        local items,t,h,a=fight(seed,d,base)
        -- Keep first-attempt statistics, including defeats. Verify that
        -- the same build can win by answering every tell.
        if not items then
            losses[d]=losses[d]+1
            items=assert(fight(seed,d,base,true),'retry failed on seed '..seed)
        end
        base=items
        time[d],hits[d],attacks[d]=time[d]+t,hits[d]+h,attacks[d]+a
    end
end
for d,name in ipairs(R.bosses) do
    print(('%s over %d seeds: %.1fs, %.2f hits, %.1f patterns, %d losses'):format(
        name,n,time[d]/n,hits[d]/n,attacks[d]/n,losses[d]))
    assert(losses[d]<n/10,'too many defeats')
end
for d=2,3 do
    assert(attacks[d]>attacks[d-1] and hits[d]>hits[d-1],'guardian difficulty dropped')
end
