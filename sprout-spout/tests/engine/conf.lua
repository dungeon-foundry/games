function love.conf(t)
    t.identity='sprout-spout-test'
    t.window.width,t.window.height=640,480
    t.window.vsync=0
    if os.getenv('SPROUT_TEST')=='paced' then
        t.window=false
        t.modules.graphics,t.modules.audio,t.modules.joystick=false,false,false
    end
end
