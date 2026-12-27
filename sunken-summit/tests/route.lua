-- Only directions, jump and release. No teleportation or state edits.
local Peak=require "peak"
local Route={}
function Route.steer(g,aim)
    local error=aim-g.x
    local turn=error>0 and 1 or -1
    if g.vx*error>0 and math.abs(error)<g.vx*g.vx/.72 then turn=-turn end
    if math.abs(error)<2 and math.abs(g.vx)<.8 then turn=0 end
    return turn
end

function Route.climb(app, frame, shortcuts, stop, hz)
    local g=app.game
    local ledges=g.route.ledges
    local id=g.ground
    while id~=(stop or g.route.top) do
        local dest=id+1
        if ledges[dest].firefly then dest=dest+1 end
        local takeoff=ledges[id]
        while g.snow and g.snow~=0 and not takeoff.crack do
            frame(Route.steer(g,takeoff.x+takeoff.w/2),false)
        end
        if hz==30 and takeoff.w<=24 and not takeoff.delay then
            -- At two ticks per sample, get a little run-up before reversing.
            local aim=takeoff.x+takeoff.w/2
            if takeoff.firefly then aim=aim+(aim<160 and -1 or 1) end
            for _=1,6 do frame(Route.steer(g,aim),false) end
        end
        local nextStep=ledges[dest+1]
        -- A full jump back from a firefly can land on the leaf at the apex.
        local reach=takeoff.firefly and 60 or 58
        if shortcuts and dest<g.route.top and (nextStep.firefly or
            (dest+1<g.route.top and not ledges[dest+2].firefly and takeoff.y-nextStep.y<=reach and math.abs(nextStep.x+nextStep.w/2-g.x)<95)) then
            dest=dest+1
        end
        local p=ledges[dest]
        local aim=p.x+p.w/2
        local dir=aim>g.x and 1 or -1
        local inset=hz==30 and 5.3 or 3.65
        local edge=dir==1 and takeoff.x+takeoff.w-inset or takeoff.x+inset
        if takeoff.w<=24 and g.vx*dir<0 then frame(dir,false) end
        for _=1,120 do
            if (edge-g.x)*dir<=0 or (aim-g.x)*dir<=65 then break end
            frame(dir,false)
            assert(g.ground==id,"ran off "..id)
        end
        assert(g.x>=takeoff.x and g.x<=takeoff.x+takeoff.w,"off edge "..id)
        for i=1,65 do
            frame(Route.steer(g,aim),i==1 or (i<(hz==30 and 13 or 26) and id>2))
            if g.ground then break end
        end
        assert(g.ground==dest,("from %d expected %d, landed %s at %.1f,%.1f"):format(
            id,dest,tostring(g.ground),g.x,g.y))
        assert(g.x>=p.x and g.x<=p.x+p.w,"off target "..dest)
        if takeoff.firefly then assert(not p.firefly and g.last==dest,"unsafe return from "..id) end
        if p.firefly then
            for _=1,5 do frame(0,false) end
            assert(g.ground==dest and Peak.hasFirefly(g,p.firefly) and id==dest-2,"missed firefly "..dest)
        end
        id=dest
    end
end
return Route
