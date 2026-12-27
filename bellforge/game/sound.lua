-- Short, single-event sounds. No tracks or external assets.
local S={}
local bank={}
function S.load()
    if not love.sound or not love.audio then return end
    for name,p in pairs({
        slash={850,90,.105},hit={210,47,.09},roll={360,110,.14},hurt={165,48,.23},
        chime={960,940,.52},ring={660,660,.86},pick={420,830,.13},warn={170,310,.18}
    }) do
        local n=math.floor(p[3]*22050)
        local data=love.sound.newSoundData(n,22050,16,1)
        for i=0,n-1 do
            local u=i/n
            local phase=2*math.pi*i*(p[1]+(p[2]-p[1])*u*.5)/22050
            local sample=math.sin(phase)+.35*math.sin(phase*2.71)
            data:setSample(i,.18*sample*math.min(1,i/60)*(1-u)^2)
        end
        bank[name]=love.audio.newSource(data,'static')
    end
end
function S.play(g,name)
    local src=bank[name]
    if src and not g.s.mute then src:stop() src:play() end
end
function S.quiet()
    for _,src in pairs(bank) do src:stop() end
end
return S
