local I=require "ink"
local G=love.graphics
local rect,box,oval,line,stamp,star=I.rect,I.box,I.oval,I.line,I.stamp,I.star
local dark,white,gold=I.ink,I.white,I.gold
local A={}

-- Paint once into an atlas. Each sprite has a 24 pixel working area and
-- another four pixels on each side for hats, claws and big bosses.
local atlas,quads,count=nil,{},0
local function paint(name,fn,...)
    assert(count<255,"sprite atlas full")
    local x,y=count%16*32,math.floor(count/16)*32
    G.push()
    G.setScissor(x,y,32,32)
    G.translate(x+4,y+4)
    fn(...)
    G.pop()
    G.setScissor()
    quads[name]=G.newQuad(x,y,32,32,512,512)
    count=count+1
end
-- Reuse just the upper rim when a duck passes behind solid cover.
local function obstacle(name,fn,...)
    paint(name,fn,...)
    local x,y=quads[name]:getViewport()
    quads["rim"..name]=G.newQuad(x,y,32,12,512,512)
end
function A.draw(name,x,y,flip,size,tint)
    size=size or 1
    if tint then I.color(tint) else G.setColor(1,1,1) end
    G.draw(atlas,quads[name],math.floor(x+.5),math.floor(y+.5),0,flip and -size or size,size,16,16)
end

-- Physical face cluster, with the requested button raised above the others.
-- Letters are the labels printed on the RG40XX H. SDL names live in input.lua.
local cluster={egg={5,0,gold,"A"},kick={0,5,"ff8582","B"},
               quack={0,-5,I.blue,"X"},remote={-5,0,I.mint,"Y"}}
function A.button(action,x,y)
    A.draw("button"..action,x,y)
    if webLetter then
        local p=cluster[action]
        I.text(webFace(p[4]),x+p[1]*.8-2,y+p[2]*.6-3,dark)
    end
end
local function button(action)
    local p=cluster[action]
    local x,y=12-p[1]/5,12-2*p[2]/5
    for k,other in pairs(cluster) do
        if k~=action then rect(x+other[1]-1,y+other[2]-1,3,3,"8587aa") end
    end
    local u,v=x+p[1],y+p[2]
    box(u-5,v-5,11,11,dark) box(u-4,v-4,9,9,p[3])
    if not webLetter then I.text(p[4],u-2,v-3,dark) end
end

function A.arrow(x,y,c)
    rect(x-4,y-1,7,3,c)
    for j=0,3 do rect(x+1+j,y-3+j,1,7-2*j,c) end
end

function A.chevrons(x,y,w,c)
    for sign=-1,1,2 do
        for j=-3,3 do rect(x+sign*(w-math.abs(j)),y+j,2,1,c) end
    end
end

local function pool(open)
    local x,y=12,12
    oval(x,y+3,10,8,dark)
    oval(x,y+2,9,7,open and "25846c" or "504269")
    oval(x,y+1,7,5,dark)
    if open then
        oval(x,y+1,6,4,I.mint) oval(x,y+1,5,3,"0c7081")
    end
end
function A.gate(x,y,open,t)
    A.draw(open and "pool" or "closed",x,y)
    if open then
        local v=y-7+math.floor(1.5*math.sin(t/9))
        rect(x-1,v-1,3,6,white)
        for k=0,3 do rect(x-4+k,v+2+k,9-2*k,1,gold) end
    else A.draw("lock",x,y) end
end

local coats={
    {"ffdc32","ffac1d","fff68f","ed8328"},
    {"ff7789","ea4262","ffb7b0","b52c59"},
    {"5ce9e9","22acdb","c2ffff","3865bf"},
    {"ba90ff","9560e6","ffccfc","663ba5"},
}
local function duck(color,pose)
    local coat=coats[color]
    local pal={k=dark,y=coat[1],s=coat[2],l=coat[3],b=coat[4],w=white,o="ff8026",h="ffb344",p="ff8b67",i="552348"}
    -- Feet alternate in front of the tail. The bill opens for the quack.
    local left,right=pose==2 and 3 or 6,pose==3 and 16 or 13
    box(left,18,7,5,dark) rect(left+1,20,5,2,"ff8122")
    box(right,18,7,5,dark) rect(right+1,20,5,2,"ff8122")
    stamp(0,2,{
        ".........kkkkkkkk.....",
        ".......kkyyllllllyk...",
        "......kylyyyyyyyylyk..",
        ".....klyyyyyyyyyyyyk..",
        ".....klyyyyyyyyyyyyyk.",
        ".....kyyyyyykkkyyykkk.",
        ".....kyyyyyykwkyyykwk.",
        ".....ksyyyyykkkyyykkk.",
        ".....ksyyyppyyykkkkyk.",
        ".kk.kksyyyyyyykhhhhokk",
        ".kykssyyyyyyykooooookk",
        "..kyyyyyyyyyyykkkkkkyk",
        "..kyyyysyyyyyyllyyyyk.",
        "..ksyyssyyyyyyylllyyk.",
        "...kbssyyyyyyyyyyyysk.",
        "....kksssyyyyyyyysbk..",
        "......kbbssssssbbkk...",
        ".......kkkkkkkkkk.....",
    },pal)
    if pose==4 then
        rect(12,7,3,3,coat[1]) rect(18,7,2,3,coat[1])
        rect(12,9,3,1,dark) rect(18,9,3,1,dark)
    elseif pose==5 then
        box(13,11,10,5,dark) rect(14,12,8,2,"ff9021") rect(15,14,6,1,"e9414c")
        rect(16,15,4,1,"ffad25") rect(13,16,9,1,dark)
    end
    stamp(pose==2 and 3 or 4,pose==3 and 11 or 12,{
        ".kkkkk..","kyylllk.","kyyyyyyk","ksyyyyyk",".kbsssk.","..kkkk..",
    },pal)
end

local hats={
    -- A seedling, a steaming pot, a lily crown, a flan and a luminous cap.
    function()
        stamp(6,5,{ ".........kkkkk.", "........klllgtk", "kkk....klgggtk.", "kllkk..kggttk..",
            ".klggkkggkkk...", "..kktggtk......", "....kktk.......", ".....ktk......." },
            {k=dark,l="ccff61",g="6ddb42",t="168753"})
    end,
    function()
        local p={k=dark,r="ef3658",p="ff7282",h="ffc1ae",d="a52657",w=white}
        stamp(1,5,{"........kkkk........kkk",".......krrrk.......khrk",".....kkkkkkkkk....kprk.",
            "..kkkphhhhhhprkkkkprk..",".krkphhprrrrrprrrprk...","krkphprrrwrrrrprrdk....","krkprrrrwwwrrrprdk.....",
            ".kkprrrrrwrrrrrdk......","...kdddddddddddk.......","....kkkkkkkkkkk........"},p)
    end,
    function()
        oval(12,13,10,2,dark) oval(12,12,9,2,"20885c") rect(4,11,12,1,"72e658")
        for _,v in ipairs{{7,8},{16,7},{11,5},{12,9}} do
            box(v[1]-3,v[2]-2,7,6,dark) box(v[1]-2,v[2]-1,5,4,"ff7fb9")
            rect(v[1]-1,v[2]-2,2,2,white)
        end
        rect(10,9,4,3,gold)
    end,
    function()
        box(4,12,17,4,dark) rect(5,13,15,1,"c8edf9")
        box(6,6,13,8,dark) box(7,7,11,6,gold) rect(7,7,11,2,"bb4c23")
        rect(8,9,2,2,"ec7421") rect(15,8,2,2,"ec7421") rect(10,10,2,2,white)
        oval(14,5,3,3,dark) oval(14,5,2,2,"ff415f") rect(13,4,1,1,white)
    end,
    function()
        oval(12,11,11,5,dark) oval(12,10,10,4,"ba58f9") rect(4,12,16,2,"6632b7")
        oval(12,8,7,3,"df7bff") box(7,7,5,4,"fff5c3") box(15,8,4,3,I.mint)
        rect(10,14,5,1,white)
    end,
    function()
        stamp(1,5,{"..........kkk.......","........kkvvk.......","kk....kkbbbkkkkk....","kvkkkkllllbbbbbbkk..",
            ".kvbblbbbbbbbbkkbbk.","..kvbbbbbvbbbkwkkbbk",".kvbbvvvvbbbbkkkbbbk","kvkkkkwllllllllllkk.",
            "kk....kkkkkkkkkkk..."},{k=dark,v="4253bc",b="51cdf7",l="99ffff",w=white})
    end,
    function()
        stamp(4,4,{".......kkk.......","kk....kgwgk....kk","kgk..kkgggkk..kgk","kwgkkgggrgggkkgwk",
            ".kgogggrrrgggogk.",".kggogggrgggoggk.",".kogggggggggggok.","..krrrrrrrrrrrk..","..kgggwgggwgggk..","...kkkkkkkkkkk..."},
            {k=dark,w=white,o="f59328",g=gold,r=I.red})
    end,
    function()
        oval(12,9,6,6,dark) oval(12,9,5,5,I.blue) rect(9,6,2,2,white)
        oval(13,10,3,3,"89df44") rect(12,9,1,2,dark) rect(15,9,1,2,dark)
        oval(12,13,11,3,dark) oval(12,13,10,2,"837dd7")
        for x=5,19,4 do rect(x,12,2,2,I.gold) end
    end,
    function()
        box(2,7,20,9,dark) box(3,8,18,7,"e79038") rect(5,8,14,2,"ffe4a3")
        box(1,7,22,6,dark) box(2,8,20,4,"d6383f")
        for x=4,18,4 do line(x,9,x+2,10,gold) line(x+2,10,x+4,9,gold) end
    end,
    function()
        oval(10,7,4,4,dark) oval(10,7,3,3,I.blue)
        oval(15,6,3,4,dark) oval(15,6,2,3,white)
        oval(12,11,8,5,dark) oval(12,11,7,4,gold)
        rect(7,7,2,9,dark) rect(11,7,2,9,dark)
        rect(16,9,2,3,dark) rect(17,12,2,1,I.red)
    end,
}
local function eyes(x,y,angry)
    for j=0,1 do
        local u=x+j*7
        box(u,y,6,6,dark)
        rect(u+1,y+1,4,4,white) rect(u+2+j,y+2,2,3,dark)
        if angry then line(u,y+j*2,u+5,y+2-j*2,dark) end
    end
end

local function critter(kind,alt)
    local p=alt==1 and 1 or 0
    if kind=="b" then
        box(3+p,16,7,6,dark) box(14-p,16,7,6,dark)
        rect(4+p,19,4,2,"973050") rect(15-p,19,4,2,"973050")
        oval(12,12,10,8,dark) oval(12,12,9,7,"bb2552") oval(12,10,8,6,"f44861")
        rect(7,6,4,2,"ff9b94") rect(10,14,6,2,dark)
        rect(12,14,2,2,white)
        eyes(7,8,true)
    elseif kind=="c" then
        for j=0,1 do
            local x=j*19
            for y=16,20,4 do line(x+3,y,x+8-j*9,y-3,dark) rect(x+1,y,3,1,"ff9336") end
            box(x-1,6-p*3,7,9,dark) box(x,7-p*3,5,6,"f25a36")
            rect(x+1,6-p*3,2,3,dark) rect(x,10-p*3,2,2,gold)
        end
        box(4,8,17,12,dark) box(5,9,15,10,"dc3834") rect(6,10,13,6,"ff8342")
        eyes(6,5,true) rect(10,15,5,1,dark) rect(11,16,3,1,dark)
    elseif kind=="f" then
        for k=0,7 do
            local x,y=math.cos(k*.785)*9,math.sin(k*.785)*9
            box(x+10,y+10,5,5,dark) rect(x+11,y+11,3,3,I.gold)
        end
        oval(12,12,9,9,dark) oval(12,12,8,8,"6f38b9") oval(12,10,7,6,"c579ff")
        rect(7,6,4,2,"ecb1ff") eyes(7,8,false)
        oval(14,15,2+p,2+p,dark) rect(13,14,2,1,"f685aa")
    else
        for j=0,1 do
            local x=j*16+4
            oval(x,15,4,5,dark) oval(x,15,3,4,"826cf4")
            oval(x,7+p*4,5,6,dark) oval(x,7+p*4,4,5,"2ec1d2")
            rect(x-2,5+p*4,3,3,I.mint)
        end
        line(7,2,11,8,dark) line(17,2,13,8,dark)
        oval(12,13,7,7,dark) oval(12,13,6,6,"534597")
        eyes(6,9,true) rect(11,16,3,2,"fb7699")
    end
end

local function boss(w,alt)
    local main=({"78d93e","ff7989","b365fa","60d5ff","ff573c"})[w]
    local shade=({"298d58","bb3355","5829a6","2582cc","b81f4b"})[w]
    local h=alt*2
    for j=0,1 do
        local x=1+j*22
        if w==3 then
            oval(x,8+h,5,10,dark) oval(x,8+h,4,9,"ff6aae") oval(x,7+h,2,4,gold)
            oval(x,19-h,4,5,dark) oval(x,19-h,3,4,main)
        else
            box(x-3,14-h,8,9,dark) box(x-2,15-h,6,7,shade)
            rect(x,15-h,3,3,main)
        end
        box(2+13*j,20,10,5,dark) rect(4+13*j,21,6,2,shade)
    end
    oval(12,12,12,11,dark) oval(12,12,11,10,shade) oval(12,10,10,9,main)
    if w==1 then
        for _,x in ipairs{5,19} do
            oval(x,6,5,6,dark) oval(x,6,4,5,main)
            rect(x-2,4,5,5,white) rect(x,4,2,5,dark)
        end
        oval(12,16,8,4,"e1ff89") rect(6,14,13,2,dark) rect(12,15,5,3,I.red)
        box(8,-2,9,5,dark) rect(9,-1,7,3,gold) rect(11,-1,2,1,I.red)
    else
        eyes(6,8,true)
        box(8,15,9,5,dark) rect(10,17,5,1,I.red)
        if w==2 then
            box(5,1,15,6,dark) rect(6,2,13,4,white)
            for _,x in ipairs{6,12,18} do oval(x,1,4,4,dark) oval(x,1,3,3,white) end
            rect(6,2,13,3,white) rect(9,5,6,1,"ffbcc3")
            oval(8,15,5,2,white) oval(16,15,5,2,white)
        elseif w==3 then
            line(11,6,6,-2,dark) line(13,6,18,-2,dark)
            oval(6,0,2,2,I.mint) oval(18,0,2,2,I.mint)
            star(12,5,gold)
        elseif w==4 then
            for _,x in ipairs{5,16} do
                box(x,14,4,10,dark) rect(x+1,15,2,7,white)
            end
            oval(12,14,4,2,dark) rect(11,13,3,1,"99cbea")
            for x=5,17,6 do box(x,-2,4,8,dark) rect(x+1,-1,2,6,white) end
        else
            G.push() G.translate(0,-9) hats[7]() G.pop()
            oval(12,14,4,3,dark) oval(12,14,3,2,"ff9b26") rect(11,13,2,1,white)
            rect(4,13,3,2,"fbc8a7") rect(17,13,3,2,"fbc8a7")
        end
    end
end

-- Water, wave, turf, alternate turf, shadow, tuft, glint. Stone has four
-- separate values so even a monochrome screen shows an indestructible rim.
A.biomes={
    {"167095","32bfd0","8ddd74","82d572","479c65","68bd5c","c3ef79","253456","394e78","6584a5","a7c7c7"},
    {"963a54","f48073","ffcd84","ffbf79","cb7557","ed9e62","ffe8a6","411f46","72324b","a44b55","db7860"},
    {"211952","454199","505297","484b91","352d71","373d7c","7476be","141b42","233060","30518e","4c7fc1"},
    {"2555ac","50ade6","8ae0eb","78d9ec","4387bc","63bedc","c2faff","18326e","2a65bc","428eef","e1ffff"},
    {"31144c","793573","774191","6a3b85","442362","542b77","a365ab","201849","322b79","5741a0","9773d9"},
}

local function ground(w,variant)
    local pal=A.biomes[w]
    rect(1,1,22,22,pal[3+variant%2])
    if w==2 or w==4 then rect(1,1,22,1,pal[7]) rect(1,2,1,21,pal[7]) end
    for j=1,3 do
        local x,y=3+(variant*7+j*3)%17,4+(variant*3+j*11)%16
        rect(x,y,2,1,pal[6])
        if j==1 then rect(x+1,y+1,2,1,pal[7]) end
    end
    if w==1 or w==3 then
        local x,y=3+(variant*7)%13,4+(variant*10)%14
        rect(x,y,2,2,pal[6]) rect(x+3,y,1,2,pal[6]) rect(x+1,y+2,3,1,pal[6])
        rect(x+4,y-1,1,1,pal[7])
    elseif w==4 then
        line(1,16,14,3,pal[7]) line(5,15,12,8,pal[7])
    elseif w==5 then
        star(6+variant*3,7+variant,pal[7])
    end
end

local function stone(w)
    local p=A.biomes[w]
    box(1,1,22,22,p[8]) box(2,2,20,18,p[9])
    box(2,1,20,16,p[8]) box(3,2,18,14,p[10])
    rect(5,2,14,2,p[11]) rect(3,4,2,8,p[11])
    rect(19,5,1,9,p[9]) rect(5,15,13,1,p[9])
    rect(5,17,3,2,p[10]) rect(9,17,1,2,p[10]) rect(18,18,2,2,p[8])
    if w==1 then
        rect(6,5,4,2,p[11]) rect(6,7,2,2,p[11]) rect(16,12,2,2,p[9])
        rect(12,13,3,1,p[9]) rect(3,14,2,2,"4da65a") rect(5,15,2,3,"74c94e")
        rect(2,16,2,1,"b0e344")
    elseif w==2 then
        for j=0,3 do
            local x,y=5+j%2*7,4+math.floor(j/2)*6
            box(x,y,7,6,p[9]) rect(x+1,y,5,4,p[10]) rect(x+1,y,4,1,p[11])
        end
    elseif w==3 then
        for j=0,4 do
            line(11-j,4+j,11+j,4+j,p[9]) line(11-j,12-j,11+j,12-j,p[9])
        end
        star(11,8,"77c5e1") rect(8,13,2,1,p[11]) rect(15,4,2,1,p[11])
    elseif w==4 then
        box(2,1,20,7,p[11]) box(3,3,5,7,p[11]) box(13,3,4,9,p[11])
        rect(5,2,13,2,white) rect(9,10,2,3,"81e6ff") rect(4,13,3,1,p[11])
    else
        local pal={k=p[8],b=p[9],a=p[11],v="f1afff"}
        stamp(6,3,{".....kk.....","....kaak....","...kaavak...","..kaavvaak..",".kaavvvvaak.",
            "..kbaaaabk..","...kbaabk...","....kbbk....",".....kk....."},pal)
        rect(5,5,1,1,gold) rect(17,12,1,1,gold)
    end
end

local function crate(w,variant)
    if w==1 then
        -- Woven picnic hampers with gingham ties and dovetailed corners.
        box(2,2,20,20,"562438") box(3,3,18,18,"ab4b2a")
        rect(4,5,16,13,"e77b33") rect(5,5,14,12,"ffaf45")
        for y=8,17,4 do
            rect(4,y,16,1,"bb5428") rect(5,y+1,14,1,"f98528")
            for x=4+(y/4+variant)%2*4,17,8 do
                rect(x,y-2,3,4,"e17124") rect(x,y-2,2,3,"ffc051")
            end
        end
        rect(3,3,18,3,"ffd66a") rect(3,6,18,1,"bd5424")
        rect(3,18,18,1,"ffad42")
        for x=4,18,4 do rect(x,3,2,2,variant==0 and "f45744" or "fff1bc") end
        for _,x in ipairs{4,18} do rect(x,7,2,11,"974026") rect(x,8,1,8,"e77726") end
        rect(10,6,4,3,"743537") rect(11,6,2,2,"fff09b")
    elseif w==2 then
        box(2,3,20,19,"6d2640") box(3,4,18,17,"dd6b37")
        rect(4,12,16,4,"feac5f") rect(3,15,18,2,"fff2b6")
        box(2,2,20,11,"9c2552") box(3,3,18,8,"ff6599")
        rect(5,3,14,2,"ffb3b0") box(5,8,5,7,"ff6599") box(14,8,4,5,"ff6599")
        for j=1,5 do rect(3+j*3,5+(j*3+variant)%5,2,1,j%2==0 and white or gold) end
    elseif w==3 then
        box(5,9,14,13,"321841") rect(7,11,10,9,"ffba8b")
        rect(8,15,2,4,"ffe4ac") rect(14,13,2,6,"da7a75")
        box(2,5,20,11,"411838") box(4,2,16,9,"411838")
        box(3,6,18,8,"bd2755") box(5,3,14,8,"fc5070") rect(4,7,16,4,"fc5070")
        rect(7,3,9,1,"ffa486")
        box(6+variant*5,5,6,5,"ffe8a3") rect(15-variant*9,8,3,3,"ffca7b")
        rect(4,12,4,1,"ff7c84") rect(16,12,4,1,"ff7c84")
    elseif w==4 then
        box(2,2,20,20,"402048") box(3,3,18,18,"cc4b39") box(4,4,16,13,"ff844a")
        for j=0,3 do
            rect(4+j*4,5,2,14,"f45d39") rect(4+j*4,5,1,12,"ffba59")
        end
        for _,y in ipairs{6,15} do rect(3,y,18,2,"7b3b58") rect(5,y,13,1,"ffdb93") end
        box(2,2,20,5,"d9faff") box(4,3,4,6,white) rect(5,2,10,1,white)
    else
        box(2,2,20,20,"351838") box(3,3,18,18,"bf294b")
        for j=0,3 do
            local x=4+4*j
            for y=6,15 do rect(x+math.floor((y-6)/3),y,2,1,j%2==0 and white or gold) end
        end
        for _,y in ipairs{4,16} do rect(3,y,18,2,gold) rect(4,y,15,1,"fff599") end
        rect(4,18,16,2,"ee433f") star(10+variant*4,10,white)
    end
end

local function egg(phase,color)
    local coat=coats[color]
    local wide=phase==2 and 1 or 0
    local h=phase==3 and 1 or 0
    oval(12,13-h,7+wide,9+h,dark) oval(12,13-h,6+wide,8+h,"bba3cb")
    oval(11,12-h,5+wide,7+h,"ffe4af") oval(12,11-h,5+wide,6+h,white)
    rect(9,7-h,3,2,"ffffff") rect(8,9-h,2,2,"ffffff")
    for x=7,15,4 do rect(x,14,2,2,coat[4]) rect(x+2,12,2,2,coat[2]) end
    rect(10,17,5,1,coat[2])
    rect(11,3-h,3,3,dark) rect(13,1-h,3,2,dark)
    star(16,1-h,phase==1 and gold or I.red)
end

local function peep()
    stamp(5,6,{ ".....kk..kk..","...kkylkkysk.","..kyyyyyyyyk.",".klyyyyyyyyyk",".kyyykkyyykyk",
        ".kyyykwyyykhk","kkyyyyyykooook","kysyyyyyykkk.","kksyyyyyyyyk.","..kkssssskk..","....kkkkk....",
        "...ko...ko..."},{k=dark,y=gold,l=white,s="f5a327",o="ff7323",w=white,h=gold})
end

local function heart()
    stamp(9,9,{".rr.rr.","rwwrrrr","rwrrrrr","rrbbbrr",".rbbbr.","..rbr..","...r..."},
        {r="ff475b",w=white,b="d33364"})
end

A.spectrum={"ff3f24","ff3156","ff8828","ffe435","38ef96","31c7ff","9b59ff","ff59bc"}
local function plume(style,index)
    local c=A.spectrum[index]
    local inside=({"ffad20","ff8296","ffb760","fff594","96ffb5","81f0ff","dfafff","ff9cec"})[index]
    oval(12,12,10,9,c)
    for k=0,5 do
        local a=k*math.pi/3+style*.45
        local x,y=12+math.cos(a)*7,12+math.sin(a)*7
        oval(x,y,4,4,c)
    end
    oval(12,12,8,8,inside)
    for k=0,5 do
        local a=k*math.pi/3+style*.45
        local x,y=12+math.cos(a)*7,12+math.sin(a)*7
        oval(x,y,2,2,inside)
    end
    oval(12,12,6,6,gold)
    local r=style==1 and 5 or 4
    oval(12,12,r,r,"fffbc5")
    for j=-7,7 do
        local width=math.max(0,3-math.floor(math.abs(j)/2))
        rect(12-width,12+j,width*2+1,1,white)
        rect(12+j,12-width,1,width*2+1,white)
    end
    rect(11,11,3,3,"ffffff")
    star(5+style,6,c==A.spectrum[1] and gold or white)
end

-- A single join replaces the overlapping blocks between two fireballs.
-- Flip the diagonal for the opposite slope.
local function beam(axis,index)
    local dx,dy=axis=="v" and 0 or 1,axis=="h" and 0 or 1
    for j=-6,6,3 do
        box(6+dx*j,6+dy*j,13,13,index==1 and "ff5b24" or A.spectrum[index])
    end
    for j=-6,6,3 do
        box(9+dx*j,9+dy*j,7,7,gold)
        rect(11+dx*j,11+dy*j,3,3,white)
    end
end

local function splash(frame)
    oval(12,12,10,9,"a01c61")
    for j=0,2 do
        local a=(frame/17+j)*math.pi*2/3
        oval(12+math.cos(a)*5,12+math.sin(a)*5,4,4,"ff5080")
        star(12+math.cos(a)*6,12+math.sin(a)*6,white)
    end
end

local function fringe(w)
    local pal=A.biomes[w]
    if w==1 then
        oval(12,15,7,3,"13567c") oval(12,13,7,3,"299e64")
        rect(7,11,9,2,"a0da41") rect(13,13,4,1,pal[1])
        box(9,7,6,5,"ff70a0") rect(11,6,2,3,"ffe6eb")
    elseif w==3 then
        rect(11,12,3,7,"76eed4") oval(12,12,5,4,"ab5dff") rect(9,9,4,2,"f4a8fe")
    elseif w==5 then star(12,12,gold) star(10,17,I.mint)
    else oval(12,12,6,4,pal[2]) rect(9,9,4,1,pal[7]) end
end

local function badge()
    box(4,3,16,16,dark) box(5,4,14,13,"326a91")
    box(6,5,12,11,"203257") rect(7,4,9,1,I.blue)
end

local function dashes()
    for j=-1,1 do
        rect(10+j*6,2,5,2,"ffffff") rect(10+j*6,20,5,2,"ffffff")
        rect(2,10+j*6,2,5,"ffffff") rect(20,10+j*6,2,5,"ffffff")
    end
end

function A.init()
    I.init()
    atlas=G.newCanvas(512,512)
    atlas:setFilter("nearest","nearest")
    G.setCanvas(atlas)
    G.clear(0,0,0,0)
    for w=1,5 do
        paint("fringe"..w,fringe,w)
        for v=0,3 do paint("floor"..w..v,ground,w,v) end
        for v=0,1 do
            obstacle("crate"..w..v,crate,w,v)
            paint("boss"..w..v,boss,w,v)
        end
        obstacle("stone"..w,stone,w)
    end
    for c=1,4 do
        for j=1,5 do paint("duck"..c..j,duck,c,j) end
        for j=1,3 do paint("egg"..c..j,egg,j,c) end
    end
    for j,fn in ipairs(hats) do paint("hat"..j,fn) end
    for _,kind in ipairs{"b","c","m","f"} do for j=0,1 do paint(kind..j,critter,kind,j) end end
    paint("peep",peep)
    paint("heart",heart)
    for style=0,2 do
        for j=1,#A.spectrum do paint("plume"..style..j,plume,style,j) end
    end
    for _,axis in ipairs{"h","v","d"} do
        for j=1,#A.spectrum do paint("beam"..axis..j,beam,axis,j) end
    end
    for j=0,16 do paint("splash"..j,splash,j) end
    for n=1,5 do paint("fade"..n,oval,12,12,n+2,n,"ff8928") end
    paint("cloud",function()
        oval(12,12,11,3,white) oval(14,10,5,5,white) oval(6,10,5,3,white)
        rect(-3,14,31,1,white) rect(21,16,6,1,white)
    end)
    for k in pairs(cluster) do paint("button"..k,button,k) end
    paint("pool",pool,true)
    paint("closed",pool,false)
    paint("badge",badge)
    paint("dashes",dashes)
    paint("nest",function() oval(12,10,6,5,dark) oval(12,10,5,4,"fff5c3") end)
    paint("shade",oval,12,12,9,2,"343350")
    paint("bubble",function() oval(12,12,12,12,"60ebff") oval(12,12,11,11,"4584bd") end)
    paint("spirit",function() oval(12,12,12,12,"bd87ff") oval(12,12,11,11,"4584bd") end)
    require("icons")(paint)
    rect(511,511,1,1,"ffffff")
    G.setCanvas()
    I.useAtlas(atlas)
end
return A
