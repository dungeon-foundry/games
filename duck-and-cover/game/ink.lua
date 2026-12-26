-- A 320 by 240 pixel stage, shown at 2x on the handheld.
local G=love.graphics
local I={ink="14162f",white="fff9df",gold="ffdf55",red="ff5860",mint="6cf5bc",blue="75ddff"}
local colors={}
function I.color(hex,alpha)
    local c=colors[hex]
    if not c then
        local n=tonumber(hex,16)
        c={math.floor(n/65536)/255,math.floor(n/256)%256/255,n%256/255}
        colors[hex]=c
    end
    G.setColor(c[1],c[2],c[3],alpha or 1)
end
-- Once the atlas is painted, use its white texel for flat fills too.
-- LÖVE can then batch sprites, flashes and UI shapes in the same draw.
local atlas,pixel
function I.useAtlas(texture)
    atlas=texture
    local w,h=texture:getDimensions()
    pixel=G.newQuad(w-1,h-1,1,1,w,h)
end
function I.rect(x,y,w,h,c,alpha)
    I.color(c,alpha)
    if atlas then G.draw(atlas,pixel,math.floor(x),math.floor(y),0,w,h)
    else G.rectangle("fill",math.floor(x),math.floor(y),w,h) end
end
function I.box(x,y,w,h,c)
    I.rect(x+2,y,w-4,h,c)
    I.rect(x,y+2,w,h-4,c)
    I.rect(x+1,y+1,w-2,h-2,c)
end
function I.oval(x,y,rx,ry,c)
    for k=-ry,ry do
        local s=math.floor(rx*math.sqrt(1-(k/(ry+.5))^2)+.4)
        I.rect(x-s,y+k,s*2+1,1,c)
    end
end
function I.line(x,y,u,v,c)
    local steps=math.max(math.abs(u-x),math.abs(v-y),1)
    for i=0,steps do
        I.rect(x+.5+(u-x)*i/steps,y+.5+(v-y)*i/steps,1,1,c)
    end
end
function I.star(x,y,c)
    I.rect(x-2,y,5,1,c)
    I.rect(x,y-2,1,5,c)
end
function I.stamp(x,y,rows,pal)
    for j,row in ipairs(rows) do
        for i=1,#row do
            local c=pal[row:sub(i,i)]
            if c then I.rect(x+i-1,y+j-1,1,1,c) end
        end
    end
end

-- Prepaint opaque scenery at the game's native resolution.
function I.layer(canvas,paint,...)
    canvas=canvas or G.newCanvas(320,240)
    G.push("all")
    G.origin()
    G.setCanvas(canvas)
    paint(...)
    G.pop()
    return canvas
end

-- Original five-column lettering. Each pair of hex digits is one row.
local glyphs={
 A="0e11111f111111",B="1e11111e11111e",C="0f10101010100f",D="1e11111111111e",
 E="1f10101e10101f",F="1f10101e101010",G="0f10101711110f",H="1111111f111111",
 I="07020202020207",J="0702020202120c",K="11121418141211",L="1010101010101f",
 M="111b1515111111",N="11191915131311",O="0e11111111110e",P="1e11111e101010",
 Q="0e11111115120d",R="1e11111e141211",S="0f10100e01011e",T="1f040404040404",
 U="1111111111110e",V="111111110a0a04",W="11111115151b11",X="11110a040a1111",
 Y="11110a04040404",Z="1f01020408101f",["0"]="0e11131519110e",["1"]="02060202020207",
 ["2"]="1e01010e10101f",["3"]="1e01010e01011e",["4"]="02060a121f0202",["5"]="1f10101e01011e",
 ["6"]="0e10101e11110e",["7"]="1f010204080808",["8"]="0e11110e11110e",["9"]="0e11110f01010e",
 ["!"]="01010101010001",["?"]="1e010106040004",["&"]="0c12140815120d",["/"]="01010204081010",
 ["+"]="0004041f040400",["-"]="0000000f000000",["."]="00000000000303",[":"]="00030300030300",
 ["'"]="01010000000000",["<"]="01020408040201",[">"]="08040201020408",[" "]="00000000000000",
}
local font
function I.init()
    local chars="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?&/+-.: '<>"
    local data=love.image.newImageData(6*#chars+1,7)
    local x=0
    for i=1,#chars do
        local c=chars:sub(i,i)
        local width=({I=3,["1"]=3,["!"]=1,["."]=2,[":"]=2,["'"]=1,["<"]=4,[">"]=4,["-"]=4,[" "]=3})[c] or 5
        data:setPixel(x,0,1,0,1,1)
        for j=0,6 do
            local row=tonumber(glyphs[c]:sub(2*j+1,2*j+2),16)
            for k=1,width do
                if math.floor(row/2^(width-k))%2==1 then data:setPixel(x+k,j,1,1,1,1) end
            end
        end
        x=x+width+1
    end
    for k=x,data:getWidth()-1 do data:setPixel(k,0,1,0,1,1) end
    font=G.newImageFont(data,chars,1)
    font:setFilter("nearest","nearest")
    G.setFont(font)
end
function I.text(s,x,y,c,size,align)
    s=tostring(s):upper()
    if webLetter then
        s=s:gsub("^([ABXY]) ",function(key) return webFace(key).." " end)
        if not webPad() then
            if s=="START" then s="ESC" elseif s=="SELECT" then s="M" end
        end
    end
    size=size or 1
    if align then x=x-math.floor(font:getWidth(s)*size*align) end
    I.color(c)
    G.print(s,math.floor(x),math.floor(y),0,size,size)
end
function I.center(s,x,y,c,size) I.text(s,x,y,c,size,.5) end
return I
