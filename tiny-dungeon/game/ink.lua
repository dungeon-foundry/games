local ffi=require'ffi'
local D={pixels=ffi.new('uint32_t[?]',320*240)}
local p=D.pixels
local floor,sqrt,min,max=math.floor,math.sqrt,math.min,math.max
local function rect(x,y,w,h,c)
 x,y=floor(x+.5),floor(y+.5)
 local l,r=max(0,x),min(319,x+w-1)
 for j=max(y,0),min(239,y+h-1) do
  for i=j*320+l,j*320+r do p[i]=c end
 end
end
D.rect=rect
function D.oval(x,y,w,h,c)
 if h<1 then rect(x-w,y,w*2+1,1,c) return end
 for i=-h,h do
  local a=floor(w*sqrt(1-i*i/(h*h))+.45)
  rect(x-a,y+i,a*2+1,1,c)
 end
end
function D.line(x,y,x1,y1,c,s)
 local n=max(1,math.ceil(max(math.abs(x1-x),math.abs(y1-y))))
 for i=0,n do rect(x+(x1-x)*i/n,y+(y1-y)*i/n,s or 1,s or 1,c) end
end
function D.diamond(x,y,w,h,c)
 for j=-h,h do
  local a=floor(w*(1-math.abs(j)/h))
  rect(x-a,y+j,a*2+1,1,c)
 end
end
local glyph={
 A='0e11111f111111',B='1e11111e11111e',C='0f10101010100f',D='1e11111111111e',E='1f10101e10101f',F='1f10101e101010',
 G='0f10101711110f',H='1111111f111111',I='0e04040404040e',J='0702020212120c',K='11121418141211',L='1010101010101f',
 M='111b1515111111',N='11191915131311',O='0e11111111110e',P='1e11111e101010',Q='0e11111115120d',R='1e11111e141211',
 S='0f10100e01011e',T='1f040404040404',U='1111111111110e',V='11111111110a04',W='1111111515150a',X='11110a040a1111',
 Y='11110a04040404',Z='1f01020408101f',['0']='0e11131519110e',['1']='040c040404040e',['2']='1e01010e10101f',
 ['3']='1e01010e01011e',['4']='02060a121f0202',['5']='1f101e0101011e',['6']='0e10101e11110e',['7']='1f010204080808',
 ['8']='0e11110e11110e',['9']='0e11110f01010e',['!']='04040404040004',['?']='0e110106040004',['.']='00000000000004',
 ['/']='01010204081010',['-']='0000000e000000',['+']='0004041f040400',['>']='00100804081000',['<']='00010204020100',
 [':']='00040000000400',["'"]='04040000000000',[',']='00000000000408',['*']='00150e1f0e1500'}
local dots={}
for k,v in pairs(glyph) do
 local d={}
 for j=0,6 do
  local b=tonumber(v:sub(j*2+1,j*2+2),16)
  for i=0,4 do if bit.band(b,16/2^i)~=0 then d[#d+1]=i d[#d+1]=j end end
 end
 dots[k]=d
end
function D.text(t,x,y,c,s,left)
 t=tostring(t) s=s or 1
 if not left then x=x-math.floor((#t*6-1)*s/2) end
 for n=1,#t do
  local d=dots[t:sub(n,n)]
  if d then for i=1,#d,2 do rect(x+d[i]*s,y+d[i+1]*s,s,s,c) end end
  x=x+6*s
 end
end
return D
