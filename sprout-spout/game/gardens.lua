local board = require 'board'
local beds = require 'beds'
local G = {count=#beds, page=12, remix=#beds+1}

local function flip(path)
    return (path:gsub('[UD]',{U='D',D='U'}))
end

function G.bed(n, round)
    local remix=n==G.remix
    -- Visit the later gardens in a different order. Reverse the walk
    -- when swapping inlet and pot, so both solutions survive the reflection.
    local seed=remix and round or n
    if remix then n=G.page+1+(round*37)%(#beds-G.page) end
    local row,grid,short,long=unpack(beds[n])
    local w=grid:find('/')-1
    grid=grid:gsub('/','')
    local h=#grid/w
    local b={w=w,h=h,row=row,world=math.ceil(n/G.page),rocks={},stars={},start={},queue={}}
    if remix then
        if round%2==0 then
            local _,goal=board.route(b,short)
            grid=grid:reverse()
            short,long='R'..short:sub(2):reverse(),'R'..long:sub(2):reverse()
            b.row=h+1-goal
        else
            local rows={}
            for j=h,1,-1 do rows[#rows+1]=grid:sub((j-1)*w+1,j*w) end
            grid=table.concat(rows)
            short,long=flip(short),flip(long)
            b.row=h+1-row
        end
    end
    b.short,b.goal=board.route(b,short)
    b.long=board.route(b,long)
    -- Keep both kinds visible in every three-piece tray. Spare pieces
    -- let the player turn off the suggested path without getting stuck.
    local queue=b.queue
    local function offer(tile)
        local n=#queue
        if n>1 and (queue[n]<3)==(tile<3) and (queue[n-1]<3)==(tile<3) then
            queue[n+1]=tile<3 and 3 or 1
        end
        if queue[#queue]==tile then tile=board.turn[tile] end
        queue[#queue+1]=tile
    end
    local used={}
    for _,step in ipairs(b.long) do used[step.i]=true end
    for j,step in ipairs(b.short) do
        local i,tile=step.i,step.tile
        used[i]=true
        local mark=grid:sub(i,i)
        if mark=='+' and not remix then b.start[i]=tile
        elseif mark=='?' then b.start[i]=board.turn[board.turn[board.turn[tile]]]
        else
            local turns=0
            if n>3 then turns=(seed*7+j*3+math.floor(j/3))%4 end
            for _=1,turns do tile=board.turn[tile] end
            offer(tile)
        end
    end
    -- End opposite the first piece so the same rule holds at wraparound.
    offer(1) offer(3) offer(2) offer(4)
    if queue[1]>2 then offer(1) end
    for i=1,#grid do
        local mark=grid:sub(i,i)
        if mark=='*' then b.stars[i]=true
        elseif mark=='#' or (remix and not used[i] and (i+seed)%3==0) then b.rocks[i]=true end
    end
    return b
end
return G
