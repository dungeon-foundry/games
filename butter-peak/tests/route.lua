-- Only directions, jump and release. No teleportation or state edits.
local Peak=require "peak"
local Route={}
local launch={27,106,169,246,150,198,103,198,252,139,79,177,
              252,144,88,201,246,123,72,177,242,163,227}
local skips={
    [4]={to=6,launch=274,aim=220}, [8]={to=10,launch=198,aim=139},
    [14]={to=16,launch=145,aim=215}, [21]={to=23,launch=265,aim=260},
}

function Route.climb(app, frame, shortcuts, stop)
    local g=app.game
    local id=g.ground
    while id~=(stop or Peak.top) do
        local skip=shortcuts and skips[id]
        local dest=skip and skip.to or id+1
        local p=Peak.ledges[dest]
        local aim=skip and skip.aim or p.x+p.w/2
        local x=skip and skip.launch or launch[id]
        local dir=aim>x and 1 or -1
        for i=1,60 do
            if (g.x-x)*dir>=0 then break end
            frame(dir,false)
            assert(g.ground==id,"ran off "..id)
        end
        local hold=id>2
        for i=1,65 do
            local error=aim-g.x
            local turn=error>0 and 1 or -1
            if g.vx*error>0 and math.abs(error)<g.vx*g.vx/.72 then turn=-turn end
            if math.abs(error)<2 and math.abs(g.vx)<.8 then turn=0 end
            frame(turn,i==1 or (i<26 and hold))
            if g.ground then break end
        end
        assert(g.ground==dest,("from %d expected %d, landed %s at %.1f,%.1f"):format(
            id,dest,tostring(g.ground),g.x,g.y))
        id=dest
    end
end
return Route
