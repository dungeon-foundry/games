-- Each row describes one screen, read from the bottom up. Numbers are
-- landing centers, negative for climbable pillars. A fork gives the step,
-- firefly center, rise and optional cover height. A wide step doubles as cover.
-- Reach overrides selected centers for longer jumps.
local hop={20,23,43,46,32,36,40}
local stair={34,42,38,46,36,44}
local turn={40,28,28,48,46,50}
local high={48,46,50,48,48}
local drift={44,43,31,30,44,48}
local ripple={30,31,35,36,28,35,45}
local rush={32,27,29,34,32,27,29,30}
local rise={48,44,44,30,31,43}
local forkRise={50,44,46,28,28,44}
local screens={
    -- Lantern pool. Two taps, a high jump, then the first turn.
    {hop,87,161,-248,161,80,151,238},
    {stair,173,93,163,235,-159,80},
    {turn,144,225,137,78,152,232, fork={2,39,4}, reach={[1]=153,[5]=187}},
    {ripple,177,124,69,137,198,254,-174, reach={[4]=180}},
    {stair,241,142,201,125,62,148, reach={[2]=126,[3]=232}},
    {drift,59,131,187,246,168,112, reach={[1]=46,[2]=157}},
    {high,199,135,60,151,-234, reach={[3]=27,[4]=141}},
    {turn,153,82,172,243,156,73, fork={2,260,4}, reach={[1]=146,[5]=133}},
    {stair,126,191,254,175,-99,171, reach={[3]=279}},
    {ripple,99,157,92,151,226,166,108, crack=3, reach={[6]=111}},
    -- The drowned gate. Long sweeps interrupted by close switchbacks.
    {rise,178,114,-201,145,223,153, reach={[1]=216}},
    {stair,94,185,246,168,74,154, reach={[1]=42,[2]=162,[4]=149,[5]=36}},
    {rush,225,169,96,189,259,161,101,158, fork={3,259,21}, wide=5},
    {drift,249,176,112,60,145,-219, reach={[1]=269,[5]=167}},
    {high,148,41,129,212,125, narrow=2, crack=1, reach={[4]=231}},
    {turn,191,247,188,-100,175,243, reach={[5]=207}},
    {stair,154,94,163,98,187,103, reach={[2]=40,[3]=160,[4]=50,[5]=164}},
    {forkRise,161,80,177,230,161,-243, fork={2,261,14,44}},
    {ripple,189,127,66,142,207,150,91, reach={[3]=38,[4]=149}},
    {high,178,103,182,251,178, reach={[1]=197,[2]=91,[3]=194}},
    -- Spillways. Follow the spray across the channel.
    {drift,249,140,78,169,82,143, narrow=2, reach={[5]=62}},
    {turn,73,138,197,112,175,-91, reach={[4]=87,[5]=199}},
    {stair,156,73,174,239,165,88, fork={2,259,6}, reach={[1]=147,[5]=128}},
    {rise,164,96,181,125,191,250, reach={[2]=55,[3]=165}},
    {rush,193,139,81,151,88,146,204,127, reach={[4]=192}},
    {high,211,149,40,133,228, narrow=3, crack=2, reach={[5]=245}},
    {ripple,172,110,183,126,211,158,88, reach={[3]=224,[4]=113}},
    {{46,45,29,27,45,48},160,243,152,98,178,252, fork={2,51,2,54}, reach={[1]=165}},
    {stair,196,-112,181,121,199,119, reach={[4]=76,[5]=183}},
    {turn,203,147,88,171,89,174, reach={[4]=192,[5]=89,[6]=192}},
    -- Root bridges. Short skips among the hanging planters.
    {rush,113,175,233,169,109,166,221,166, reach={[5]=51,[6]=168}},
    {rise,244,132,68,154,90,-176, narrow=2, reach={[5]=61}},
    {{29,27,35,38,28,35,48},150,224,130,67,156,231,151, fork={2,30,5}, reach={[1]=143,[6]=266}},
    {high,76,159,49,143,106, narrow=3, crack=2, reach={[1]=57}},
    {drift,196,119,63,131,190,246, reach={[2]=83,[5]=237}},
    {turn,177,112,181,67,157,-89, narrow=4, reach={[1]=197,[2]=80}},
    {rush,146,211,149,93,155,212,154,96, reach={[4]=32,[5]=150}},
    {stair,156,236,138,63,140,220, fork={2,44,3}, reach={[1]=158,[5]=181}},
    {rise,154,232,-158,96,163,82, reach={[6]=51}},
    {high,158,91,173,246,171, reach={[2]=51,[3]=154,[4]=261}},
    -- Wind gardens. Tall solitary piers and runs of lily pads.
    {stair,83,150,210,95,181,105, narrow=4, reach={[1]=58}},
    {ripple,171,229,162,98,164,243,193, reach={[4]=48,[5]=164}},
    {forkRise,142,62,162,220,150,71, fork={2,257,0,45}, reach={[5]=105}},
    {turn,140,82,143,261,171,239, narrow=4, reach={[1]=181}},
    {high,158,221,109,45,148, narrow=3, crack=2},
    {rush,208,150,91,154,216,156,99,175, reach={[4]=209}},
    {drift,96,182,117,185,-106,195, reach={[2]=210,[4]=220}},
    {stair,253,156,76,176,92,171, fork={3,261,14}, reach={[2]=154}},
    {ripple,104,167,107,168,228,157,95, reach={[2]=222}},
    {high,170,244,133,82,184, narrow=3, reach={[5]=190}},
    -- The sun road. One final cascade, then a short walk to the altar.
    {turn,105,169,233,112,208,150, narrow=4, reach={[6]=99}},
    {rise,83,161,276,184,115,-179, narrow=3, reach={[1]=52}},
    {stair,100,155,237,136,218,141, fork={3,44,6}},
    {drift,225,146,206,142,30,125, narrow=5, reach={[2]=116}},
    {high,212,98,178,123,72, narrow=2, crack=1, reach={[4]=69}},
    {rush,135,199,144,83,154,215,157,95, reach={[4]=27,[5]=145}},
    {ripple,151,210,142,208,148,85,-153, reach={[3]=94,[4]=210}},
    {forkRise,64,147,225,140,82,158, fork={3,39,3,53}},
    {stair,243,175,57,153,249,160, narrow=3, reach={[5]=269,[6]=158}},
    {{32,34,36},82,163,244, reach={[1]=51,[2]=164,[3]=273}},
}

-- Ember chains are in screen coordinates, including the turns around
-- pillars. Shorter exits after a thin lip allow a fresh run on the next step.
local hotRush={31,30,31,30,31,30,31,26}
local hotTurn={38,31,30,47,45,49}
local ember={
    [4]={117,231,123,233,186,75,146},
    [5]={75,181,70,173,283,175},
    [6]={279,174,60,172,67,167},
    [9]={107,213,274,171,99,199},
    [10]={86,201,92,203,87,198,98},
    [11]={199,95,201,87,202,98},
    [14]={55,160,274,160,85,155},
    [15]={210,101,200,99,200},
    [16]={92,37,145,232,129,229},
    [19]={213,98,208,99,214,106,210},
    [20]={109,212,112,213,112},
    [21]={217,111,216,111,216,115},
    [24]={146,251,146,260,146,41},
    [25]={154,269,154,44,156,271,156,43},
    [26]={144,246,136,40,141},
    [29]={215,112,222,119,229,125},
    [30]={233,119,233,132,235,135},
    [31]={248,133,248,138,26,141,256,142},
    [34]={255,153,43,140,241},
    [35]={137,242,128,242,137,36},
    [36]={144,258,144,250,160,231},
    [39]={143,248,158,44,158,53},
    [40]={154,51,151,252,151},
    [41]={41,147,258,154,49,154},
    [44]={198,84,198,92,182,90},
    [45]={191,88,201,104,205},
    [46]={96,211,96,206,94,209,94,208},
    [49]={80,194,84,194,79,189,85},
    [50]={186,82,181,86,187},
    [51]={84,198,84,190,92,192},
    [54]={81,186,72,186,294,197},
    [55]={94,208,113,214,113},
    [56]={225,110,225,115,227,112,227,113},
    [59]={261,155,44,143,253,149},
    [60]={37,147,257},
}

-- Two screens per fork. The broad bank below the open side catches both
-- short and long jumps, one step down on Frost and three on Ember.
local even={40,40,40,40,40,40}
-- Rise out, rise back, launch width, distance out and distance back.
-- Mix short starts with long runways. Keep the two rises above a full jump.
local crossings={
    {40,40,48,121,112}, {46,34,32,111,118}, {34,46,64,135,107},
    {48,32,48,116,120}, {38,42,32,116,112}, {42,38,64,129,115},
    {32,48,32,121,107}, {44,36,48,119,115}, {36,44,64,135,107},
    {48,32,32,108,120}, {40,40,64,129,112}, {36,44,48,127,110},
}
local function forkRows(n,level)
    local frost=level==2
    local bank=frost and 6 or 4
    local approach={even,158,76,151,72,166,235,catch=bank}
    approach[bank+1]=72
    local jump=crossings[(n+2)/5]
    local rise={40,jump[1],jump[2],40,40,40}
    local bud=(frost and 38 or 32)-(n>30 and 2 or 0)
    approach.reach={[2]=48,[3]=158,[5]=174}
    if not frost then approach.reach[6]=254 end
    local row={rise,
        bud+jump[4]+(frost and 0 or 2),
        frost and (jump[2]>=44 and 244 or 250) or bud+jump[5]-7+math.floor(125-jump[2]/2),
        bud+jump[5]-(frost and 2 or 7),
        64,174,fork={2,bud,0},wide=4,runway=jump[3],
    }
    if not frost then
        approach.ice=3
        row.ice=2
        if n>15 then approach.crack=2 end
    end
    if (n+level)%2==0 then
        for i,x in pairs(approach.reach) do approach.reach[i]=320-x end
        for _,r in ipairs{approach,row} do
            for i=2,#r do r[i]=320-r[i] end
        end
        row.fork[2]=320-bud
    end
    local nextX=math.abs(screens[n+1][2])
    row[7]=nextX+(nextX>160 and -90 or 90)
    return approach,row
end

-- Keep the climbing pillars, recovery banks, cracked stones and the
-- run-up to each narrow jump. All widths have matching artwork.
local function setFooting(p,row,j,level,mirror)
    if p.crack or p.kind=="pillar" or j==row.catch or j==row.wide or j==row.narrow then return end
    local cx=row.reach and row.reach[j]
    if cx and mirror then cx=320-cx end
    local width=48-level*8
    if p.kind=="leaf" or j==#row[1] then width=width+8 end
    if p.kind=="ice" or p.delay then width=math.max(32,width) end
    if cx and p.kind=="stone" then width=math.max(24,width-8) end
    if j+1==row.narrow or j-1==row.narrow or (row.fork and j==row.fork[1]+2) then
        width=p.w
    elseif row.runway and j==1 then width=row.runway
    elseif level==1 and row.fork and j==row.fork[1]-1 then width=cx and 40 or p.w end

    p.x,p.w=(cx or p.x+p.w/2)-width/2,width
end

-- Give the opening five screens wider stones. After a crumbling step,
-- extend the landing toward the jump while keeping the old save range.
local function easeLanding(p,n,prev)
    local width=n<=5 and 48 or 40
    if p.crack then
        p.crack=p.crack*2
    elseif p.kind=="stone" and p.w<width then
        local extra=(width-p.w)/2
        p.x=p.x-extra
        if prev.crack then p.x=p.x+math.min(8,extra)*(p.x<prev.x and 1 or -1) end
        p.w=width
    end
end

local function build(level)
    local rows={unpack(screens)}
    if level>1 then
        for n,row in ipairs(screens) do
            if row.fork then rows[n-1],rows[n]=forkRows(n,level) end
        end
    end
    local ledges={{x=0,y=14365,w=320,kind="shore",passed=0}}
    local fireflies={}
    local function add(cx,y,w,kind)
        ledges[#ledges+1]={x=cx-w/2,y=y,w=w,kind=kind,passed=#fireflies}
    end
    local mirror=false
    for n,row in ipairs(rows) do
        local harder=level>1 and row==screens[n] and n<60
        -- Reverse alternate runs between forks, including the exit step.
        if level>1 and row.fork then mirror=(n+level)%2==0 and n<58 end
        local y=ledges[#ledges].y
        for j,h in ipairs(row[1]) do
            -- Stagger the short leaf pairs so a full jump cannot clear both.
            local heights=level==3 and (row[1]==rush and hotRush or row[1]==turn and hotTurn)
            y=y-(heights and heights[j] or h)
            local x=row[j+1]
            local w=n<3 and 80 or (h<32 or j==#row[1]) and 64 or 48
            if j==row.wide then w=level==1 and 80 or 128 end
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
                p.delay=n<10 and 30 or n<30 and 21 or 15
            elseif harder and p.kind=="stone" and j~=row.crack and
                ((n==1 and j==2) or (n>3 and p.w>=32 and (n+j)%(level==2 and 5 or 3)==0)) then
                p.kind="ice"
            end
            if j==row.crack then p.crack=n==10 and 75 or 45 end
            if level==3 and ember[n] then
                local width=(p.crack or p.kind=="pillar") and 48 or j==row.narrow and 16 or 24
                p.x,p.w=ember[n][j]-width/2,width
            elseif n>2 or row.catch then
                setFooting(p,row,j,level,mirror and harder)
                if j==row.ice then p.kind="ice" end
                if level==3 and row.fork and j==3 then p.x,p.w=p.x+4,16 end
            end
            -- Leave the star approach, return and cover in place.
            if level==1 and (not row.fork or j>row.fork[1]+2) then
                easeLanding(p,n,ledges[#ledges-1])
            end
            if row.fork and j==row.fork[1] then
                local cx=row.fork[2]
                local by=y-row.fork[3]
                add(cx,by,16,"bud")
                fireflies[#fireflies+1]={cx,by-16}
                ledges[#ledges].firefly=#fireflies
                if not row.wide then ledges[#ledges].cover=row.fork[4] or 48 end
            end
        end
    end
    add(160,62,140,"altar")
    -- Keep cover outside the main sequence of jumps.
    local top=#ledges
    for id=1,top do
        local b=ledges[id]
        if b.cover then
            local above=ledges[id+2]
            local y=b.y-b.cover
            if y==above.y then
                -- Continue the low leaf to the left bank.
                add(1+above.x/2,y,above.x-2,"stone")
            else
                add(b.x<160 and 48 or 259,y,80,"stone")
            end
            ledges[#ledges].passed=b.firefly
        end
    end
    local terrain={}
    for id,p in ipairs(ledges) do
        p.id=id
        terrain[id]=p
    end
    table.sort(terrain,function(a,b) return a.y>b.y end)
    return {level=level,ledges=ledges, terrain=terrain, top=top, fireflies=fireflies}
end
return {build(1),build(2),build(3)}
