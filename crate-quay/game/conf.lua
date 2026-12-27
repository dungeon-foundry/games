function love.conf(t)
    t.identity = 'crate-quay'
    t.version = '11.5'
    t.window.title = 'Crate Quay'
    t.window.width, t.window.height = 640, 480
    t.modules.physics, t.modules.video = false, false
end
