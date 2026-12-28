-- Compare layouts with the same controls. Count only visible takeoffs
-- and touchdowns, excluding the extra support past an ordinary lip.
local Peak=require "peak"
local Route=require "route"
local function silent() end
local function center(p) return p.x+p.w/2 end

for level,route in ipairs(Peak.routes) do
    local function window(from,to,rough)
        local dir=center(to)>center(from) and 1 or -1
        local hits,first,streak,best,attempts=0,nil,0,0,0
        for delay=rough and 2 or 0,rough and 6 or 32,rough and 2 or 1 do
            local g=Peak.new{level=level,id=from.id,x=center(from),passed=from.passed,fireflies=0}
            for _=1,delay do Peak.tick(g,dir,false,false,silent) end
            if g.ground~=from.id or math.abs(g.x-center(from))>from.w/2 then break end
            attempts=attempts+1
            -- Also sample a short run with 30 Hz steering aimed three pixels short.
            local steer
            for i=1,60 do
                if not rough or i%2==1 then steer=Route.steer(g,center(to)-(rough and 3*dir or 0)) end
                Peak.tick(g,steer,i==1,true,silent)
                if g.ground then break end
            end
            if g.ground==to.id and math.abs(g.x-center(to))<=to.w/2 then
                if to.firefly then
                    for _=1,5 do Peak.tick(g,0,false,false,silent) end
                    assert(g.ground==to.id and Peak.hasFirefly(g,to.firefly))
                end
                hits,first=hits+1,first or delay
                streak=streak+1
                best=math.max(best,streak)
            else streak=0 end
        end
        return hits,first,best,attempts
    end

    local function group()
        return {hits=0,attempts=0,tightest=math.huge}
    end
    local function measure(stats,from,to)
        local hits,first,best,attempts=window(from,to)
        stats.hits=stats.hits+hits
        stats.attempts=stats.attempts+attempts
        if best<stats.tightest then
            stats.tightest,stats.from,stats.to=best,from.id,to.id
        end
        return best,first
    end
    local function report(name,stats)
        local missed=stats.attempts-stats.hits
        print(("%s: %d/%d misses (%.2f%%), tightest %d ticks at %d -> %d"):format(
            name,missed,stats.attempts,100*missed/stats.attempts,stats.tightest,stats.from,stats.to))
    end

    local main,out,back=group(),group(),group()
    local standing,skips,misses,attempts,chain,longest=0,0,0,0,0,0
    local steps=route.ledges
    local prev=steps[2]
    for id=3,route.top-1 do
        local p=steps[id]
        if p.firefly then
            local outRun=measure(out,steps[id-2],p)
            local backRun=measure(back,p,steps[id+1])
            assert(math.min(outRun,backRun)>=(level==1 and 2 or 3),"tight fork "..id)
        else
            local best,first=measure(main,prev,p)
            local failed=3-window(prev,p,true)
            misses,attempts=misses+failed,attempts+3
            chain=failed>0 and chain+1 or 0
            longest=math.max(longest,chain)
            assert(best>=(level==3 and 3 or 2),"tight step "..id)
            if first==0 then standing=standing+1 end
            local nextStep=steps[id+1]
            if nextStep.firefly then nextStep=steps[id+2] end
            if prev.y-nextStep.y<=60 and window(prev,nextStep)>0 then skips=skips+1 end
            prev=p
        end
    end
    print("Level",level,"immediate",standing,"skips",skips)
    report("Main",main)
    report("Strawberry out",out)
    report("Strawberry back",back)
    print(("Short runs: %d/%d misses (%.2f%%), longest chain %d"):format(
        misses,attempts,100*misses/attempts,longest))
    if level==1 and arg[1]~="--baseline" then
        local rate=(main.attempts-main.hits)/main.attempts
        assert(rate>=.05 and rate<=.07,"Ruins outside the 5-7% main jump miss range")
        assert(main.tightest>=7 and longest<=3,"Ruins timing spike")
    end
end
