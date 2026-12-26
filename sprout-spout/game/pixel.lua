-- Integer drawing on a 320 x 240 canvas. Shapes are baked with nearest sampling.
local lg = love.graphics
local floor, abs = math.floor, math.abs
local P = {ink=0x20304a, paper=0xfff8d7, gold=0xffd64b}
local function round(x) return floor(x+.5) end
function P.color(c,a)
    lg.setColor(bit.rshift(c,16)/255,bit.band(bit.rshift(c,8),255)/255,bit.band(c,255)/255,a or 1)
end
function P.rect(x,y,w,h,c)
    P.color(c)
    lg.rectangle('fill',round(x),round(y),w,h)
end
function P.box(x,y,w,h,r,c)
    P.color(c)
    x,y=round(x),round(y)
    lg.rectangle('fill',x,y+r,w,h-2*r)
    for i=1,r do
        lg.rectangle('fill',x+i,y+r-i,w-2*i,1)
        lg.rectangle('fill',x+i,y+h-r+i-1,w-2*i,1)
    end
end
function P.oval(x,y,w,h,c)
    w,h=round(w),round(h)
    P.color(c)
    x,y=round(x),round(y)
    for i=-h,h do
        local r=floor(w*math.sqrt(1-(i/(h+.35))^2)+.45)
        lg.rectangle('fill',x-r,y+i,2*r+1,1)
    end
end
function P.line(x,y,u,v,s,c)
    P.color(c)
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
    P.color(c)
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

function P.spark(x,y,c)
    P.rect(x-2,y,5,1,c)
    P.rect(x,y-2,1,5,c)
end

local star={
    '      ###      ',
    '     #+++#     ',
    '     #+oO#     ',
    '    #++oOO#    ',
    '####++ooOOO####',
    '#++++ooooOOOOO#',
    ' #+ooooooooOO# ',
    '  #oo#ooo#oO#  ',
    '   #o#ooo#O#   ',
    '   #ooooooO#   ',
    '  #ooooOOOOO#  ',
    '  #ooOO#OOOO#  ',
    '  #oO## ##OO#  ',
    '  ###     ###  '
}
local lit={['#']=0x713538,['+']=0xfffab2,o=0xffdb2d,O=0xff971e}
local dim={['#']=0x131f35,['+']=0x758594,o=0x5d6b83,O=0x4c5875}
function P.star(x,y,on)
    local colors=on and lit or dim
    for j,row in ipairs(star) do
        for i=1,#row do
            local c=colors[row:sub(i,i)]
            if c then P.rect(x+i-8,y+j-8,1,1,c) end
        end
    end
end

function P.drop(x,y)
    P.oval(x,y+1,5,5,P.ink)
    P.line(x,y-7,x-4,y,1,P.ink)
    P.line(x,y-7,x+4,y,1,P.ink)
    for i=0,5 do
        local r=floor(i*.6)
        P.rect(x-r,y-6+i,r*2+1,1,0x72ffff)
    end
    P.oval(x,y+1,4,4,0x2995f6)
    P.oval(x,y,3,3,0x47e9ff)
    P.rect(x-2,y-2,2,3,0xffffff)
    P.rect(x+1,y+3,2,1,0x90ffff)
end
return P
