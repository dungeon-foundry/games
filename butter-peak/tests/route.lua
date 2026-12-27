-- Only directions, jump and release. No teleportation or state edits.
local Peak=require "peak"
local ledges=Peak.ledges
local Route={}
function Route.steer(g,aim)
    local error=aim-g.x
    local turn=error>0 and 1 or -1
    if g.vx*error>0 and math.abs(error)<g.vx*g.vx/.72 then turn=-turn end
    if math.abs(error)<2 and math.abs(g.vx)<.8 then turn=0 end
    return turn
end

function Route.climb(app, frame, shortcuts, stop)
    local g=app.game
    local id=g.ground
    while id~=(stop or Peak.top) do
        local dest=id+1
        if ledges[dest].berry then dest=dest+1 end
        local takeoff=ledges[id]
        local nextStep=ledges[dest+1]
        -- A full jump back from a berry can land on the leaf at the apex.
        local reach=takeoff.berry and 60 or 58
        if shortcuts and nextStep and (nextStep.berry or
            (ledges[dest+2] and not ledges[dest+2].berry and takeoff.y-nextStep.y<=reach and math.abs(nextStep.x+nextStep.w/2-g.x)<95)) then
            dest=dest+1
        end
        local p=ledges[dest]
        local aim=p.x+p.w/2
        local dir=aim>g.x and 1 or -1
        local inset=p.berry and 2 or 6
        local edge=dir==1 and takeoff.x+takeoff.w-inset or takeoff.x+inset
        if takeoff.w<=24 and g.vx*dir<0 then frame(dir,false) end
        for _=1,120 do
            if (edge-g.x)*dir<=1 or (aim-g.x)*dir<=65 then break end
            frame(dir,false)
            assert(g.ground==id,"ran off "..id)
        end
        for i=1,65 do
            frame(Route.steer(g,aim),i==1 or (i<26 and id>2))
            if g.ground then break end
        end
        assert(g.ground==dest,("from %d expected %d, landed %s at %.1f,%.1f"):format(
            id,dest,tostring(g.ground),g.x,g.y))
        if takeoff.berry then assert(not p.berry and g.last==dest,"unsafe return from "..id) end
        if p.berry then
            assert(g.berries==2^(p.berry-1)-1 and id==dest-2)
            for _=1,3 do frame(0,false) end
            assert(Peak.hasBerry(g,p.berry),"missed berry "..p.berry)
        end
        id=dest
    end
end
return Route
