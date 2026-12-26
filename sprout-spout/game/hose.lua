local board = require 'board'
local p = require 'pixel'
local lg = love.graphics
local H = {}
local dx, dy = board.dx, board.dy
local dry  = {0x344c61,0x26314a,0xffef9c,0xffb633,0xb85a2c,p.ink}
local wet  = {0x63f9ff,0x008ae2,0xfff8a2,0xffbb29,0xb85727,p.ink}
local hint = {0xc2ffff,0x64dedb,0xfffffd,0xfff6cd,0xffeaae,0x30586c}

-- Measure from the centreline. Elbows are quarter circles centred on a
-- corner, with brass collars where two pieces meet.
local function color(r,tile,x,y,paint)
    local a,b=unpack(board.edges[tile])
    local u,v=x*dx[a]+y*dy[a], x*dx[b]+y*dy[b]
    local distance
    if tile<3 then distance=tile==1 and y or x
    else distance=math.sqrt((r-u)^2+(r-v)^2)-r end
    local rim=math.max(u,v)>r-math.floor(.29*r)
    local d=math.abs(distance)
    local radius=math.floor(r*.5+.5)+(rim and 2 or 0)
    if d>radius then return end
    if d>radius-1.6 then return paint[6] end
    if d<r*.21 then return paint[1] end
    if d<r*.21+1.1 then return paint[2] end
    if rim and math.max(u,v)<r-math.floor(.29*r)+1 then return paint[6] end
    if d>radius-3 then return paint[5] end
    if d<r*.21+2.6 or x+y< -r*.55 then return paint[3] end
    return paint[4]
end

local quads={}
function H.bake(s)
    if H.s==s then return end
    if H.sheet then H.sheet:release() end
    H.s=s
    H.sheet=lg.newCanvas(s*6,s*3)
    p.bake(H.sheet,function()
        for row,paint in ipairs{dry,wet,hint} do
            quads[row]={}
            for tile=1,6 do
                local u,v=(tile-1)*s,(row-1)*s
                quads[row][tile]=lg.newQuad(u,v,s,s,H.sheet:getDimensions())
                for y=0,s-1 do
                    local start,last=0,nil
                    for x=0,s do
                        local c
                        if x<s then c=color(s/2,tile,x-s/2+.5,y-s/2+.5,paint) end
                        if c~=last then
                            if last then p.rect(u+start,v+y,x-start,1,last) end
                            start,last=x,c
                        end
                    end
                end
            end
        end
    end)
end

function H.draw(x,y,tile,row,size)
    size=size or H.s
    lg.setColor(1,1,1,row==3 and .76 or 1)
    lg.draw(H.sheet,quads[row][tile],x-size/2,y-size/2,0,size/H.s,size/H.s)
end

function H.point(x,y,from,to,t)
    local r=H.s/2
    if board.opposite[from]==to then
        return x+r*dx[from]*(1-2*t),y+r*dy[from]*(1-2*t)
    end
    local a=r*(1-math.sin(t*math.pi/2))
    local b=r*(1-math.cos(t*math.pi/2))
    return x+a*dx[from]+b*dx[to],y+a*dy[from]+b*dy[to]
end
return H
