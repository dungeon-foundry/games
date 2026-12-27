-- Six long views through the same valley. Distant temples, then water,
-- then the near walls. All painting happens once at load.
local I=require "ink"
local rect,oval,line,poly,mix=I.rect,I.oval,I.line,I.poly,I.mix
local floor,sin,cos=math.floor,math.sin,math.cos
local palettes={
    {0x111638,0x12839a,0x67f7df,0x174565,0x172b50,0x100f2e},
    {0x242050,0x486ab2,0xa9d9fb,0x33396d,0x24264c,0x171632},
    {0x104172,0x28bbc0,0xadffdf,0x196591,0x12435e,0x112341},
    {0x103953,0x55b995,0xeaf797,0x217577,0x13435a,0x10233c},
    {0x6066ae,0xf5a08c,0xffe6a4,0x916292,0x443f78,0x231e50},
    {0x59acd1,0xffcf84,0xfff6bd,0xb47c8c,0x64477b,0x34244c},
}
local function temple(x,y,r,c,light)
    rect(x-r,y,r*2,220,c)
    for k=0,3 do
        local w=r+4-k*3
        rect(x-w,y-k*5-3,w*2,4,c)
        rect(x-w+2,y-k*5,w*2-4,2,c)
    end
    poly({x-r+6,y-16,x,y-36,x+r-6,y-16},c)
    rect(x-1,y-45,2,20,c)
    for u=x-r+4,x+r-4,6 do rect(u,y+4,2,7,light) end
end

local function vine(x,y,h,c,light)
    for i=0,h do
        local u=x+floor(2*sin(i*.15+x))
        rect(u,y+i,1,1,c)
        if i%7==3 then
            local d=i%2==0 and 1 or -1
            line(u,y+i,u+d*3,y+i-3,c,2)
            rect(u+d*3,y+i-3,2,2,light)
        end
    end
end

local function falls(x,y,w,bottom,p)
    for i=0,w-1 do
        local c=mix(p[2],p[3],.22+.2*sin(i*.64))
        rect(x+i,y,1,bottom-y,c)
        rect(x+i,y,1,3+(i*i*3)%23,p[3])
        rect(x+i,y+30+i*39%(bottom-y-36),1,6,p[3])
    end
    for i=-4,w+4,4 do oval(x+i,bottom,6,3+i*i%5,p[3]) end
end

local function vista(n,p)
    local cx=({184,114,186,141,208,160})[n]
    local horizon=({182,207,197,225,222,215})[n]
    for y=0,271 do
        local tint=math.min(1,y/horizon)
        rect(0,y,320,1,mix(p[1],p[2],tint))
    end
    -- Faceted bands of light. The opening broadens as the climb rises.
    for r=15,1,-1 do
        local ry=6*r
        oval(cx,horizon-ry,7*r+n*4,ry,mix(p[2],p[3],(16-r)/22))
    end
    for y=0,135 do
        local c=mix(p[1],p[2],math.min(1,y/140+.23))
        for _,u in ipairs{0,14,49,53} do rect(cx+53+u-y*.57,y,u==0 and 10 or 3,1,c) end
    end
    if n>=5 then
        for r=42,24,-3 do oval(cx,65,r,r,mix(p[2],p[3],(43-r)/19)) end
        oval(cx,65,23,23,0xfff9cd)
        for i=1,16 do
            local x,y=(i*93)%320,30+i*39%110
            oval(x,y,30,2,p[3])
            oval(x-10,y-3,9,4,p[3])
            oval(x+3,y-1,12,4,p[3])
        end
    end
    for i=0,20 do
        local x=i*17
        local y=horizon-20-floor(35*math.abs(sin(i*3.47+n)))-i*13%19
        local c=mix(p[2],p[4],.46)
        poly({x-20,horizon,x-6,y+9,x,y,x+12,y+27,x+24,horizon},c)
    end
    if n==1 then
        for _,v in ipairs{{92,78},{245,119}} do
            local x,y=v[1],v[2]
            rect(x-14,y,28,110,p[4])
            rect(x-17,y-5,34,8,p[5])
            oval(x,y-6,13,5,p[5])
            vine(x-12,y,36,p[5],p[4])
        end
    end
    if n==2 or n==3 then
        for x=-20,320,58 do
            for i=-29,29 do
                local h=math.sqrt(math.max(0,25*25-i*i))
                rect(x+i,95,1,39-h,p[4])
            end
            rect(x-33,94,8,121,p[4])
            rect(x-35,123,12,4,p[4])
        end
        rect(0,92,320,2,p[4])
    end
    local roof=({149,119,78,112,148,104})[n]
    temple(cx,roof,18,p[4],p[3])
    for _,d in ipairs{-1,1} do
        temple(cx+d*30,roof+29,11,p[4],p[2])
        for i=1,9 do
            local x=cx+d*(45+i*16)
            local y=horizon-28-i*11-(i*i+n*9)%33
            rect(x,y,19,220,p[4])
            rect(x-3,y-4,24,5,p[4])
            if n==4 then oval(x,y-5,17,14,p[4]) end
        end
    end
    if n==1 then falls(86,78,14,horizon,p) falls(242,119,7,horizon,p)
    elseif n==3 then
        falls(76,92,27,horizon,p) falls(240,92,34,horizon,p) falls(141,92,9,horizon,p)
    elseif n==4 then falls(69,111,12,horizon,p) end
    -- Reflections break into horizontal dashes.
    for y=horizon,271 do
        rect(0,y,320,1,mix(p[4],p[1],(y-horizon)/95))
        local spread=13+(y-horizon)*.8
        rect(cx+spread*sin(y*13)-14,y,4+y*7%29,1,y%3==0 and p[3] or p[2])
        for j=1,7 do rect((y*39+j*57+y*j)%320,y,2+y*j%12,1,p[2]) end
    end
    for _,d in ipairs{-1,1} do
        for i=0,6 do
            local x=d==1 and i*12 or 306-i*12
            local y=45+i*19+(i*73+n*13+d*15)%39
            rect(x,y,19,260,p[5])
            rect(x-3,y,24,4,p[4])
            for j=1,6 do rect(x+2,y+j*13,14,2,p[6]) end
            if n==4 or n==5 then
                for j=0,6 do oval(x+j*4-7,y+sin(j)*6,8,7,p[5]) end
            end
        end
    end
    if n<=4 then
        for x=0,320,4 do
            local h=math.max(0,math.abs(x-160)*.76-34+14*sin(x*.047+n))
            if h>0 then
                rect(x,0,4,h,p[5])
                if x%16==0 then vine(x,h-2,14+x*7%43,p[5],p[4]) end
            end
        end
    end
    -- Different frames for each opening: wet rock, cut masonry, roots
    -- and finally the last pair of columns open to the sky.
    for _,side in ipairs{-1,1} do
        local x=side==1 and 319 or 0
        if n==2 or n==6 then
            local w=n==2 and 42 or 24
            local u=side==1 and 320-w or 0
            rect(u,0,w,272,p[6])
            for k=4,w-2,7 do rect(u+k,0,3,272,p[5]) end
            for y=15,270,90 do
                for j=-2,2 do
                    local d=7-math.abs(j)*2
                    rect(u-d,y+j*4,w+2*d,4,j%2==0 and p[5] or p[6])
                end
                local v=u+w/2
                poly({v-7,y,v,y-10,v+7,y,v,y+10},p[4])
                oval(v,y,3,4,p[3])
                if n==6 then
                    local flag=u-side*15
                    rect(flag,y+2,15,37,0xaa4054)
                    poly({flag,y+39,flag+14,y+39,flag+7,y+50},0xaa4054)
                    rect(flag,y+33,15,3,p[2])
                    oval(flag+7,y+20,5,5,p[2])
                    oval(flag+7,y+20,3,3,0xaa4054)
                end
            end
        elseif n>=4 then
            for i=0,17 do
                local y=15*i
                local u=x-side*(15+10*sin(i*.58+n))
                line(x,y+21,u,y,0x362441,7)
                for k=0,9 do
                    local v=u-side*(k*13%32)
                    local h=y+floor(sin(k*13+i*5)*9)
                    oval(v,h,9,6,p[6])
                    oval(v,h-3,8,4,p[5])
                    oval(v,h-4,5,2,p[4])
                    if k==1 then
                        vine(v,h,30+i*11%41,p[5],p[4])
                        oval(v,h+8,4,3,0xc44872)
                        oval(v-1,h+6,3,2,0xff9291)
                        rect(v,h+5,2,2,p[3])
                    end
                end
            end
        else
            for j=1,38 do
                local u=x-side*(j*31%35)
                local y=j*43%275
                oval(u,y,7+j%10,18,p[6])
                if j%3==0 then
                    for k=0,2 do
                        local v=u-side*(7+k*4)
                        local h=y-14+k*k*2
                        line(u,y,v,h,p[4],2)
                        oval(v,h,6-k,3,p[2])
                        oval(v-side,h-1,4-k,2,p[3])
                    end
                end
            end
        end
    end
end

local function planter(x,y)
    for i=0,2 do
        line(x-23+i*23,y-53,x-23+i*23,y,0x163647,1)
    end
    oval(x,y+5,25,11,0x182b45)
    rect(x-26,y,53,4,0xb06054)
    rect(x-25,y,51,2,0xffb762)
    for j=-3,3 do
        local u=x+j*7
        local h=y-10-6*sin(j*4)
        vine(u,y+4,20+j*j*4,0x1b524c,0x58ab65)
        line(u,y,u+j,h,0x24755b,2)
        oval(u,h+3,6,3,0x38a269)
        oval(u,h,4,4,0xe85277)
        oval(u+1,h-2,3,2,0xff9691)
        rect(u,h-1,2,2,0xffee8d)
    end
end

-- Mid-distance relics slide past the distant city at a different speed.
local function relic(n,p)
    local dark,edge,lit=p[5],p[4],p[3]
    if n==4 then
        rect(0,0,100,6,dark)
        planter(27,53)
        planter(74,38)
    elseif n==1 then
        -- A stone mouse guardian with a sun on its brow.
        for _,x in ipairs{22,78} do
            oval(x,26,20,20,dark) oval(x,25,16,16,edge) oval(x,26,11,11,dark)
            rect(x-7,37,14,74,dark)
            vine(x-9,38,64,dark,edge)
        end
        I.round(16,19,68,85,22,dark)
        I.round(22,22,56,62,18,edge)
        for _,x in ipairs{33,67} do
            oval(x,58,9,10,dark) rect(x-5,56,11,3,lit)
            rect(x-2,67,4,24,dark)
        end
        poly({39,68,61,68,50,78},dark)
        rect(47,77,6,16,dark)
        oval(50,34,11,11,dark) oval(50,34,7,7,lit) oval(50,34,4,4,edge)
        for j=0,3 do rect(9+j*3,98+j*6,82-j*6,5,dark) end
    elseif n==2 or n==6 then
        -- A bell in the gatehouse.
        for _,x in ipairs{11,76} do
            rect(x,24,14,93,dark) rect(x+2,29,2,82,edge)
            rect(x-3,109,20,10,dark)
        end
        rect(9,115,82,6,dark)
        for i=0,4 do rect(4+i*6,26-i*5,92-i*12,4,dark) end
        rect(48,24,4,30,dark)
        oval(50,56,14,14,edge) rect(36,56,29,16,edge)
        rect(32,70,37,5,dark) oval(50,76,4,4,lit)
        rect(39,53,3,13,lit)
        vine(12,28,66,dark,edge)
    else
        -- The water wheel becomes a flowering trellis.
        for r=44,36,-1 do
            for j=1,180 do
                local a=j*math.pi/90
                rect(49+r*cos(a),59+r*sin(a),2,2,r==43 and edge or dark)
            end
        end
        for j=1,12 do
            local a=j*math.pi/6
            local x,y=48+40*cos(a),58+40*sin(a)
            line(48,58,x,y,dark,4)
            oval(x,y,6,6,edge) oval(x,y,3,3,lit)
            if n==5 then
                for k=1,5 do oval(x+5*cos(k*1.257),y+5*sin(k*1.257),3,3,0xff8484) end
            end
        end
        oval(50,60,14,14,dark) oval(50,60,7,7,edge)
        for x=10,100,23 do vine(x,80,40,dark,edge) end
    end
end

-- Snowfields and basalt spires, also painted in miniature on the map.
local function ridge(level,w,h)
    local frost=level==2
    local sky=frost and 0x182955 or 0x331638
    local glow=frost and 0x7cdbef or 0xff7946
    local rim=frost and 0xb9faff or 0xffda73
    local rock=frost and 0x314d88 or 0x692341
    local dark=frost and 0x142344 or 0x28162f
    for y=0,h-1 do rect(0,y,w,1,mix(sky,glow,math.min(1,y/h*1.5))) end
    for i=1,w do rect(i*73%w,i*i*7%floor(h*.56),1,1,rim) end
    local x,y=floor(w*.68),floor(h*.27)
    for r=16,8,-2 do
        local size=floor(w*r/100)
        oval(x,y,size,size,r==8 and rim or mix(glow,rim,(16-r)/10))
    end
    for i=-1,6 do
        local u=floor(i*w/5)
        local v=floor(h*(.5+.09*sin(i*8)))
        poly({u-w*.2,h,u,v,u+w*.26,h},mix(rock,glow,.42))
    end
    for i=0,3 do
        local u=floor(w*(i*.32+.04))
        local v=floor(h*(i==1 and .18 or i==2 and .5 or .31))
        local r=floor(w*.27)
        if frost then
            poly({u-r,h,u,v,u+r,h},rock)
            poly({u,v,u+r,h,u+r*.31,h,u-2,v+r*.47},mix(rock,glow,.5))
            poly({u-r*.35,v+r*.95,u,v,u+r*.34,v+r*.95,u+r*.1,v+r*.55,u,v+r*.8,u-2,v+r*.49},rim)
        else
            poly({u-r,h,u-r*.34,v+r*.74,u-r*.18,v,u+r*.2,v,u+r*.38,v+r,u+r,h},rock)
            rect(u-r*.18,v,r*.38,2,rim)
            for k=1,3 do
                local a=floor(u+(k-2)*r*.13)
                line(a,v,a+k,v+r*.8,glow,2)
                line(a+k,v+r*.8,a-k*2,h,glow)
            end
        end
    end
    for i=0,w,4 do
        local d=math.abs(i-w/2)/w
        local v=floor(h*(.95-d*d*1.7+.04*sin(i*.063)+.022*sin(i*.154)))
        rect(i,v,4,h,dark)
        if frost then
            local crown=floor(h*(.045+.055*math.abs(sin(i*.37))))
            poly({i-5,v+4,i,v-crown,i+5,v+4},dark)
        else
            rect(i,v-2,4,2,glow)
            if i%12==0 then rect(i,v+3,1,7,rock) end
        end
    end
end

return function()
    for i=2,3 do
        I.sprite("ridge"..i,(i-2)*320,1024,320,256)
        ridge(i,320,256)
        I.sprite("map"..i,640+(i-2)*90,1024,90,74)
        ridge(i,90,74)
    end
    -- Side ledges narrow back into the valley walls below the treeline.
    I.sprite("edge2",960,580,64,166)
    for _,tree in ipairs{{8,6},{29,0},{49,14}} do
        local x,y=tree[1],tree[2]
        rect(x-2,y+12,5,50-y,0x112341)
        for k=1,5 do
            local r=3*k
            local v=y+k*8
            poly({x-r,v+8,x,v-7,x+r,v+8},0x203564)
            line(x-r,v+5,x,v-7,0x84b9dd,2)
            line(x,v-7,x+r,v+6,0x4c79ab)
        end
    end
    poly({0,44,18,53,32,49,64,64,55,72,48,73,42,99,35,94,29,117,
          22,120,18,146,0,166},0x142344)
    poly({64,64,55,72,48,73,42,99,41,77,24,64,44,70},0x203564)
    poly({0,44,18,53,32,49,64,64,46,61,41,64,29,55,18,58,0,49},0x5480ae)
    line(0,44,18,53,0x84b9dd,2)
    line(18,53,32,49,0x84b9dd,2)
    line(32,49,63,64,0x84b9dd,2)
    I.sprite("edge3",940,1024,64,166)
    poly({0,16,64,39,64,63,54,79,45,95,34,112,23,138,0,166},0x28162f)
    for i=0,5 do
        local x,y=i*11,i*i*7%27
        local bottom=138-i*15
        rect(x,y,11,bottom-y,0x321732)
        rect(x,y,3,bottom-y-8,0x68203b)
        line(x,y,x+9,y+3,0xff7846,2)
        rect(x+7,y+3,2,i*11%31,0xb53539)
    end
    -- A school of golden fish, then the fish lanterns of the old city.
    I.sprite("koi",780,824,113,80)
    for _,v in ipairs{{22,30,4},{67,49,2},{48,63,1}} do
        local x,y,r=v[1],v[2],v[3]
        local fin,body,light=0xa04758,0xff9459,0xffef99
        poly({x+r*6,y,x+r*11,y-r*4,x+r*10,y,x+r*12,y+r*2},fin)
        poly({x+r,y,x+r*5,y-r*5,x+r*7,y},fin)
        oval(x+r*3,y,r*5,r*2,body)
        oval(x+r,y,r*3,r*2,light)
        oval(x+r*3,y+r,r*2,r,body)
        oval(x-r,y-1,r,r,0x213052)
        rect(x-r,y-r,r,r,light)
        line(x-r*2,y+2,x-r*3,y+r*2,light)
        line(x-r*3,y+r*2,x-r*4,y+r,light)
        for k=4,6 do rect(x+r*k,y-r,2,r,light) end
    end
    I.sprite("lanterns",895,824,120,112)
    for _,v in ipairs{{20,36},{58,70},{98,28}} do
        local x,y=v[1],v[2]
        rect(x,0,2,y,0x383353)
        rect(x,y+21,2,20,0xffab5a)
        rect(x-2,y+32,6,9,0xcc4c57)
        oval(x,y+10,13,16,0xbe475b)
        oval(x,y+10,9,15,0xff8052)
        oval(x,y+10,6,14,0xffce73)
        rect(x-8,y-6,17,4,0x743c4c)
        rect(x-7,y+24,15,3,0x743c4c)
        I.star(x,y+7,0xfff6b6)
    end
    I.sprite("trailing",456,948,40,44)
    for i=0,4 do vine(3+i*8,0,11+i*i*7%26,0x145962,0x49b584) end
    for i,p in ipairs(palettes) do
        I.sprite("view"..i,(i-1)%2*320,floor((i-1)/2)*272,320,272)
        vista(i,p)
        I.sprite("relic"..i,(i-1)*104,816,100,126)
        relic(i,p)
    end
end
