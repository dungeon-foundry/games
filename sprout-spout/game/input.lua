-- SDL names buttons by position. The RG40XX H prints A on the right, B
-- below, X above and Y on the left. Both direction sources share one repeat.
local game = require 'game'
local pad = {b='put', a='undo', y='rotate', x='water', start='start', back='mute',
             dpleft='left', dpright='right', dpup='up', dpdown='down'}
local keys = {a='put', b='undo', x='rotate', y='water', m='mute', escape='start',
              ['return']='start', left='left', right='right', up='up', down='down'}
local I = {}
local engage,release=.52,.32
local function axis(old,value)
    if value>=engage then return 1 end
    if value<=-engage then return -1 end
    if old*value>release then return old end
    return 0
end

function I.new(g)
    local self,held={},{}
    local ax,ay,x,y=0,0,0,0
    local rawX,rawY=0,0
    local tap,delay,padLocked,stick -- stick is nil until it crosses the engage threshold
    local function padHeld()
        return held.up or held.down or held.left or held.right
    end
    local function deflection()
        return math.max(math.abs(rawX),math.abs(rawY))
    end
    local function lockHeld()
        padLocked=padHeld()
        if stick then stick='locked' end
        x,y=0,0
    end
    local function directions()
        if padLocked then return end
        local sx,sy=ax,ay
        if stick=='locked' then sx,sy=0,0 end
        local u=(held.right or sx>0) and 1 or 0
        local v=(held.down or sy>0) and 1 or 0
        if held.left or sx<0 then u=u-1 end
        if held.up or sy<0 then v=v-1 end
        if u~=0 or v~=0 then
            if x*u+y*v<=0 or (g.panel and y==0 and v~=0) then
                tap,delay={u,v},.35
            elseif tap and u~=0 and v~=0 then
                tap={u,v}
            end
        end
        x,y=u,v
    end
    function self.update(dt)
        -- SDL sends axes separately. Only rearm after a complete neutral sample.
        if stick and deflection()<=release then stick=nil end
        if tap then
            game.move(g,tap[1],tap[2])
            if g.panel and (g.panel=='map' or tap[2]~=0) then lockHeld() end
            tap=nil
        elseif not g.panel and (x~=0 or y~=0) then
            delay=delay-dt
            if delay<=0 then
                game.move(g,x,y)
                delay=.135
            end
        end
    end
    local function button(action,down)
        if not action or held[action]==down then return end
        held[action]=down
        if action=='up' or action=='down' or action=='left' or action=='right' then
            if not padHeld() then padLocked=false
            elseif down and stick=='held' and deflection()<engage then
                -- Take over from drift without inheriting the stick repeat.
                stick,x,y='locked',0,0
            elseif down and stick=='locked' and deflection()>=engage then
                lockHeld()
            end
            directions()
        elseif down then
            if tap then self.update(0) end
            local panel,mode,bed=g.panel,g.mode,g.bed
            game.press(g,action)
            if panel~=g.panel or mode~=g.mode or bed~=g.bed then lockHeld() end
        end
    end
    function self.key(k,down) button(keys[k],down) end
    function self.pad(k,down) button(pad[k],down) end
    function self.axis(name,value)
        if name=='leftx' then rawX,ax=value,axis(ax,value)
        elseif name=='lefty' then rawY,ay=value,axis(ay,value)
        else return end
        if ax~=0 or ay~=0 then
            if padLocked then stick='locked'
            elseif not stick then stick='held' end
        end
        directions()
    end
    function self.reset()
        held,tap,padLocked,stick={},nil,false,nil
        ax,ay,rawX,rawY,x,y=0,0,0,0,0,0
    end
    return self
end
return I
