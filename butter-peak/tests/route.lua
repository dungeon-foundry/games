-- Only directions, jump and release. No teleportation or state edits.
local Peak=require "peak"
local ledges=Peak.ledges
local Route={}
function Route.climb(app, frame, shortcuts, stop)
    local g=app.game
    local id=g.ground
    while id~=(stop or Peak.top) do
        local dest=id+1
        if ledges[dest].berry then dest=dest+1 end
        local nextStep=ledges[dest+1]
        if shortcuts and nextStep and (nextStep.berry or
            (ledges[dest+2] and not ledges[dest+2].berry and ledges[id].y-nextStep.y<=58 and math.abs(nextStep.x+nextStep.w/2-g.x)<95)) then
            dest=dest+1
        end
        local p=ledges[dest]
        local aim=p.x+p.w/2
        local dir=aim>g.x and 1 or -1
        local takeoff=ledges[id]
        local edge=dir==1 and takeoff.x+takeoff.w-6 or takeoff.x+6
        for _=1,120 do
            if (edge-g.x)*dir<=1 or (aim-g.x)*dir<=65 then break end
            frame(dir,false)
            assert(g.ground==id,"ran off "..id)
        end
        for i=1,65 do
            local error=aim-g.x
            local turn=error>0 and 1 or -1
            if g.vx*error>0 and math.abs(error)<g.vx*g.vx/.72 then turn=-turn end
            if math.abs(error)<2 and math.abs(g.vx)<.8 then turn=0 end
            frame(turn,i==1 or (i<26 and id>2))
            if g.ground then break end
        end
        assert(g.ground==dest,("from %d expected %d, landed %s at %.1f,%.1f"):format(
            id,dest,tostring(g.ground),g.x,g.y))
        id=dest
    end
end
return Route
