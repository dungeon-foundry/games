local Game=require "game"
local Save=require "save"
local App={}
App.__index=App
App.home={"Adventure","Battle","Survival","Chaos","Hats","How to Play","Save + Exit"}
App.pause={"Resume","Retry","How to Play","Sound","Frame time","Main Menu","Save + Exit"}
App.failure={"Try Again","Go Back","Quit Unsaved"}
App.modes={"adventure","battle","survival","chaos"}
App.hint={"","", "BEAT RIPPLE PIER","BEAT TOFFEE TOWN","BEAT MOONCAP WOOD",
          "BEAT FLOE SPA","BEAT COMET CARNIVAL","WIN A BATTLE","CLEAR WAVE 3","WIN CHAOS"}

function App.new(profile,play,seed)
    local a=setmetatable({data=profile,screen="home",row=1,time=0,seed=seed},App)
    a.sound=function(name) if profile.mute==0 then play(name) end end
    return a
end

function App:unlocked(hat)
    local d=self.data
    if hat<=7 then return d.cleared>=(hat-2)*6 end
    return (hat==8 and d.wins>0) or (hat==9 and d.waves>=3) or (hat==10 and d.score>0)
end

function App:save()
    self.failed=not Save.write(self.data)
    return not self.failed
end

function App:exit()
    if self:save() then self.quit=true
    elseif self.screen~="failure" then
        self.returnTo,self.oldRow=self.screen,self.row
        self.screen,self.row="failure",1
    end
end

function App:pauseGame()
    if self.screen=="play" then
        self.screen,self.row="pause",1
        self.game.player.turn=nil
    end
end

function App:start()
    local d=self.data
    local level=self.mode=="adventure" and d.stage or d.rivals
    self.seed=self.seed%2147483646+1
    self.game=Game.new(self.mode,level,d.hat,self.sound,self.mode=="adventure" and level*131 or self.seed)
    self.screen,self.reward="play",nil
    self.sound("go")
end

local function finish(a)
    local g,d=a.game,a.data
    local won=g.state=="won"
    if not won then a.sound("loss")
    else
        a.sound("win")
        if g.mode=="adventure" then
            if g.level%6==0 and g.level>d.cleared then a.reward=g.world+2 end
            d.cleared=math.max(d.cleared,g.level)
            d.stage=math.min(30,g.level+1)
            if g.hits==0 then
                local star=2^(g.level-1)
                if math.floor(d.stars/star)%2==0 then d.stars=d.stars+star end
            end
        elseif g.mode=="battle" then
            if d.wins==0 then a.reward=8 end
            d.wins=d.wins+1
        elseif g.mode=="chaos" then
            if d.score==0 then a.reward=10 end
            g.score=g.stars+math.floor((5400-g.time)/60)
            d.score=math.max(d.score,g.score)
        end
    end
    a.screen="result"
    a:save()
end

local function menu(a)
    a.game=nil
    a.screen,a.row="home",a.modeRow
end

local function cycle(n,change,total) return (n+change-1)%total+1 end

function App:tick(held,tap)
    self.time=self.time+1
    local d,screen=self.data,self.screen
    local accept=tap.egg
    local back=tap.kick
    if tap.mute then
        d.mute=1-d.mute
        self.muteTime=self.time+72
        self.sound("tick")
    end
    if screen=="play" then
        if tap.pause then self:pauseGame() return end
        local g=self.game
        g:tick(held,tap)
        -- Count the clear at the start of the break, before a pause or hit.
        if g.interlude and g.wave>d.waves then
            d.waves=g.wave
            if g.wave==3 then
                self.reward=9
                g:effect(g.at(g.player),"pickup","hat9")
                g:notice("WAVE 3! HAT WON!")
            end
        end
        if g.state~="play" then finish(self) end
        return
    end
    -- On a diagonal, select the row without also editing its value.
    local rows,change=App[screen],0
    if rows and (tap.up or tap.down) then
        self.row=cycle(self.row,tap.up and -1 or 1,#rows)
        self.sound("tick")
    elseif tap.left or tap.right then
        change=tap.right and 1 or -1
        self.sound("tick")
    end
    local row=self.row
    if screen=="home" then
        if row==1 then d.stage=cycle(d.stage,change,math.min(30,d.cleared+1)) end
        if row==2 then d.rivals=cycle(d.rivals,change,3) end
        if accept or tap.pause then
            if row<=4 then self.mode,self.modeRow=App.modes[row],row self:start()
            elseif row==5 then self.screen,self.hat="hats",d.hat
            elseif row==6 then self.screen,self.page,self.from="help",1,screen
            else self:exit() end
        elseif back then self.row=#App.home end
    elseif screen=="hats" then
        self.hat=cycle(self.hat,change,#App.hint)
        if back then self.screen="home"
        elseif accept and self:unlocked(self.hat) then
            d.hat,self.screen=self.hat,"home"
            self.sound("peep")
            self:save()
        end
    elseif screen=="help" then
        self.page=cycle(self.page,change,3)
        if back or tap.pause or (accept and self.page==3) then self.screen=self.from
        elseif accept then self.page=self.page+1 end
    elseif screen=="pause" then
        if back or tap.pause or (accept and row==1) then self.screen="play"
        elseif accept then
            if row==2 then self:save() self:start()
            elseif row==3 then self.screen,self.page,self.from="help",1,screen
            elseif row==4 then d.mute=1-d.mute self.sound("tick")
            elseif row==5 then
                if self.meter then self.meter=nil
                else self.meter={frames=0,seconds=0,peak=0,label="FPS ..."} end
            elseif row==6 then self:save() menu(self)
            else self:exit() end
        end
    elseif screen=="result" then
        if back then menu(self)
        elseif accept then self:start() end
    elseif screen=="failure" then
        if back or (accept and row==2) then self.screen,self.row=self.returnTo,self.oldRow
        elseif accept and row==1 then self:exit()
        elseif accept and row==3 then self.quit=true end
    end
end
return App
