-- Each piece has a one-pixel ink rim. Both the normal and hit palettes live
-- on the same nearest-filtered sheet so even moving parts draw together.
local lg = love.graphics
local floor, sin, cos, abs, pi = math.floor, math.sin, math.cos, math.abs, math.pi
local function round(n) return floor(n+.5) end

local colors = {
    ['#']=0x17142a, k=0x342944, s=0x595678, l=0x999cbb, u=0xd2d8e2, i=0xfff1cc, w=0xfffffa,
    d=0x803945, b=0xc56839, g=0xffb636, y=0xffe66b,
    D=0x851e45, r=0xd92d43, R=0xff493c, o=0xff873f,
    f=0x245458, t=0x158886, a=0x28c6aa, m=0x90ffd1, n=0x79be48, h=0xd0f656,
    B=0x353178, j=0x4654ba, c=0x228fee, C=0x39e6ff, I=0xb9ffff,
    v=0x642d89, p=0xa04cd8, P=0xe79aff, F=0xff5d9c, L=0xffb9c9,
}

-- Reflect the left half, including the centre column only once.
local function mirror(rows)
    local width=0
    for _,row in ipairs(rows) do width=math.max(width,#row) end
    for i,row in ipairs(rows) do
        row=row..string.rep('.',width-#row)
        rows[i]=row..row:reverse():sub(2)
    end
    return rows
end

local pieces = {
    shade={'..########','############','..########'},
    boot={'slk','sul','kss'},
    cape={
        '.......oRRRoR',
        '....oRRRRRRrr',
        'RoRRRRRRRrrrD',
        '.RRRRrRRrrDDD',
        '..RRrrRrrrDD',
        '.rr..RrrrDD',
        '...rRrrDDD',
        '..rrDDD',
    },
    tunic={
        'oRRRRRRoR',
        'rRrrygrrD',
        'Dskgbbsk',
        'lsuullls',
        'kskggkkk',
    },
    helm={
        '....ygb',
        '...iigii',
        '.iwwwyiii',
        'uwiwwgiiii',
        'uiiiiyiiiu',
        'luugggggggg',
        'sug#######',
        'slb##I##I#',
        '.ls##C##C#',
        '..lluuuuul',
    },
    visor={'ggggggggg','#########','##I###I##','##C###C##'},
    back={
        '....ygb',
        '...iigii',
        '.iwwiyiii',
        'uwiiigiiii',
        'uiiiigiiiu',
        'luugggggggl',
        'luuullllls',
        'sluuuuulls',
        '.ssllllss',
        '..lluuull',
    },
    mantle={'.oRRRRRo','RRrooRrrr','RrRgygRrr','rrrgggrrD','rrgiyggrD','rDrrgrrDD','DrrDDrrrD'},
    -- The pommel, bell-shaped guard and blade rotate about the gauntlet.
    blade={'....y','..gygyyyyyg','blsybwwwwwiy','..gbggggggg','....g'},
    glove={'.llu','sulb','kskb'},
    diagonal={
        '.........yy',
        '........ywg',
        '.......ywg',
        '......ywg',
        '.....ywg',
        '.yg.ywg',
        '..gywg',
        '..bgggb',
        '..ls..b',
        '.bs',
    },

    leaf={'yh...h','nhh.nn','.nnfnn','...f'},
    mite={
        '...hhhhh',
        '.nhwwhhhnn',
        'nhwhhhnnnnt',
        'nnnnnnnttttf',
        'tnntf######f',
        'fttf##y##y##',
        '.ff###g##g#',
        '..fftkkkkf',
    },
    claw={'gg','bd'},
    hood={
        'mmaa',
        '.aammmaaa',
        '..tamwaaam',
        '..amnaaaaam',
        '.aaaaattttat',
        '.tatat#####a',
        '.ftat##F##F#',
        '..ftf##L##L#',
        '...fftt##tf',
    },
    cloak={'.gaaaag','fgtmmgtf','attsgttf','tfkgkgft','fgaaaagf'},
    bow={'g','.y','..y','..g','...b','...g','...b','..g','..y','.y','g'},
    bolt={'.....L','gggggFF','.....L'},
    bowSlant={'gygg','....y','.....y','......g','.......y','........g','........g','........y','........b'},
    boltSlant={'...LF','...FL','..g','.g','g'},
    feather={'oRRR','.oRRr','...Rr','....r'},
    wool={
        '..oiiiio',
        '.iwwiwiio',
        'iwiiiioiib',
        'iiooorrrro',
        '.obbd####d',
        '.drd#y##y#',
        '..db#o##o#',
        '...dbrRRRo',
        '....dr#r#d',
    },
    horn={'..ggg','.gyygg','gybbbg','ygb.gb','ggbggd','.gbbd','..bd'},
    hoof={'rb','rd','dk','ls'},
    cowl={
        '....P',
        '...Ppp',
        '..PpPpv',
        '.Ppppppv',
        'ppgvgyvgp',
        'pv#####vv',
        'v##C##C#v',
        'v##I##I#v',
        '.v#####v',
    },
    robe={'.pPgggPp','ppvgygvpp','vvpgCgpvv','.vppgppv','.ppvvpvp','Ppv.pp.vp'},
    wand={'..y','g.I.g','bCCCg','.gCg','..g','..b','..b','..g','..b','..b','..g'},
    spark={'.I','ICI','.I'},

    -- The warden's shell is a tower shield with a raised bell crest.
    shell=mirror({
        '.........ggyy',
        '......gggygag',
        '....gygmmaata',
        '...ygmaaattaa',
        '..ygmaattfaam',
        '.ggmaattfgama',
        '.gmaatffgygat',
        'ygattffgbybgf',
        'ggttffgbyyybg',
        'gatffgbygigyg',
        'btaffgbgiwiyg',
        'bgttffbgyyygg',
        '.gattfgbyyybg',
        '.bgattgbgggbg',
        '..bgttfbbgbbb',
        '...bggfffgfff',
        '.....bbgggggg',
    }),
    prong={
        '...y',
        '..yg',
        '..yg..y',
        '.ygb.yg',
        '.ygbggb',
        '.ygggb',
        '..gygb',
        '...gggb',
        '....bggg',
        '.....bbg',
    },
    beetle=mirror({
        '....gmmma',
        '..gmmaatt',
        '.gmattffa',
        'ggattfffg',
        'btffffggg',
        'bf#######',
        '.##oyy###',
        '.###oyy##',
        '..f#####f',
        '...ffttta',
    }),
    tusk={'mygg','atgb','ftgb','.ffg.y','..fgg'},
    leg={'.aaa','mtft','tf.f','fg','b'},

    -- Each crystalline wing folds separately from the long lower lobe.
    wing={
        'CCCI',
        'CIwwIC',
        'CIwwIICCC',
        'cCIIICCCCCI',
        '.cICCcccccCC',
        '.cICcjBBjjcCC',
        '.jcCjBPPPBjcCC',
        '..jcBPwiFPBjcC',
        '..jCBPiFvPBjcCc',
        '...jBPPPvBjcCcc',
        '....jBBBBjcCcjj',
        '....BjccCCcjjB',
        '.....BjCccjBB',
        '.......jBB',
    },
    tail={
        '.....jjcccB',
        '...jcCCjjB',
        '..cCICjpjB',
        '.cIIcjPpj',
        'cICcjpPjB',
        'ICcjjpjB',
        'CjjBjB',
        'jB.B',
        'B',
    },
    moth=mirror({
        'P',
        '.p...C',
        '..p.CI',
        '...jCI',
        '..CICw',
        '.CIwIC',
        'cICCCg',
        'jcCggP',
        'Bgg###',
        'j##I##',
        '.B#C##',
        '..jBBg',
        '...cgP',
    }),
    spindle=mirror({'.jPIP','cPwwI','jPIIP','.jPPC','..jcI','..BCw','...jC','...BC','....j'}),

    -- A squat kiln with a hot grate and two independently striking fists.
    kiln=mirror({
        '...lull',
        '...lssk',
        '...sksk',
        '..lullss',
        '...sksk..ll',
        '...sksk.luls',
        '.ggbssllusss',
        'ygbbllusskkk',
        'gbssssskslll',
        'bsskkkslugggo',
        'kskssksgbRRRo',
        '.ksgksbgRokyy',
        '.ksbksbRoykww',
        '.kskksbRoykww',
        '.kssksbgRokyy',
        '.ksgkksgbRRRo',
        '..kblssllgggb',
        '...kslsssssss',
        '....kkgggbbbg',
        '.....ksskkkkk',
    }),
    mask=mirror({
        'ulllllll',
        'lsssssls',
        '.sskkksk',
        '..gggggg',
        '..b#####',
        '..k#oyy#',
        '..ks##R#',
        '...sbygg',
        '...kbR#o',
        '....kg#g',
    }),
    fist={
        '..glllgg',
        '.ygussgb',
        '.gbsssbk',
        'lsbbbbbs',
        'ulgRRRgls',
        'lsgooogss',
        'skbbbbbs',
        'gllsllsl',
        'blskslks',
        'bsskssks',
        '.kk.kk.k',
    },
    stomp={'.sbbbs','.sgggs','.skkks','lusslls','ssskssk'},
    fire={'..y','..o','.Ro.R','Royyo','oyiyo'},
}

local sheet
local normal, hit, pivot = {}, {}, {}
local function bake()
    local data=love.image.newImageData(256,512)
    -- 32 px cells, with the hit copy exactly half a sheet below.
    local slot=0
    for name,rows in pairs(pieces) do
        local x,y=slot%8*32,floor(slot/8)*32
        slot=slot+1
        local width=0
        for j,row in ipairs(rows) do
            width=math.max(width,#row)
            for i in row:gmatch('()[^.]') do
                for side=-1,1,2 do
                    for offset=0,256,256 do
                        data:setPixel(x+i+side,y+j+offset,.09,.08,.16,1)
                        data:setPixel(x+i,y+j+side+offset,.09,.08,.16,1)
                    end
                end
            end
        end
        for j,row in ipairs(rows) do
            for i,key in row:gmatch('()([^.])') do
                local c=colors[key]
                local r,g,b=floor(c/65536)/255,floor(c/256)%256/255,c%256/255
                data:setPixel(x+i,y+j,r,g,b,1)
                if key~='#' then r,g,b=1,1,.87 end
                data:setPixel(x+i,y+j+256,r,g,b,1)
            end
        end
        pivot[name]=floor(width/2)+1
        normal[name]=lg.newQuad(x,y,width+2,#rows+2,256,512)
        hit[name]=lg.newQuad(x,y+256,width+2,#rows+2,256,512)
    end
    sheet=lg.newImage(data)
    sheet:setFilter('nearest','nearest')
    data:release()
end

-- Anchor each piece at its top centre. Only the draw colour changes.
local quads, cx, cy
local function part(name,x,y,flip,sx)
    lg.draw(sheet,quads[name],cx+x,cy+y,0,(flip or 1)*(sx or 1),1,pivot[name],1)
end

local function sword(x,y,angle)
    -- Separate diagonal art keeps the guard intact between quarter turns.
    part('glove',x-round(cos(angle)),y-1-round(sin(angle)))
    local octant=round(angle*4/pi)
    if octant%2==0 then
        lg.draw(sheet,quads.blade,cx+x,cy+y,octant*pi/4,1,1,2,3)
    else
        lg.draw(sheet,quads.diagonal,cx+x,cy+y,(octant+1)*pi/4,1,1,3,9)
    end
end

local pose={}
function pose.hero(t,face,f,step,bob,attack)
    local up=sin(face)<-.45
    local angle=face+(attack-.5)*2.8
    local x,y=f*(up and 6 or 5),3+bob
    if attack>0 then
        x,y=round(cos(angle)*6),round(sin(angle)*6)+1+bob
    else
        angle=up and -pi/2 or (f==1 and -pi/4 or -3*pi/4)
    end
    local behind=up or y<0
    if behind then sword(x,y,angle) end
    part('cape',-5*f,bob-1+round(sin(t*13)),f)
    for side=-1,1,2 do part('boot',side*3,5+side*step,side) end
    part('tunic',0,1+bob,f)
    if up then part('mantle',0,1+bob,f) end
    part(up and 'back' or 'helm',round(cos(face)),-9+bob,f)
    if sin(face)>.9 then part('visor',0,-4+bob) end
    if not behind then sword(x,y,angle) end
end

function pose.mite(t,face,f,step,bob,attack)
    local x=round(cos(face)*attack*2)
    local y=bob+round(sin(face)*attack*2)
    for side=-1,1,2 do
        part('claw',side*5,3+step*side+math.min(y,0),side)
        part('claw',side*2,5-step*side+math.min(y,0),side)
    end
    part('mite',x,y-4,f)
    part('leaf',x-f,y-8,cos(t*6)>0 and f or -f)
end

function pose.archer(t,face,f,step,bob,attack)
    local octant=round(face*4/pi)
    local a=octant*pi/4
    local x,y=cx+round(cos(a)*7),cy+round(sin(a)*7)+bob
    for side=-1,1,2 do part('boot',side*2,5+side*step,side) end
    part('cloak',0,bob+1,f)
    part('hood',0,bob-7,f)
    part('feather',-4*f,bob-9,f)
    local pull=round(attack*2)
    if octant%2==0 then
        lg.draw(sheet,quads.bow,x,y,a,1,1,3,6)
        lg.draw(sheet,quads.bolt,x,y,a,1,1,3+pull,2)
    else
        local turn=a+pi/4
        lg.draw(sheet,quads.bowSlant,x,y,turn,1,1,5,5)
        lg.draw(sheet,quads.boltSlant,x,y,turn,1,1,2+pull,4-pull)
    end
end

function pose.ram(t,face,f,step,bob,attack)
    local x=f*round(1+attack)
    local y=bob+round(attack*2+sin(face))
    for side=-1,1,2 do part('hoof',side*3+x-f,3+side*step,side) end
    part('horn',x+4*f,y-7,-f)
    part('wool',x,y-4,f)
    part('horn',x-5*f,y-6,f)
end

function pose.caller(t,face,f,step,bob,attack)
    local y=round(sin(t*5)*1.5)-round(attack*2)
    part('robe',round(sin(t*6)),y+2,f)
    part('cowl',round(cos(face)),y-7,f)
    local hand=y-5-round(attack*4)+round(sin(face)*2)
    part('wand',6*f,hand,f)
    if attack>0 then part('spark',6*f,hand-2-round(attack*2)) end
end

function pose.warden(t,face,f,step,bob,attack)
    local x=round(cos(face)*3)
    local y=bob+round(sin(face)*2+attack*2)
    for side=-1,1,2 do
        for i=0,2 do
            part('leg',side*(13-i*2),i*6-1+side*step*(-1)^i,-side)
        end
        part('prong',x+side*(10-round(attack*2)),y-17,-side)
    end
    part('shell',0,bob-4)
    part('beetle',x,y-12)
    for side=-1,1,2 do part('tusk',x+side*6,y-4,-side) end
end

function pose.siren(t,face,f,step,bob,attack)
    local flap=(1+sin(t*10))*.5
    local y=round(sin(t*5)*2)-round(attack*3)
    for side=-1,1,2 do
        part('tail',side*8,y+1+round(flap*2),-side)
        part('wing',side*(11-round(flap*2)),y-12+round(flap*4),-side,1-flap*.3)
    end
    part('spindle',0,y+3)
    part('moth',round(cos(face)*2),y-9+round(sin(face)*2))
end

function pose.anvil(t,face,f,step,bob,attack)
    local x=round(cos(face)*3)
    local y=bob+round(attack*2)
    for side=-1,1,2 do
        part('stomp',side*6,10+side*step,side)
        part('fire',side*8,y-15+round(sin(t*21+side))-round(attack*3),side)
    end
    part('kiln',0,y-10)
    part('mask',x,y-13+round(sin(face)*2))
    for side=-1,1,2 do
        local lift=round(attack*(side==f and 12 or 6))
        part('fist',side*14,1+bob+step*side-lift,-side)
    end
end

local function draw(kind,x,y,t,facing,moving,flash,attack)
    if not sheet then bake() end
    local r,g,b,a=lg.getColor()
    cx,cy=round(x),round(y)
    local big=kind=='warden' or kind=='siren' or kind=='anvil'
    lg.setColor(1,1,1,.54)
    lg.draw(sheet,normal.shade,cx,cy+(big and 14 or 7),0,big and 2 or 1,1,7,2)
    lg.setColor(1,1,1,1)
    quads=flash and hit or normal
    local step=moving and round(sin(t*16)) or 0
    local bob=moving and -abs(step) or round(sin(t*4)*.6)
    pose[kind](t,facing,cos(facing)<-.01 and -1 or 1,step,bob,attack)
    lg.setColor(r,g,b,a)
end

return {draw=draw}
