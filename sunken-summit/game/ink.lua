-- Paint one RGBA sprite sheet at load time. No shaders, fonts or runtime
-- drawing primitives. Coordinates within a sprite are clipped to its edges.
local I = {height=1280}
local floor,ceil,max,min = math.floor,math.ceil,math.max,math.min
local rows, sprites, left, top, width, height
local colors = {}
local function rgba(c)
    if not colors[c] then colors[c]=string.char(floor(c/65536),floor(c/256)%256,c%256,255) end
    return colors[c]
end

function I.begin()
    rows,sprites={},{}
    local clear=string.char(0,0,0,0)
    for y=1,I.height do
        local row={}
        for x=1,1024 do row[x]=clear end
        rows[y]=row
    end
end

function I.sprite(name,x,y,w,h)
    left,top,width,height=x,y,w,h
    sprites[name]={x=x,y=y,w=w,h=h}
end

function I.finish()
    for y,row in ipairs(rows) do rows[y]=table.concat(row) end
    local bytes=table.concat(rows)
    rows,colors=nil,{}
    return bytes,sprites
end

function I.rect(x,y,w,h,c)
    local p=rgba(c)
    local a,b=left+max(0,floor(x))+1,left+min(width,floor(x+w))
    for j=top+max(0,floor(y))+1,top+min(height,floor(y+h)) do
        local row=rows[j]
        for i=a,b do row[i]=p end
    end
end
local rect=I.rect

function I.oval(x,y,rx,ry,c)
    for v=-ry,ry do
        local span=floor(rx*math.sqrt(1-(v/(ry+.35))^2)+.4)
        rect(x-span,y+v,span*2+1,1,c)
    end
end

function I.round(x,y,w,h,r,c)
    rect(x,y+r,w,h-2*r,c)
    for i=0,r-1 do
        local d=r-floor(math.sqrt((r+.2)^2-(r-i)^2))
        rect(x+d,y+i,w-d*2,1,c)
        rect(x+d,y+h-i-1,w-d*2,1,c)
    end
end

function I.line(x,y,u,v,c,n)
    local steps=max(math.abs(x-u),math.abs(y-v),1)
    for i=0,steps do
        rect(x+(u-x)*i/steps+.5,y+(v-y)*i/steps+.5,n or 1,n or 1,c)
    end
end

function I.poly(points,c)
    local first,last=height,0
    for i=2,#points,2 do first,last=min(first,points[i]),max(last,points[i]) end
    for y=first,last-1 do
        local xx={}
        local x1,y1=points[#points-1],points[#points]
        for i=1,#points,2 do
            local x2,y2=points[i],points[i+1]
            if (y1>y)~=(y2>y) then xx[#xx+1]=x1+(x2-x1)*(y-y1)/(y2-y1) end
            x1,y1=x2,y2
        end
        table.sort(xx)
        for i=1,#xx,2 do rect(ceil(xx[i]),y,floor(xx[i+1])-ceil(xx[i])+1,1,c) end
    end
end

function I.stamp(x,y,pattern,palette)
    for j,row in ipairs(pattern) do
        for i=1,#row do
            local color=palette[row:sub(i,i)]
            if color then rect(x+i-1,y+j-1,1,1,color) end
        end
    end
end

function I.mix(a,b,t)
    local v=0
    for _,q in ipairs{65536,256,1} do
        v=v+floor((floor(a/q)%256)*(1-t)+(floor(b/q)%256)*t+.5)*q
    end
    return v
end

function I.star(x,y,c)
    rect(x-2,y,5,1,c)
    rect(x,y-3,1,7,c)
    rect(x-1,y-1,3,3,c)
end

return I
