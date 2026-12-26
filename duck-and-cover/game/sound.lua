-- Short, single-voice toy sounds: length, start/end Hz, air, flutter.
local patches={
    egg={.10,600,160,.02}, kick={.09,360,90,.32}, pick={.15,500,1300,.02},
    quack={.27,460,180,.09,7}, peep={.21,800,1540,.02,6}, fizz={.12,1800,1020,.2},
    pop={.32,160,29,.49}, chain={.48,195,30,.52,9}, ouch={.26,260,76,.08,12},
    bonk={.12,250,610,.1}, warn={.22,285,380,.04,14}, splash={.26,605,104,.59},
    win={.42,290,1370,.05,12}, loss={.40,470,85,.09}, tick={.055,700,390,.01},
    go={.2,250,850,.02,9},
}
return function()
    if not love.audio then return function() end end
    local sources={}
    local noise=19
    for name,p in pairs(patches) do
        local n=math.floor(22050*p[1])
        local data=love.sound.newSoundData(n,22050,16,1)
        local phase,air=0,0
        for i=0,n-1 do
            local t=i/n
            local wobble=math.sin(6.283*i*(p[5] or 0)/22050)
            phase=phase+6.283*(p[3]+(p[2]-p[3])*(1-t)^2)*(1+wobble*.14)/22050
            noise=noise*16807%2147483647
            air=air*.54+noise/2147483647-.5
            local tone=math.sin(phase)+.26*math.sin(phase*2)+.18*math.sin(phase*3)
            local envelope=math.min(1,i/55)*(1-t)^1.5*(1+wobble*.43)
            data:setSample(i,((1-p[4])*tone+p[4]*air)*envelope*.34)
        end
        sources[name]=love.audio.newSource(data,"static")
    end
    return function(name)
        local source=sources[name]
        source:stop()
        source:play()
    end
end
