local B={delta={U=-16,D=16,L=-1,R=1}}

function B.parse(rows)
    local b={w=#rows[1],h=#rows,par=rows.par,docks={},initial={boxes={},filled={},pushes=0}}
    local s=b.initial
    assert(b.w<=10 and b.h<=7)
    local boxes,pits=0,0
    for y,row in ipairs(rows) do
        assert(#row==b.w)
        for x=1,b.w do
            local i,c=y*16+x,row:sub(x,x)
            assert((' #-@$.~!|o'):find(c,1,true))
            if c=='@' then assert(not s.player) s.player,c=i,'-'
            elseif c=='$' then s.boxes[i],boxes,c=true,boxes+1,'-'
            elseif c=='.' then b.docks[#b.docks+1]=i
            elseif c=='!' then assert(not b.plate) b.plate=i
            elseif c=='|' then assert(not b.gate) b.gate=i
            elseif c=='o' then pits=pits+1 end
            if c~=' ' then b[i]=c end
        end
    end
    assert(s.player and #b.docks>0 and boxes==#b.docks+pits)
    assert((b.plate==nil)==(b.gate==nil))
    return b
end

function B.won(b,s)
    for _,i in ipairs(b.docks) do if not s.boxes[i] then return false end end
    return true
end

-- An occupied gate never closes on a crate or the puffin.
function B.open(b,s)
    return s.boxes[b.plate] or s.boxes[b.gate] or s.player==b.gate
end

local function free(b,s,i)
    return b[i] and b[i]~='#' and not s.boxes[i] and (i~=b.gate or B.open(b,s))
end

function B.walk(b,s,i)
    return free(b,s,i) and (b[i]~='o' or s.filled[i])
end

local function copy(t)
    local a={}
    for i in pairs(t) do a[i]=true end
    return a
end

-- Previous states are immutable. Walking shares both sets with the last push.
function B.step(b,s,key)
    local d=B.delta[key]
    local i=s.player+d
    if not s.boxes[i] then
        if B.walk(b,s,i) then
            return {player=i,boxes=s.boxes,filled=s.filled,pushes=s.pushes}
        end
        return
    end
    local j=i+d
    if not free(b,s,j) then return end
    while b[j]=='~' and free(b,s,j+d) do j=j+d end
    local boxes,filled=copy(s.boxes),s.filled
    boxes[i]=nil
    if b[j]=='o' and not filled[j] then
        filled=copy(filled)
        filled[j]=true
    else boxes[j]=true end
    return {player=i,boxes=boxes,filled=filled,pushes=s.pushes+1},j
end
return B
