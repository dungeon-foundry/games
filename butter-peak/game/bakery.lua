-- Distant view, from the last stars over the roofs to the embers below.
local I = require "ink"
local rect,oval,round,line,poly = I.rect,I.oval,I.round,I.line,I.poly
local floor,sin = math.floor,math.sin
local night, timber = 0x17152c,0x23182e

local function sky()
    local bands={{0,0x191937},{56,0x323062},{115,0x70416c},{153,0xb55a70},{200,0x5b365c}}
    for j=2,#bands do
        local a,b=bands[j-1],bands[j]
        for y=a[1],b[1] do
            rect(0,y,320,1,I.mix(a[2],b[2],(y-a[1])/(b[1]-a[1])))
        end
    end
    for i=1,83 do
        local x,y=(i*67+i*i*3)%320,(i*51+floor(i*i/4))%111
        rect(x,y,1,1,i%3==0 and 0xffc7aa or 0x9587bf)
    end
    for _,p in ipairs{{41,32},{186,17},{232,68},{304,48},{145,52},{75,77}} do
        I.star(p[1],p[2],0xe9a39f)
    end
    -- A crescent, low clouds, and three receding ridges.
    for i=4,1,-1 do
        oval(266,47,19+4*i,19+4*i,I.mix(0x373364,0x875575,(5-i)*.15))
    end
    oval(266,47,18,18,0xffcb97)
    oval(265,45,17,17,0xffdfaa)
    oval(259,40,15,16,0x624977)
    local function clouds(x,y,c)
        oval(x,y,31,4,c)
        oval(x-19,y-2,12,4,c)
        oval(x-3,y-6,13,7,c)
        oval(x+14,y-3,10,5,c)
        rect(x-48,y,97,2,c)
        rect(x+23,y+5,16,1,c)
    end
    clouds(12,86,0x7d4a76)
    clouds(286,75,0x75507d)
    clouds(207,106,0x94547c)
    clouds(78,124,0xae5a76)
    for i=0,2 do
        local c=({0x674069,0x453260,0x30264b})[i+1]
        local shade=({0x553868,0x3c2e56,0x2a2245})[i+1]
        for j=-1,6 do
            local x=69*j+(i*29+4)%63
            local y=91+29*i+floor(sin(34*j+6*i)*19)
            poly({x-94,y+107,x-25,y+27,x-15,y+22,x,y,x+39,y+44,x+48,y+47,x+100,y+107},c)
            poly({x,y,x+39,y+44,x+48,y+47,x+100,y+107,x+31,y+90,x+8,y+46},shade)
            if i==0 then
                poly({x-21,y+25,x-15,y+22,x,y,x+20,y+23,x+6,y+16,x+4,y+21,x-4,y+13,x-8,y+19,x-10,y+17},0xbb7282)
            end
        end
    end
    rect(0,217,320,156,0x2a2344)
    for j=1,43 do
        local x,y=(j*31)%328,166+(j*17)%47
        rect(x-1,y,2,70,0x241e3d)
        for k=1,4 do poly({x,y+5*k-9,x-3-k,y+8*k,x+3+k,y+8*k},0x241e3d) end
    end
end

local function house(x,y,w,h,panes)
    local a,b=x+floor(w/2),y-h
    rect(x,y,w,342-y,0x1e1b34)
    rect(x+6,y-19,9,23,0x27203a)
    rect(x+5,y-21,12,4,0x382746)
    poly({x-4,y,a,b,x+w+4,y},0x28203d)
    line(x-4,y,a,b,0x57405b,2)
    line(a,b,x+w+3,y,0x3f3152,2)
    line(x-2,y+2,a,b+4,0x1e1932)
    rect(x,y,w,3,0x17162e)
    for k=1,panes do
        local u=x+floor(k*w/(panes+1))-3
        round(u-2,y+8,10,16,4,0x12142a)
        round(u,y+10,6,12,2,k%2==1 and 0xb66056 or 0x54314a)
        rect(u+2,y+10,1,12,0x35203b)
        rect(u,y+15,6,1,0x35203b)
    end
    round(a-3,y-12,7,9,3,0x49314a)
    rect(a-1,y-10,3,6,0xc6785a)
end

local function lamp(x,y)
    line(x,y-48,x,y,0x161426,2)
    for i=4,1,-1 do
        oval(x,y+7,7+i*4,7+i*4,I.mix(0x2b1d32,0xc9583c,(5-i)*.085))
    end
    round(x-8,y-1,17,19,6,0x1c1528)
    oval(x,y+8,6,8,0xb95843)
    oval(x,y+8,4,6,0xffac59)
    oval(x,y+9,2,4,0xffdb87)
    rect(x-7,y+16,15,2,0x352034)
    rect(x-3,y+18,7,2,0x784141)
    rect(x-3,y-6,7,7,0x3c2333)
    poly({x-11,y+2,x-4,y-4,x+4,y-4,x+11,y+2},0x744039)
    rect(x-11,y+2,23,2,0x9f4d36)
    rect(x-7,y+2,8,1,0xd47141)
end

local function shelf(y)
    rect(0,y,320,20,0x191629)
    rect(0,y+1,320,6,0x492739)
    rect(0,y+1,320,2,0x6a3440)
    rect(0,y+9,320,3,0x392136)
    for x=4,320,49 do
        rect(x,y+4,13,1,0x342137)
        rect(x+23,y+5,21,1,0x382034)
    end
end

local function jar(x,y,w,h,c)
    local a=x-floor(w/2)
    round(a-2,y-h+5,w+4,h-4,6,night)
    round(a,y-h+5,w,h-6,5,c)
    rect(a+2,y-h+9,2,h-15,I.mix(c,0xd38762,.26))
    rect(a+w-4,y-h+9,3,h-14,I.mix(c,night,.52))
    round(a+4,y-h+13,w-8,h-21,3,0x966053)
    oval(x,y-floor(h/2)+3,3,3,0x583046)
    rect(a+2,y-h+2,w-4,5,0x21172c)
    round(a+1,y-h,w-2,5,2,0x69403f)
    rect(a+3,y-h,w-6,1,0xb76a4a)
end

local function wheat(x,y,flip)
    for j=-2,2 do
        local a,b=x+flip*(j*7+4),y-42+math.abs(j)*5
        line(x,y,a,b,0x875042)
        for k=0,4 do
            local sx=a+floor((x-a)*k*.075)
            line(sx,b+3*k,sx-3,b+3*k-4,0xa55c43,2)
            line(sx+1,b+3*k,sx+3,b+3*k-4,0x75403b,2)
        end
        line(a,b,a,b-5,0x9c533e)
    end
    poly({x-12,y-18,x+12,y-18,x+8,y,x-9,y},0x533146)
    rect(x-13,y-19,27,4,0x88473f)
    rect(x-8,y-14,3,11,0x6a3945)
end

local function kettle(x,y)
    oval(x+21,y-20,13,13,0x5c3749)
    oval(x+21,y-20,10,10,0x21192e)
    poly({x-39,y-31,x-33,y-32,x-14,y-20,x-15,y-4,x-26,y-11},0x583042)
    line(x-40,y-32,x-33,y-33,0x925044,2)
    oval(x,y-16,24,17,0x4b2b40)
    oval(x-4,y-18,19,13,0x713a42)
    oval(x-12,y-20,6,8,0x874344)
    oval(x-13,y-23,2,4,0xad5947)
    rect(x-15,y-33,31,5,0x372037)
    oval(x,y-34,16,4,0x733940)
    oval(x,y-35,12,2,0x995244)
    oval(x,y-39,4,4,0x4d2d3e)
    rect(x-15,y-3,30,3,0x382138)
end

local function oven(x,y)
    -- Firebrick arch with hand-cut voussoirs and an ember bed.
    for _,s in ipairs{{69,0x191529},{65,0x452236},{62,0x703444},{58,0x59293b},{48,0x311a30},{44,0x161428}} do
        local r,c=s[1],s[2]
        oval(x,y,r,r,c)
        rect(x-r,y,2*r+1,54,c)
    end
    for j=0,12 do
        local a=j*math.pi/12
        local u,v=math.cos(a),math.sin(a)
        line(x+u*48,y-v*48,x+u*65,y-v*65,0x321d31,2)
        line(x+u*50+2,y-v*50,x+u*60+2,y-v*60,0x834040)
    end
    poly({x-8,y-67,x+8,y-67,x+6,y-46,x-5,y-46},0x803c41)
    rect(x-6,y-65,13,2,0xac5442)
    for j=0,3 do
        rect(x-63,y+15*j,15,2,0x341e32)
        rect(x+49,y+15*j,16,2,0x341e32)
    end
    for i=1,5 do
        local r=46-i*4
        oval(x,y+22,r,r,I.mix(0x1a1529,0x96383a,i/6))
    end
    for j=-3,3 do
        local u=x+8*j
        local h=12+floor((1+sin(j*3.7))*6)
        poly({u-9,y+33,u-6,y+31-h,u,y+22-h,u+1,y+18-h,u+4,y+28-h,u+7,y+33},0xb44635)
        poly({u-4,y+32,u+3,y+26-h*.62,u+4,y+33},0xe67639)
    end
    for j=1,5 do
        round(x-47+j*13,y+29+j%2*4,27,9,4,0x341c2d)
        rect(x-44+j*13,y+30+j%2*4,19,1,0x8c3730)
    end
    rect(x-73,y+41,147,7,0x422337)
    rect(x-71,y+41,143,2,0x9d4941)
end

local function sign(x,y)
    -- A carved promise of what's upstairs, hung above the oven.
    for _,u in ipairs{x-14,x+14} do
        line(u,y-32,u,y,0x191629,2)
        rect(u,y-27,1,16,0x664038)
    end
    round(x-24,y-12,49,26,8,night)
    round(x-23,y-11,47,23,7,0x80403d)
    round(x-22,y-10,45,21,6,0x422437)
    round(x-15,y-6,17,13,4,0xb36a43)
    for i=0,3 do
        for j=0,2 do rect(x-13+i*4,y-4+j*4,2,2,0x653241) end
    end
    rect(x-10,y-7,7,3,0xe29b54)
    rect(x+10,y-4,3,11,0xf5b367)
    line(x+5,y,x+11,y-6,0xf5b367,2)
    line(x+11,y-6,x+17,y,0xf5b367,2)
end

return function()
    sky()
    for _,p in ipairs{{-8,207,52,31,2},{40,230,51,31,3},{85,199,62,47,2},
        {139,223,56,40,2},{191,245,65,41,3},{249,218,50,45,2},{288,194,41,21,2}} do
        house(unpack(p))
    end
    rect(0,294,320,426,timber)
    for y=300,720,16 do
        for x=-30+floor(y/16)%2*19,320,38 do
            round(x,y,36,14,2,(x+y)%5==0 and 0x341e34 or 0x2c1c32)
            rect(x+3,y,27,1,0x392135)
        end
    end
    for side=0,1 do
        local x=side*320
        local dx=1-2*side
        for j=0,2 do
            local c=({0x171426,0x41273b,0x2f1e32})[j+1]
            line(x,194+7*j,x+142*dx,296+7*j,c,9)
        end
        local u=side==0 and 12 or 292
        rect(u,245,16,370,0x161529)
        rect(u+3,245,10,370,0x392437)
        rect(u+5,245,2,370,0x52293b)
    end
    lamp(48,263)
    lamp(269,280)
    shelf(300)
    jar(57,385,29,39,0x493451)
    jar(92,385,26,34,0x713145)
    wheat(146,385,1)
    kettle(233,385)
    jar(289,385,23,32,0x3a364c)
    shelf(385)
    kettle(56,474)
    jar(128,474,30,51,0x653141)
    jar(163,474,27,37,0x453650)
    jar(191,474,21,31,0x663042)
    wheat(254,474,-1)
    shelf(474)
    sign(163,527)
    for _,x in ipairs{24,291} do
        line(x,489,x,551,0x18152c,2)
        lamp(x,550)
    end
    wheat(36,679,-1)
    jar(74,679,27,33,0x713144)
    kettle(274,679)
    oven(169,635)
    shelf(679)
end
