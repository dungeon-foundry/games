function love.conf(t)
    t.identity = "duck-and-cover"
    t.version = "11.5"
    t.window.title = "Duck & Cover"
    t.window.width, t.window.height = 640, 480
    t.window.vsync = 1
    t.modules.physics = false
    t.modules.video = false
end
