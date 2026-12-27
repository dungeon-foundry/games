-- Compare layouts with the same controls. Count only visible takeoffs
-- and touchdowns, excluding the extra support past an ordinary lip.
local Peak=require "peak"
local Route=require "route"
local function silent() end
local function center(p) return p.x+p.w/2 end

for level,route in ipairs(Peak.routes) do
    local function window(from,to,rough)
        local dir=center(to)>center(from) and 1 or -1
        local hits,first,streak,best=0,nil,0,0
        for delay=rough and 2 or 0,rough and 6 or 32,rough and 2 or 1 do
            local g=Peak.new{level=level,id=from.id,x=center(from),passed=from.passed,fireflies=0}
            for _=1,delay do Peak.tick(g,dir,false,false,silent) end
            if g.ground~=from.id or math.abs(g.x-center(from))>from.w/2 then break end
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
        return hits,first,best
    end

    local main,standing,out,back,skips=0,0,0,0,0
    local misses,chain,longest=0,0,0
    local steps=route.ledges
    local prev=steps[2]
    for id=3,route.top-1 do
        local p=steps[id]
        if p.firefly then
            local a,_,outRun=window(steps[id-2],p)
            local b,_,backRun=window(p,steps[id+1])
            assert(math.min(outRun,backRun)>=(level==1 and 2 or 3),"tight fork "..id)
            out,back=out+a,back+b
        else
            local hits,first,best=window(prev,p)
            local failed=3-window(prev,p,true)
            misses=misses+failed
            chain=failed>0 and chain+1 or 0
            longest=math.max(longest,chain)
            assert(best>=(level==3 and 3 or 2),"tight step "..id)
            main=main+hits
            if first==0 then standing=standing+1 end
            local nextStep=steps[id+1]
            if nextStep.firefly then nextStep=steps[id+2] end
            if prev.y-nextStep.y<=60 and window(prev,nextStep)>0 then skips=skips+1 end
            prev=p
        end
    end
    print("Short runs: misses, longest chain",misses,longest)
    print("Visible takeoffs: level, main, standing, skips, out, back",level,main,standing,skips,out,back)
end
