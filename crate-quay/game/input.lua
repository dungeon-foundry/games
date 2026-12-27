local game=require 'game'
local delta=require('board').delta
local keys={up='U',down='D',left='L',right='R',w='U',a='L',s='D',d='R',
    z='undo',r='restart',escape='pause',c='ok',['return']='ok',space='ok'}
-- SDL labels by position. Printed B is south, X north and A east.
local pad={dpup='U',dpdown='D',dpleft='L',dpright='R',a='undo',y='restart',b='ok',start='pause'}
local I={}
function I.new(g)
    local self,held={},{}
    local active,direction,delay,stick,locked
    local x,y=0,0
    local function press(key)
        local board,pushes=g.b,g.s.pushes
        if game.press(g,key) then
            if g.previous then active,locked=nil,stick~=nil end
            g.dirty=true
            if board~=g.b or pushes~=g.s.pushes then g.commit=true end
        end
    end
    local function button(id,key,down)
        if not key or held[id]==down then return end
        held[id]=down
        if not down then
            if active==id then active=nil end
            return
        end
        active=nil
        if not delta[key] then locked=stick~=nil
        elseif not g.panel and not g.previous then active,direction,delay=id,key,.15 end
        press(key)
    end
    function self.click(key)
        button('mouse',key,true)
        button('mouse',key,false)
    end
    function self.key(k,down) button(k,keys[k],down) end
    function self.pad(k,down) button('pad'..k,pad[k],down) end
    function self.axis(axis,v)
        if axis=='leftx' then x=v elseif axis=='lefty' then y=v else return end
        local strength=math.max(math.abs(x),math.abs(y))
        if strength<=.32 then
            button('stick',stick,false)
            stick,locked=nil,false
        elseif strength>=.52 and not locked then
            local dir=math.abs(x)>math.abs(y) and (x<0 and 'L' or 'R') or (y<0 and 'U' or 'D')
            if dir~=stick then
                button('stick',stick,false)
                stick=dir
                button('stick',stick,true)
                locked=g.panel~=nil or g.previous~=nil
            end
        end
    end
    function self.update(dt)
        if active then
            delay=delay-dt
            if delay<=0 then
                press(direction)
                delay=delay+game.step
            end
        end
    end
    return self
end
return I
