-- Use only the normal button and axis events. This driver is shared by
-- LuaJIT checks and the LÖVE archive replay.
local P={}
function P.new(g,host,stick)
    local self={steps=0,edits=0}
    function self.pad(k)
        host.button(k,true)
        host.button(k,false)
        host.tick()
    end
    function self.move(x,y)
        local a=x>0 and 'dpright' or 'dpleft'
        local b=y>0 and 'dpdown' or 'dpup'
        if stick then
            host.axis('leftx',x*.8)
            host.axis('lefty',y*.8)
            host.axis('leftx',0)
            host.axis('lefty',0)
        else
            if x~=0 then host.button(a,true) end
            if y~=0 then host.button(b,true) end
            if x~=0 then host.button(a,false) end
            if y~=0 then host.button(b,false) end
        end
        host.tick()
    end
    local function sign(x) return x>0 and 1 or x<0 and -1 or 0 end
    function self.go(i)
        local w=g.bed.w
        local x,y=(i-1)%w,math.floor((i-1)/w)
        while g.cursor~=i do
            local old=g.cursor
            self.move(sign(x-(old-1)%w),sign(y-math.floor((old-1)/w)))
            assert(g.cursor~=old,'stuck moving on bed '..g.number)
            self.steps=self.steps+1
        end
    end
    function self.fit(step)
        local i,tile=step.i,step.tile
        if g.tiles[i]==tile then return end
        self.go(i)
        for _=1,#g.bed.queue+4 do
            local current=g.tiles[i]
            if current==tile then return end
            -- A tray piece may complete a shorter route before the detour.
            if g.mode=='run' then self.pad('x') self.pad('a') end
            self.pad(current and (current<3)==(tile<3) and 'y' or 'b')
            self.edits=self.edits+1
        end
        error('no matching hose on bed '..g.number)
    end
    function self.solve(route)
        for _,step in ipairs(route) do self.fit(step) end
        assert(g.flow.ready and #g.flow==#route)
        assert(g.mode=='run')
        for _=1,400 do
            if g.mode=='won' then return end
            host.tick()
        end
        error('flow failed on bed '..g.number)
    end
    return self
end
return P
