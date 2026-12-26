-- Each row describes one screen, read from the bottom up. Numbers are
-- landing centers, negative for climbable pillars. A fork gives the step
-- and center of a second, smaller stone with a sun berry. The narrow field marks
-- one mandatory narrow landing between wide stones.
local hop={20,23,43,46,32,36,40}
local stair={34,42,38,46,36,44}
local turn={40,28,28,48,46,50}
local high={48,46,50,48,48}
local drift={46,45,29,27,45,48}
local ripple={29,27,35,38,28,35,48}
local rush={32,27,29,34,32,27,29,30}
local rise={50,44,46,28,28,44}
local screens={
    -- Lantern pool. Two taps, a high jump, then the first turn.
    {hop,87,161,-248,161,80,151,238},
    {stair,173,93,163,235,-159,80},
    {turn,144,225,137,78,152,232, fork={2,30}},
    {ripple,177,124,69,137,198,254,-174},
    {stair,241,142,201,125,62,148},
    {drift,59,131,187,246,168,112},
    {high,199,135,60,151,-234},
    {turn,153,82,172,243,156,73, fork={2,269}},
    {stair,126,191,254,175,-99,171},
    {ripple,99,157,92,151,226,166,108},
    -- The drowned gate. Long sweeps interrupted by close switchbacks.
    {rise,178,114,-201,145,223,153},
    {stair,94,185,246,168,74,154},
    {rush,225,169,96,189,244,161,101,158, fork={3,287}},
    {drift,249,176,112,60,145,-219},
    {high,148,41,129,212,125, narrow=2},
    {turn,191,247,188,-100,175,243},
    {stair,154,94,163,98,187,103},
    {rise,161,80,177,230,161,-243, fork={2,273}},
    {ripple,189,127,66,142,207,150,91},
    {high,178,103,182,251,178},
    -- Spillways. Follow the spray across the channel.
    {drift,249,140,78,169,82,143, narrow=2},
    {turn,73,138,197,112,175,-91},
    {stair,156,73,174,239,165,88, fork={2,270}},
    {rise,164,96,181,125,191,250},
    {rush,193,139,81,151,88,146,204,127},
    {high,211,149,40,133,228, narrow=3},
    {ripple,172,110,183,126,211,158,88},
    {drift,160,243,152,98,178,252, fork={2,47}},
    {stair,196,-112,181,121,199,119},
    {turn,203,147,88,171,89,174},
    -- Root bridges. Short skips among the hanging planters.
    {rush,113,175,233,169,109,166,221,166},
    {rise,244,132,68,154,90,-176, narrow=2},
    {ripple,150,224,130,67,156,231,151, fork={2,32}},
    {high,76,159,49,143,106, narrow=3},
    {drift,196,119,63,131,190,246},
    {turn,177,112,181,67,157,-89, narrow=4},
    {rush,146,211,149,93,155,212,154,96},
    {stair,156,236,138,63,140,220, fork={2,40}},
    {rise,154,232,-158,96,163,82},
    {high,158,91,173,246,171},
    -- Wind gardens. Tall solitary piers and runs of lily pads.
    {stair,83,150,210,95,181,105, narrow=4},
    {ripple,171,229,162,98,164,243,193},
    {rise,142,62,162,220,150,71, fork={2,256}},
    {turn,140,82,143,261,171,239, narrow=4},
    {high,158,221,109,45,148, narrow=3},
    {rush,208,150,91,154,216,156,99,175},
    {drift,96,182,117,185,-106,195},
    {stair,253,156,76,176,92,171, fork={3,273}},
    {ripple,104,167,107,168,228,157,95},
    {high,170,244,133,82,184, narrow=3},
    -- The sun road. One final cascade, then a short walk to the altar.
    {turn,105,169,233,112,208,150, narrow=4},
    {rise,83,161,276,184,115,-179, narrow=3},
    {stair,100,155,237,136,218,141, fork={3,38}},
    {drift,225,146,206,142,30,125, narrow=5},
    {high,212,98,178,123,72, narrow=2},
    {rush,135,199,144,83,154,215,157,95},
    {ripple,151,210,142,208,148,85,-153},
    {rise,64,147,225,140,82,158, fork={3,34}},
    {stair,243,175,57,153,249,160, narrow=3},
    {{32,34,36},82,163,244},
}

local ledges={{x=0,y=14365,w=320,kind="shore",passed=0}}
local berries={}
local function add(cx,y,w,kind)
    ledges[#ledges+1]={x=cx-w/2,y=y,w=w,kind=kind,passed=#berries}
end
for n,row in ipairs(screens) do
    local y=ledges[#ledges].y
    for j,h in ipairs(row[1]) do
        y=y-h
        local x=row[j+1]
        local w=n<3 and 80 or (h<32 or j==#row[1]) and 64 or 48
        if j==row.narrow then add(x,y,n<31 and 24 or 16,"stone")
        elseif x<0 then add(-x,y,48,"pillar")
        elseif h<32 and n>3 then add(x,y,w,"leaf")
        else add(x,y,w,"stone") end
        if row.fork and j==row.fork[1] then
            local cx=row.fork[2]
            add(cx,y,16,"bud")
            berries[#berries+1]={cx,y-16}
            ledges[#ledges].berry=#berries
        end
    end
end
add(160,62,140,"altar")
return {ledges=ledges, berries=berries}
