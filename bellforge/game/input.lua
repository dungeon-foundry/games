local game=require 'game'
local keys={up='up',down='down',left='left',right='right',w='up',s='down',a='left',d='right',
    c='slash',['return']='slash',space='slash',z='roll',escape='pause',m='mute'}
-- Physical A is east, B south.
local pad={dpup='up',dpdown='down',dpleft='left',dpright='right',
    b='slash',a='roll',start='pause',back='mute'}
local I={}
function I.new(g,waitForCenter)
    local self,held={},{}
    local x,y=0,0
    local active,tap,repeatSlash
    local locked=waitForCenter
    local function digital()
        local left,right,up,down=0,0,0,0
        for _,k in pairs(held) do
            if k=='left' then left=1 elseif k=='right' then right=1
            elseif k=='up' then up=1 elseif k=='down' then down=1 end
        end
        return right-left,down-up
    end
    local function move()
        local dx,dy=digital()
        if dx==0 and dy==0 and active and not locked then
            local threshold=math.max(math.abs(x),math.abs(y))*.414
            dx=math.abs(x)>threshold and (x>0 and 1 or -1) or 0
            dy=math.abs(y)>threshold and (y>0 and 1 or -1) or 0
        end
        g.dx,g.dy=dx,dy
    end
    local function direction(k)
        return k=='left' or k=='right' or k=='up' or k=='down'
    end
    local menuStep
    local function flushMenu()
        if menuStep then game.press(g,menuStep) menuStep=nil end
    end
    local function button(id,key,down)
        if not key or (held[id]~=nil)==down then return end
        if not down or not direction(key) then flushMenu() end
        held[id]=down and key or nil
        if not down then
            if repeatSlash==id then repeatSlash=nil end
            return
        end
        if direction(key) then
            locked=locked or active
            if g.panel then
                -- Touch corners send two presses. Prefer the vertical step.
                held[id]='menu'
                if menuStep and (key=='up' or key=='down') then menuStep=key end
                for other,k in pairs(held) do
                    if id~=other and (direction(k) or k=='menu') then return end
                end
                menuStep=key
            else
                move()
                tap={g.dx,g.dy}
            end
        else
            if g.panel or key=='pause' then
                -- A menu can open and close between input updates.
                locked=locked or active
                repeatSlash=nil
            elseif key=='slash' then
                repeatSlash=id
            end
            move()
            game.press(g,key)
        end
    end
    function self.key(k,down) button(k,keys[k],down) end
    function self.pad(k,down) button('pad'..k,pad[k],down) end
    function self.axis(axis,v)
        if axis=='leftx' then x=v elseif axis=='lefty' then y=v else return end
        local strength=math.max(math.abs(x),math.abs(y))
        if g.panel and active then locked=true end
        if strength<=.32 then
            active,locked=false,false
        elseif strength>=.52 and not locked then
            active=true
            if g.panel then
                game.press(g,math.abs(x)>math.abs(y) and (x<0 and 'left' or 'right') or (y<0 and 'up' or 'down'))
                locked=true
            else
                move()
                tap={g.dx,g.dy}
            end
        end
    end
    function self.stickActive() return active or locked end
    function self.update()
        flushMenu()
        if g.panel then
            locked=locked or active
            repeatSlash,tap=nil,nil
            for id,k in pairs(held) do if direction(k) then held[id]='menu' end end
        end
        move()
        if tap and g.dx==0 and g.dy==0 then g.dx,g.dy=unpack(tap) end
        tap=nil
        g.hold=repeatSlash~=nil
    end
    return self
end
return I
