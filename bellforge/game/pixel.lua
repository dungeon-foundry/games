-- Integer drawing on a 320 x 240 canvas. Shapes are baked with nearest sampling.
local lg = love.graphics
local floor, abs = math.floor, math.abs
local P = {}
local function round(x) return floor(x+.5) end
local function color(c)
    lg.setColor(bit.rshift(c,16)/255,bit.band(bit.rshift(c,8),255)/255,bit.band(c,255)/255)
end
function P.rect(x,y,w,h,c)
    color(c)
    lg.rectangle('fill',round(x),round(y),w,h)
end
function P.box(x,y,w,h,r,c)
    color(c)
    x,y=round(x),round(y)
    lg.rectangle('fill',x,y+r,w,h-2*r)
    for i=1,r do
        lg.rectangle('fill',x+i,y+r-i,w-2*i,1)
        lg.rectangle('fill',x+i,y+h-r+i-1,w-2*i,1)
    end
end
function P.oval(x,y,w,h,c)
    w,h=round(w),round(h)
    color(c)
    x,y=round(x),round(y)
    for i=-h,h do
        local r=floor(w*math.sqrt(1-(i/(h+.35))^2)+.45)
        lg.rectangle('fill',x-r,y+i,2*r+1,1)
    end
end
function P.line(x,y,u,v,s,c)
    color(c)
    local n=math.max(1,math.ceil(math.max(abs(u-x),abs(v-y))))
    for j=0,n do
        lg.rectangle('fill',round(x+(u-x)*j/n),round(y+(v-y)*j/n),s,s)
    end
end
function P.blit(canvas,x,y)
    lg.setColor(1,1,1)
    lg.draw(canvas,round(x),round(y))
end
function P.bake(canvas,draw)
    canvas:renderTo(function()
        lg.clear(0,0,0,0)
        draw()
    end)
end

-- Original five-row block lettering, doubled on the large buttons.
local letters={
    A={14,17,31,17,17},B={30,17,30,17,30},C={15,16,16,16,15},
    D={30,17,17,17,30},E={31,16,30,16,31},F={31,16,30,16,16},
    G={15,16,19,17,15},H={17,17,31,17,17},I={14,4,4,4,14},
    J={7,2,2,18,12},K={17,18,28,18,17},L={16,16,16,16,31},
    M={17,27,21,17,17},N={17,25,21,19,17},O={14,17,17,17,14},
    P={30,17,30,16,16},Q={14,17,17,18,13},R={30,17,30,18,17},
    S={15,16,14,1,30},T={31,4,4,4,4},U={17,17,17,17,14},
    V={17,17,17,10,4},W={17,17,21,27,17},X={17,10,4,10,17},
    Y={17,10,4,4,4},Z={31,2,4,8,31},
    ['0']={14,19,21,25,14},['1']={4,12,4,4,14},['2']={30,1,14,16,31},
    ['3']={30,1,14,1,30},['4']={18,18,31,2,2},['5']={31,16,30,1,30},
    ['6']={14,16,30,17,14},['7']={31,1,2,4,4},['8']={14,17,14,17,14},
    ['9']={14,17,15,1,14},['!']={4,4,4,0,4},['?']={14,17,6,0,4},
    ['/']={1,2,4,8,16},['+']={0,4,14,4,0},['-']={0,0,14,0,0}
}
function P.text(str,x,y,c,s)
    str,s=tostring(str),s or 1
    x=round(x-(#str*6-1)*s/2)
    y=round(y-5*s/2)
    color(c)
    for i=1,#str do
        local glyph=letters[str:sub(i,i)]
        if glyph then
            for row,mask in ipairs(glyph) do
                for col=0,4 do
                    if bit.band(mask,bit.rshift(16,col))~=0 then
                        lg.rectangle('fill',x+col*s,y+(row-1)*s,s,s)
                    end
                end
            end
        end
        x=x+6*s
    end
end
function P.ring(x,y,r,c,step)
    local n=math.ceil(r*6.4)
    color(c)
    for i=1,n,step or 1 do
        local a=2*math.pi*i/n
        lg.rectangle('fill',round(x+r*math.cos(a)),round(y+r*math.sin(a)),1,1)
    end
end
return P
