-- Short, independent toy noises. No audio files, streaming or music.
local S = {}
local sounds = {
    move={430,710,.035}, put={280,125,.09}, rotate={540,940,.065},
    undo={660,285,.08}, water={180,590,.28}, leak={350,110,.18},
    bloom={360,1240,.29}, menu={470,680,.075}
}
function S.load()
    if not love.audio then return end
    for name,e in pairs(sounds) do
        local f,to,duration=unpack(e)
        local n=math.floor(22050*duration)
        local data=love.sound.newSoundData(n,22050,16,1)
        local a=0
        for i=0,n-1 do
            local t=i/n
            a=a+2*math.pi*(f+(to-f)*t)/22050
            local wave=math.sin(a+.28*math.sin(2*a))
            data:setSample(i,.18*wave*math.min(1,t*20)*(1-t)^2)
        end
        S[name]=love.audio.newSource(data,'static')
    end
end
function S.play(name)
    local sound=S[name]
    if sound then sound:stop() sound:play() end
end
return S
