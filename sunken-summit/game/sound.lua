-- Small, single-shot effects. Duration, pitch sweep (Hz), air, level.
local effects={
    jump={.125,360,845,.04,.22}, kick={.14,520,1100,.11,.21},
    land={.085,202,79,.58,.21}, thump={.14,152,55,.42,.29},
    firefly={.19,830,1630,.01,.17}, tick={.055,520,408,.02,.16},
    ignite={.32,457,108,.12,.19}, happy={.33,695,1170,.015,.19},
}

return function()
    if not love.audio then return function() end end
    local clips={}
    for name,p in pairs(effects) do
        local n=math.floor(22050*p[1])
        local data=love.sound.newSoundData(n,22050,16,1)
        local phase,noise,air=0,37,0
        for i=0,n-1 do
            local f=i/n
            phase=phase+6.283*(p[2]+(p[3]-p[2])*f*(2-f))/22050
            noise=noise*16807%2147483647
            air=air*.63+(noise/2147483647-.5)
            local tone=math.sin(phase)+.17*math.sin(2*phase)
            local level=p[5]*math.min(1,i/49)*(1-f)^1.5
            data:setSample(i,level*((1-p[4])*tone+p[4]*air))
        end
        clips[name]=love.audio.newSource(data,"static")
    end
    return function(name)
        if name=="quiet" then love.audio.stop() return end
        clips[name]:stop()
        clips[name]:play()
    end
end
