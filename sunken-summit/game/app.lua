local Peak = require "peak"
local Input = require "input"
local Save = require "save"
local App = {}
App.__index = App

function App.new(dir, play)
    local saves={}
    for i=1,#Peak.routes do saves[i]=Save.load(dir,i) end
    local self=setmetatable({saves=saves, data=saves[1], pad=Input.new(),
        mode="choose", row=1, toast=0, debt=0}, App)
    function self.sound(name)
        if name=="quiet" or not self.data.mute then play(name) end
    end
    return self
end

function App:pause()
    self.pad=Input.new()
    if self.mode=="play" then self.mode,self.row="pause",1 end
end

function App:exit(choose)
    if self.game and not Save.write(self.data,self.game) then
        self.returning=choose
        self.mode,self.row="failed",1
    elseif choose then
        self.game,self.mode=nil,"choose"
    else
        self.quit=true
    end
end

local function replay(self)
    self.game=Peak.new(Save.fresh(self.data.level))
    self.mode="play"
    self.sound("jump")
end

function App:tick()
    local pad,mode=self.pad,self.mode
    local tap,g=pad.tap,self.game
    self.toast=math.max(0,self.toast-1)
    if mode=="choose" then
        local dir=pad:move()
        if dir~=0 then self.data=self.saves[(self.data.level-1+dir)%#self.saves+1] end
        if tap.A or tap.B or tap.start then
            self.game,self.mode=Peak.new(self.data),"play"
        end
        pad:finish(dir~=0 or self.mode~=mode)
        return
    end
    if tap.select or (mode=="pause" and tap.Y) then
        self.data.mute=not self.data.mute
        self.sound(self.data.mute and "quiet" or "tick")
        self.toast=65
    end

    if mode=="play" then
        if tap.start then
            self.mode,self.row="pause",1
        elseif g.win and g.win>=Peak.replayAt and tap.B then
            replay(self)
        else
            Peak.tick(g,pad:move(),tap.B,pad.held.B,self.sound)
            if g.win then self.data.lit=true end
        end
    elseif tap.B or tap.start then
        if mode=="failed" then self.mode,self.row="pause",self.returning and 3 or 4
        else self.mode="play" end
    elseif tap.nav then
        local count=mode=="pause" and 4 or 3
        self.row=(self.row-1+tap.nav)%count+1
        self.sound("tick")
    elseif mode=="pause" and tap.X then
        self.meter=not self.meter and {frames=0,time=0,max=0} or nil
    elseif tap.A then
        if mode=="failed" then
            if self.row==1 then self:exit(self.returning)
            elseif self.row==2 then self.mode,self.row="pause",self.returning and 3 or 4
            else self.quit=true end
        elseif self.row==1 then self.mode="play"
        elseif self.row==2 then replay(self)
        else self:exit(self.row==3) end
    end
    pad:finish(mode~=self.mode or self.game~=g)
end

function App:update(dt)
    local m=self.meter
    if m and self.mode=="play" then
        m.frames,m.time,m.max=m.frames+1,m.time+dt,math.max(m.max,dt)
        if m.time>=1 then
            m.label=("%.0f FPS  %.1f MS  %.0f MAX"):format(m.frames/m.time,m.time*1000/m.frames,m.max*1000)
            m.time,m.frames=0,0
        end
    end
    self.debt=math.min(self.debt+dt,.1)
    while self.debt>=1/60 and not self.quit do
        self:tick()
        self.debt=self.debt-1/60
    end
end

return App
