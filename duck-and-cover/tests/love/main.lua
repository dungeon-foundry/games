-- Load the real archive and drive its normal callbacks via SDL's process-local
-- virtual gamepad. Keep this harness and test data out of the shipped game.
local ffi=require "ffi"
ffi.cdef[[
int SDL_JoystickAttachVirtual(int type, int naxes, int nbuttons, int nhats);
int SDL_JoystickDetachVirtual(int index);
void *SDL_JoystickOpen(int index);
int SDL_JoystickSetVirtualAxis(void *pad, int axis, short value);
int SDL_JoystickSetVirtualButton(void *pad, int button, unsigned char value);
void SDL_JoystickClose(void *pad);
]]
local sdl=ffi.C
local index,pad,app
local stick=false
local buttons={kick=0,egg=1,remote=2,quack=3,mute=4,pause=6,up=11,down=12,left=13,right=14}
local axes={up={1,-1},down={1,1},left={0,-1},right={0,1}}
local function pump()
    love.event.pump()
    for name,p,k,v in love.event.poll() do
        if name=="joystickadded" then assert(p:isGamepad())
        elseif name=="joystickremoved" or name=="gamepadpressed" or name=="gamepadreleased" or name=="gamepadaxis" then
            love[name](p,k,v)
        end
    end
end
local function attach()
    index=sdl.SDL_JoystickAttachVirtual(1,6,15,0)
    assert(index>=0)
    pad=sdl.SDL_JoystickOpen(index)
    pump()
end
local function detach()
    sdl.SDL_JoystickClose(pad)
    assert(sdl.SDL_JoystickDetachVirtual(index)==0)
    pump()
end
local function axis(n,v)
    assert(sdl.SDL_JoystickSetVirtualAxis(pad,n,v*32767)==0)
    pump()
end
local function set(k,value)
    if stick and axes[k] then axis(axes[k][1],value*axes[k][2])
    else assert(sdl.SDL_JoystickSetVirtualButton(pad,buttons[k],value)==0) pump() end
end
local function tick(n)
    for _=1,n or 1 do love.update(1/60) end
end
local function tap(k)
    set(k,1) set(k,0) tick()
end
local function pause()
    tap("pause")
    assert(app.screen=="pause" and app.row==1)
end
-- Compare the actual painted caps with the letter glyphs, including which
-- side of the diagram is lit. Use a tiny test canvas, never the saved game.
local function checkLabels()
    local G,art,ink=love.graphics,require "art",require "ink"
    local canvas=G.newCanvas(32,40)
    for _,v in ipairs{{"egg","A",4,0},{"kick","B",0,3},{"quack","X",0,-3},{"remote","Y",-4,0}} do
        G.push("all")
        G.setCanvas(canvas)
        G.clear()
        art.button(v[1],16,16)
        ink.text(v[2],14,30,ink.ink)
        G.pop()
        local image=canvas:newImageData()
        for x=14,18 do for y=13,19 do
            local r,g,b,a=image:getPixel(x+v[3],y+v[4])
            local _,_,_,glyph=image:getPixel(x,y+17)
            assert(a==1 and (r<.2 and g<.2 and b<.3)==(glyph>0),v[2].." button")
        end end
    end
    print("PASS printed A egg, B kick, X quack and Y remote in physical positions")
end

-- Record the sprites painted by the package with words and audio off.
local function checkPictures()
    local G,art=love.graphics,require "art"
    local text,sprite=G.print,art.draw
    local icons,words,last={},{}
    G.print=function(s) words[s]=true end
    art.draw=function(name,...)
        icons[name],last=true,name
        sprite(name,...)
    end
    local menu=assert(love.filesystem.load("cart/menu.lua"))()
    local a={screen="help",page=3,time=0,data={mute=1}}
    G.push("all")
    local canvas=G.newCanvas(320,240)
    local function footer()
        G.setCanvas(canvas)
        G.clear()
        menu(a)
        G.setCanvas()
        return canvas:newImageData(1,1,0,221,210,19):getString()
    end
    local buttons=footer()
    assert(icons.b0 and icons.freeze and icons.buttonegg and icons.buttonkick)
    a.data.recovered=true
    assert(footer()==buttons and last=="yes")
    a.failed=true
    assert(footer()==buttons and last=="no")
    a.data.locked=true
    assert(footer()==buttons and last=="no")
    -- draw.lua captures art.draw at load time. Use the recorder above.
    local draw=assert(love.filesystem.load("cart/draw.lua"))()
    local function play(g)
        G.origin()
        icons,words={},{}
        a.screen,a.game="play",g
        draw(a)
    end
    local g=require("game").new("adventure",1,2,function() end,131)
    g.enemies,g.nests={},0
    play(g)
    assert(icons.closed and not icons.pool)
    g:breakCrate(g.gate)
    play(g)
    assert(icons.pool and not icons.closed)
    g=require("game").new("adventure",8,2,function() end,8*131)
    play(g)
    assert(icons.remote and words["FIND REMOTE"] and not icons.buttonremote)
    g:breakCrate(19)
    g.player.cell=19
    g:tick({},{})
    play(g)
    assert(g.player.remote and icons.buttonremote and words["Y POP EGGS"])
    G.pop()
    G.print,art.draw=text,sprite
    print("PASS wordless freeze target, visible A/B during recovery, failed or locked saves, gate and remote prompts")
end

local function check(pilot)
    local input=require "input"
    set("remote",1) assert(input.tap.remote) set("remote",0) tick()
    axis(2,.98) tick() assert(not next(input.held))
    for _,v in ipairs{.1,-.38,.54,-.54,0} do axis(1,v) tick() end
    assert(app.row==1)
    local rivals=app.data.rivals
    set("down",1) set("right",1) tick(12)
    assert(app.row==2 and app.data.rivals==rivals,"D-pad diagonal changed rival count")
    set("right",0) set("down",0) tap("up")
    axis(1,.60) tick()
    axis(0,.75) tick()
    axis(0,.45) tick()
    assert(app.row==2 and app.data.rivals==rivals)
    axis(0,0)
    axis(1,.39) tick()
    axis(1,.57) tick(60)
    assert(app.row==2 and input.held.down)
    set("down",1) tick() set("down",0) tick()
    assert(app.row==2 and input.held.down)
    axis(1,.27) tick()
    assert(not input.held.down)
    tap("up")
    stick=os.getenv("CONTROL")=="stick"
    assert(app.data.stage==1)
    tap("egg")
    assert(app.screen=="play")
    set("right",1) tick()
    assert(app.game.player.to==17)
    if stick then
        axis(1,.91) axis(0,.84) tick()
        assert(input.held.right and not input.held.down)
        axis(0,.45)
        assert(input.tap.down and input.held.down and not input.held.right)
    end
    detach()
    assert(app.screen=="pause" and not next(input.held))
    attach()
    tap("pause") tick(18)
    assert(app.game.player.cell==17 and not app.game.player.to)
    tap("kick") assert(app.game.player.kick>0)
    tap("quack") assert(app.game.player.shield>0)
    tap("mute") assert(app.data.mute==1) tap("mute")
    pause()
    local before=app.game.time
    tick(60) assert(app.game.time==before)
    set("down",1) tick(10) tap("egg") tick(36)
    if stick then
        axis(0,.9) axis(1,.45) tick(20)
        assert(not input.held.right)
        axis(0,0)
    end
    assert(app.screen=="play" and app.game.player.cell==16)
    set("down",0)
    -- Retry a fresh board, then finish it using only real mapped events.
    pause() tap("down") tap("egg")
    for _=1,3600 do
        local actions=pilot(app.game)
        for k in pairs(actions) do set(k,1) set(k,0) end
        tick()
        if app.screen=="result" then break end
    end
    assert(app.screen=="result" and app.game.state=="won" and app.data.stage==2)
    assert(app.game.rescued>0 and app.game:unlocked() and app.game.at(app.game.player)==app.game.gate)
    tap("egg")
    assert(app.screen=="play" and app.game.level==2 and not app.meter)
    tap("egg") assert(app.game.player.laid==1)
    pause()
    for _=1,4 do tap("down") end
    tap("egg") tap("pause")
    tick(61)
    assert(app.meter.label:find("60 FPS") and app.meter.label:find("16.7 MS",1,true))
    love.update(.12)
    tick(60)
    assert(app.meter.label:find("120 MAX"))
    pause()
    for _=1,4 do tap("down") end
    tap("egg") assert(not app.meter)
    tap("down") tap("egg")
    assert(app.screen=="home")
    tap("left") assert(app.data.stage==1)
    tap("right") assert(app.data.stage==2)
    for j=2,4 do
        tap("down") assert(app.row==j)
        if j==2 then tap("right") assert(app.data.rivals==3) tap("left") end
        tap("egg") assert(app.mode==app.modes[j])
        tap("egg") assert(app.game.player.laid==1)
        pause() tap("down") tap("egg") assert(app.game.time==0)
        pause() tap("up") tap("up") tap("egg") assert(app.screen=="home")
    end
    tap("down") tap("egg") tap("left") tap("egg") assert(app.data.hat==1)
    tap("egg") tap("right") tap("egg")
    tap("down") tap("egg") tap("right") tap("right") tap("egg")
    assert(app.screen=="home")
    tap("down") tap("down")
    assert(app.row==1)
    print("PASS mapped "..(stick and "left stick" or "D-pad")..", drift, held transitions, reconnect, peep to gate to stage 2, frame meter, selection, all modes, retry, hats, help")
    tap("egg") pause() tap("up")
    local dir=app.data.dir
    app.data.dir=dir.."/missing"
    tap("egg")
    assert(app.screen=="failure" and not app.quit)
    tap("kick")
    assert(app.screen=="pause")
    tap("egg") assert(app.screen=="failure")
    app.data.dir=dir
    tap("egg")
    assert(app.quit)
    print("PASS failed save, back, retry and save + exit")
end
function love.load()
    local home=assert(os.getenv("DUCK_TEST_HOME"))
    assert(love.filesystem.getSaveDirectory():sub(1,#home+1)==home.."/")
    local f=assert(io.open(os.getenv("CART"),"rb"))
    local archive=love.filesystem.newFileData(f:read("*a"),"duck.love")
    f:close()
    assert(love.filesystem.mount(archive,"cart"))
    love.filesystem.setRequirePath("cart/?.lua")
    local App=require "app"
    local new=App.new
    App.new=function(...) app=new(...) return app end
    assert(love.filesystem.load("cart/main.lua"))()
    love.load()
    if os.getenv("PROFILE") then
        assert(love.filesystem.load("profile.lua"))(app)
        love.event.quit()
        return
    end
    if os.getenv("RELOAD") then
        assert(app.data.cleared==1 and app.data.stage==2 and app.data.seq>0 and not app.data.locked)
        local function key(k)
            love.keypressed(k,k,false)
            love.keyreleased(k,k)
            tick()
        end
        key("left") key("z") key("space") key("right") tick(11)
        assert(app.game.player.laid==1 and app.game.player.cell==17)
        key("c") key("x")
        assert(app.game.player.shield>0 and app.game.player.kick>0)
        love.focus(false) assert(app.screen=="pause")
        key("escape") assert(app.screen=="play")
        key("return") key("up") key("z") assert(app.quit)
        print("PASS cold reload, keyboard and focus pause")
        return
    end
    local pilot=dofile(assert(os.getenv("PILOT")))
    checkLabels()
    checkPictures()
    attach()
    check(pilot)
    detach()
end
function love.errorhandler(msg)
    print(debug.traceback(msg))
    return function() return 1 end
end
