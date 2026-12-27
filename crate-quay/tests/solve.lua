-- Dev only. Every edge costs one push. Flood each stance component to
-- reconstruct the intervening walks, keeping the shortest push depth.
local B=require 'board'
local keys={'U','D','L','R'}
local function cells(set)
    local list={}
    for i in pairs(set) do list[#list+1]=i end
    table.sort(list)
    return string.char(unpack(list))
end

return function(b)
    -- Mark possible origins of cargo that can reach a dock or pit
    -- backwards, ignoring other crates and allowing stops anywhere on ice.
    local viable,targets={},{}
    local function floor(i) return b[i] and b[i]~='#' end
    for i,c in pairs(b) do
        if c=='.' or c=='o' then targets[#targets+1]=i viable[i]=true end
    end
    for _,i in ipairs(targets) do
        for _,d in pairs(B.delta) do
            local j=i-d
            if floor(j) and floor(j-d) and not viable[j] then
                targets[#targets+1]=j
                viable[j]=true
            end
        end
    end
    -- Optional pits can leave surplus cargo. Only prune when too few
    -- crates can still reach targets to cover every dock.
    local function enough(s)
        local n=0
        for i in pairs(s.boxes) do if viable[i] then n=n+1 end end
        return n>=#b.docks
    end
    local seen,queue={},{}
    local function add(s,path)
        local todo,walk,minimum={s.player},{[s.player]=''},s.player
        for _,i in ipairs(todo) do
            for _,k in ipairs(keys) do
                local j=i+B.delta[k]
                if not walk[j] and B.walk(b,s,j) then
                    todo[#todo+1],walk[j]=j,walk[i]..k
                    minimum=math.min(minimum,j)
                end
            end
        end
        -- Leaving an unsupported gate is one-way. Preserve that stance,
        -- and use the actual stance (not the entry cell) for every push.
        if s.player==b.gate and not s.boxes[b.plate] then minimum=0 end
        local id=string.char(minimum)..cells(s.boxes)..'\0'..cells(s.filled)
        if seen[id] then return end
        seen[id]=true
        queue[#queue+1]={s=s,path=path,walk=walk,todo=todo}
    end
    add(b.initial,'')
    for index,node in ipairs(queue) do
        local s=node.s
        if B.won(b,s) then return node.path,s.pushes,index end
        for _,i in ipairs(node.todo) do
            for _,k in ipairs(keys) do
                if s.boxes[i+B.delta[k]] then
                    local stance={player=i,boxes=s.boxes,filled=s.filled,pushes=s.pushes}
                    local nextState,to=B.step(b,stance,k)
                    if nextState and (viable[to] or enough(nextState)) then add(nextState,node.path..node.walk[i]..k) end
                end
            end
        end
        queue[index]=false
    end
end
