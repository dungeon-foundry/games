function love.conf(t)
    t.identity = 'sprout-spout'
    t.version = '11.5'
    t.window.title = 'Sprout Spout'
    t.window.width, t.window.height = 640, 480
    t.modules.physics, t.modules.video = false, false
end
