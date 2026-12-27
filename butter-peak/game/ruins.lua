-- Each row describes one screen, read from the bottom up. Numbers are
-- landing centers, negative for climbable pillars. A fork gives the step,
-- berry center, rise and optional cover height. A wide step doubles as cover.
-- The narrow and crack fields mark the corresponding main-route steps.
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
    {turn,144,225,137,78,152,232, fork={2,39,4}},
    {ripple,177,124,69,137,198,254,-174},
    {stair,241,142,201,125,62,148},
    {drift,59,131,187,246,168,112},
    {high,199,135,60,151,-234},
    {turn,153,82,172,243,156,73, fork={2,260,4}},
    {stair,126,191,254,175,-99,171},
    {ripple,99,157,92,151,226,166,108, crack=3},
    -- The drowned gate. Long sweeps interrupted by close switchbacks.
    {rise,178,114,-201,145,223,153},
    {stair,94,185,246,168,74,154},
    {rush,225,169,96,189,259,161,101,158, fork={3,259,21}, wide=5},
    {drift,249,176,112,60,145,-219},
    {high,148,41,129,212,125, narrow=2, crack=1},
    {turn,191,247,188,-100,175,243},
    {stair,154,94,163,98,187,103},
    {rise,161,80,177,230,161,-243, fork={2,261,14,44}},
    {ripple,189,127,66,142,207,150,91},
    {high,178,103,182,251,178},
    -- Spillways. Follow the spray across the channel.
    {drift,249,140,78,169,82,143, narrow=2},
    {turn,73,138,197,112,175,-91},
    {stair,156,73,174,239,165,88, fork={2,259,6}},
    {rise,164,96,181,125,191,250},
    {rush,193,139,81,151,88,146,204,127},
    {high,211,149,40,133,228, narrow=3, crack=2},
    {ripple,172,110,183,126,211,158,88},
    {drift,160,243,152,98,178,252, fork={2,51,2,54}},
    {stair,196,-112,181,121,199,119},
    {turn,203,147,88,171,89,174},
    -- Root bridges. Short skips among the hanging planters.
    {rush,113,175,233,169,109,166,221,166},
    {rise,244,132,68,154,90,-176, narrow=2},
    {ripple,150,224,130,67,156,231,151, fork={2,30,5}},
    {high,76,159,49,143,106, narrow=3, crack=2},
    {drift,196,119,63,131,190,246},
    {turn,177,112,181,67,157,-89, narrow=4},
    {rush,146,211,149,93,155,212,154,96},
    {stair,156,236,138,63,140,220, fork={2,44,3}},
    {rise,154,232,-158,96,163,82},
    {high,158,91,173,246,171},
    -- Wind gardens. Tall solitary piers and runs of lily pads.
    {stair,83,150,210,95,181,105, narrow=4},
    {ripple,171,229,162,98,164,243,193},
    {rise,142,62,162,220,150,71, fork={2,257,0,45}},
    {turn,140,82,143,261,171,239, narrow=4},
    {high,158,221,109,45,148, narrow=3, crack=2},
    {rush,208,150,91,154,216,156,99,175},
    {drift,96,182,117,185,-106,195},
    {stair,253,156,76,176,92,171, fork={3,261,14}},
    {ripple,104,167,107,168,228,157,95},
    {high,170,244,133,82,184, narrow=3},
    -- The sun road. One final cascade, then a short walk to the altar.
    {turn,105,169,233,112,208,150, narrow=4},
    {rise,83,161,276,184,115,-179, narrow=3},
    {stair,100,155,237,136,218,141, fork={3,44,6}},
    {drift,225,146,206,142,30,125, narrow=5},
    {high,212,98,178,123,72, narrow=2, crack=1},
    {rush,135,199,144,83,154,215,157,95},
    {ripple,151,210,142,208,148,85,-153},
    {rise,64,147,225,140,82,158, fork={3,39,3,53}},
    {stair,243,175,57,153,249,160, narrow=3},
    {{32,34,36},82,163,244},
}

-- Two screens per fork. The broad bank below the open side catches both
-- short and long jumps, one step down on Frost and three on Ember.
local even={40,40,40,40,40,40}
local crossings={even, {42,36,44,32,46,40}, {36,44,38,46,34,42}}
local function forkRows(n,level)
    local frost=level==2
    local bank=frost and 6 or 4
    local approach={even,158,76,151,72,166,235,catch=bank}
    approach[bank+1]=64
    local rise=crossings[1+n%3]
    local bud=(frost and 38 or 32)-(n>30 and 2 or 0)
    local row={rise,145+n%6,218+n%24,139+n%9,60+n%17,154,fork={2,bud,0,rise[3]}}
    if (n+level)%2==0 then
        for _,r in ipairs{approach,row} do
            for i=2,#r do r[i]=320-r[i] end
        end
        row.fork[2]=320-bud
    end
    local nextX=math.abs(screens[n+1][2])
    row[7]=nextX+(nextX>160 and -90 or 90)
    return approach,row
end

local function build(level)
    local rows={unpack(screens)}
    if level>1 then
        for n,row in ipairs(screens) do
            if row.fork then rows[n-1],rows[n]=forkRows(n,level) end
        end
    end
    local ledges={{x=0,y=14365,w=320,kind="shore",passed=0}}
    local berries={}
    local function add(cx,y,w,kind)
        ledges[#ledges+1]={x=cx-w/2,y=y,w=w,kind=kind,passed=#berries}
    end
    local mirror=false
    for n,row in ipairs(rows) do
        local harder=level>1 and row==screens[n] and n<60
        -- Reverse alternate runs between forks, including the exit step.
        if level>1 and row.fork then mirror=(n+level)%2==0 and n<58 end
        local y=ledges[#ledges].y
        for j,h in ipairs(row[1]) do
            y=y-h
            local x=row[j+1]
            local w=n<3 and 80 or (h<32 or j==#row[1]) and 64 or 48
            if j==row.wide then w=80 end
            if j==row.catch then w=128 end
            if harder and n>1 and x>0 and j~=row.crack and j-1~=row.narrow and j+1~=row.narrow then
                -- Stretch switchbacks away from the centre, then thin the steps.
                local stretch=level==2 and 2 or 4
                x=x+(x<160 and -stretch or stretch)
                if j~=row.narrow and h>=32 and j<#row[1] then
                    w=level==2 and 40 or 32
                end
            end
            if mirror and (harder or (row.fork and j==#row[1])) then
                x=x<0 and -320-x or 320-x
            end
            if j==row.narrow then add(x,y,n<31 and 24 or 16,"stone")
            elseif x<0 then add(-x,y,48,"pillar")
            elseif h<32 and n>3 then add(x,y,w,"leaf")
            else add(x,y,w,"stone") end
            local p=ledges[#ledges]
            if harder and level==3 and p.kind=="stone" and j~=row.crack and
                ((n==1 and j==6) or (n>3 and p.w>=32 and j==2) or (n>30 and j==4 and p.w==32)) then
                p.kind="tilt"
                p.delay=n<10 and 60 or n<30 and 42 or 30
            elseif harder and p.kind=="stone" and j~=row.crack and
                ((n==1 and j==2) or (n>3 and p.w>=32 and (n+j)%(level==2 and 5 or 3)==0)) then
                p.kind="ice"
            end
            if j==row.crack then ledges[#ledges].crack=n==10 and 150 or 90 end
            if row.fork and j==row.fork[1] then
                local cx=row.fork[2]
                local by=y-row.fork[3]
                add(cx,by,16,"bud")
                berries[#berries+1]={cx,by-16}
                ledges[#ledges].berry=#berries
                if not row.wide then ledges[#ledges].cover=row.fork[4] or 48 end
            end
        end
    end
    add(160,62,140,"altar")
    -- Append cover after the altar to keep every BP3 landing number stable.
    local top=#ledges
    for id=1,top do
        local b=ledges[id]
        if b.cover then
            local above=ledges[id+2]
            local y=b.y-b.cover
            if level>1 then
                add(b.x<160 and 56 or 264,y,112,"stone")
            elseif y==above.y then
                -- Continue the low leaf to the left bank.
                add(1+above.x/2,y,above.x-2,"stone")
            else
                add(b.x<160 and 48 or 259,y,80,"stone")
            end
            ledges[#ledges].passed=b.berry
        end
    end
    local terrain={}
    for id,p in ipairs(ledges) do
        p.id=id
        terrain[id]=p
    end
    table.sort(terrain,function(a,b) return a.y>b.y end)
    return {level=level,ledges=ledges, terrain=terrain, top=top, berries=berries}
end
return {build(1),build(2),build(3)}
