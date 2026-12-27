-- Names inside the game are the letters on the RG40XX H, not SDL's letters.
local Input = {}
Input.__index = Input
Input.pad = {a="B", b="A", x="Y", y="X", start="start", back="select",
    dpleft="left", dpright="right", dpup="up", dpdown="down"}
Input.keys = {space="B", ["return"]="A", x="X", y="Y", escape="start", m="select",
    left="left", right="right", up="up", down="down", a="left", d="right", w="up", s="down"}
if webLetter then Input.keys.z,Input.keys.c="B","A" end

function Input.new()
    return setmetatable({held={}, sources={}, tap={}, x=0, y=0, stick=0}, Input)
end

local engage,release=.52,.32
local directions = {up=true, down=true, left=true, right=true}
local function tilt(self)
    return math.max(math.abs(self.x),math.abs(self.y))
end

local function direction(self)
    local h=self.held
    local digital=h.left or h.right or h.up or h.down
    -- A new D-pad press can take over from drift without reviving it on release.
    if digital and self.gesture=="held" and tilt(self)<engage then
        self.gesture,self.stick,self.tap.stick="blocked",0,nil
        if not self.digital then self.lock,self.center=false,false end
    end
    self.digital=digital
    self.active=digital or self.gesture=="held"
    if not self.active then
        self.lock, self.center = false, false
    elseif not self.lock then
        local nav = h.up and -1 or h.down and 1 or not digital and self.y or 0
        if math.abs(nav)>=engage then
            self.lock=true
            self.tap.nav=nav<0 and -1 or 1
        end
    end
end

function Input:button(key, down, source)
    if not key then return end
    local sources=self.sources[key] or {}
    self.sources[key]=sources
    sources[source or Input.pad]=down or nil
    down=next(sources)~=nil
    if down and not self.held[key] then self.tap[key]=true end
    self.held[key]=down
    if directions[key] then direction(self) end
end

function Input:axis(name, v)
    if name=="leftx" then self.x=v
    elseif name=="lefty" then self.y=v
    else return end
    if self.gesture=="blocked" then return end
    if math.abs(v)>=engage then self.gesture="held" end
    if name=="leftx" then
        if math.abs(v)>=engage then
            local dir=v<0 and -1 or 1
            if dir~=self.stick then self.tap.stick=dir end
            self.stick=dir
        elseif self.stick*v<=release then self.stick=0 end
    end
    direction(self)
end

function Input:move()
    if self.center then return 0 end
    local h,t=self.held,self.tap
    local l,r=h.left or t.left,h.right or t.right
    if l or r or h.up or h.down then return (r and 1 or 0)-(l and 1 or 0) end
    return self.stick~=0 and self.stick or t.stick or 0
end

function Input:finish(switched)
    -- SDL reports X and Y separately. Rearm only on a complete neutral sample.
    if self.gesture and tilt(self)<=release then
        self.gesture=nil
        direction(self)
    end
    if switched then self.center,self.lock=self.active,self.active end
    if next(self.tap) then self.tap={} end
end

return Input
