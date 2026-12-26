local ffi=not webStatus and require'ffi'
local D={}
if not love then D.pixels=ffi.new('uint32_t[?]',320*240) end
local floor,sqrt,min,max=math.floor,math.sqrt,math.min,math.max
local p,width,height=D.pixels,320,240
local atlas,batch,white,color
local background,tiles,last
local rows,bottom,dots={},0,{}
local size=1024
local function pixels(data)
 if not ffi then return data end
 return ffi.cast('uint32_t *',data:getFFIPointer())
end

-- One nearest-filtered texture holds the reusable pixel art. Group
-- similarly sized sprites in rows so a large ring doesn't waste a row of text.
local function slot(w,h)
 local step=8
 while step<h do step=step*2 end
 local row=rows[step]
 if not row or row.x+w>size then
  if bottom+step>size or w>size then return end
  row={x=0,y=bottom} rows[step]=row bottom=bottom+step
 end
 local q=love.graphics.newQuad(row.x,row.y,w,h,size,size)
 row.x=row.x+w
 return q
end
local function paint(q,draw,...)
 local x,y,w,h=q:getViewport()
 local data=love.image.newImageData(w,h,'rgba8')
 p,width,height=pixels(data),w,h
 draw(...)
 p=nil
 atlas:replacePixels(data,1,1,x,y)
 data:release()
end
local function add(q,x,y,c,sx,sy)
 if color~=c then
  batch:setColor(bit.rshift(c,16)/255,bit.band(bit.rshift(c,8),255)/255,bit.band(c,255)/255)
  color=c
 end
 batch:add(q,floor(x+.5),floor(y+.5),0,sx or 1,sy or 1)
end
local function rect(x,y,w,h,c)
 if not p then
  if w>0 and h>0 then add(white,x,y,c,w,h) end
  return
 end
 x,y=floor(x+.5),floor(y+.5)
 local l,r=max(0,x),min(width-1,x+w-1)
 if not ffi then
  local red,green,blue=floor(c/65536)%256/255,floor(c/256)%256/255,c%256/255
  for j=max(y,0),min(height-1,y+h-1) do
   for i=l,r do p:setPixel(i,j,red,green,blue,1) end
  end
  return
 end
 -- Mac uses XRGB. The handheld's little-endian ImageData needs RGBA.
 if atlas then c=bit.bswap(c*256+255) end
 for j=max(y,0),min(height-1,y+h-1) do
  for i=j*width+l,j*width+r do p[i]=c end
 end
end
D.rect=rect
local function glyphPixels(d,x,y,c,s)
 for i=1,#d,2 do rect(x+d[i]*s,y+d[i+1]*s,s,s,c) end
end
function D.beginBatch()
 if not batch then
  print('Tiny Dungeon renderer',love.graphics.getRendererInfo())
  io.flush()
  local data=love.image.newImageData(size,size,'rgba8')
  -- Put every white mask in the initial upload, including the solid pixel.
  p,width,height=pixels(data),size,size
  white=slot(1,1)
  if ffi then p[0]=0xffffffff else p:setPixel(0,0,1,1,1,1) end
  for _,d in pairs(dots) do
   d.quad=slot(5,7)
   local x,y=d.quad:getViewport()
   glyphPixels(d,x,y,0xffffffff,1)
  end
  p=nil
  atlas=love.graphics.newImage(data)
  data:release()
  atlas:setFilter('nearest','nearest')
  batch=love.graphics.newSpriteBatch(atlas,1024,'stream')
  tiles=love.graphics.newSpriteBatch(atlas,8192,'dynamic')
  background=love.graphics.newCanvas(320,240)
  background:setFilter('nearest','nearest')
 end
 batch:clear()
 color=nil
 return background,batch
end
function D.background(id,draw,g)
 if id==last then
  if p then ffi.copy(p,background,320*240*4) end
  return
 end
 if p then
  background=background or ffi.new('uint32_t[?]',320*240)
  draw(g)
  ffi.copy(background,p,320*240*4)
 else
  -- The room is the first layer. Keep its large batch out of the frame stream.
  local actors=batch
  batch=tiles
  tiles:clear()
  draw(g)
  background:renderTo(function() love.graphics.draw(tiles) end)
  batch=actors
  color=nil
 end
 last=id
end
-- Rasterize a centered sprite once, or draw directly on the Mac surface.
function D.sprite(draw)
 local cache={}
 local function bake(key,w,h,...)
  local q=slot(2*w+1,2*h+1)
  if q then
   paint(q,draw,w,h,0xffffff,...)
   cache[key]=q
  end
  return q
 end
 local function stamp(key,x,y,w,h,c,...)
  local q=not p and (cache[key] or bake(key,w,h,...))
  -- Keep the same pixel center on Mac and when the atlas is full.
  if q then add(q,x-w,y-h,c) else draw(floor(x+.5),floor(y+.5),c,...) end
 end
 return stamp,bake
end
local function shape(draw)
 local sprite=D.sprite(draw)
 return function(x,y,w,h,c,uncached)
  -- Foliage can have fractional radii. Keep its original scanline rounding.
  if p or uncached or w%1~=0 or h%1~=0 then return draw(x,y,c,w,h) end
  sprite(w*256+h,x,y,w,h,c,w,h)
 end
end
D.oval=shape(function(x,y,c,w,h)
 if h<1 then rect(x-w,y,w*2+1,1,c) return end
 for i=-h,h do
  local a=floor(w*sqrt(1-i*i/(h*h))+.45)
  rect(x-a,y+i,a*2+1,1,c)
 end
end)
function D.line(x,y,x1,y1,c,s)
 s=s or 1
 if y==y1 then rect(min(x,x1),y,math.abs(floor(x+.5)-floor(x1+.5))+s,s,c) return end
 if x==x1 then rect(x,min(y,y1),s,math.abs(floor(y+.5)-floor(y1+.5))+s,c) return end
 local n=max(1,math.ceil(max(math.abs(x1-x),math.abs(y1-y))))
 for i=0,n do rect(x+(x1-x)*i/n,y+(y1-y)*i/n,s,s,c) end
end
D.diamond=shape(function(x,y,c,w,h)
 for j=-h,h do
  local a=floor(w*(1-math.abs(j)/h))
  rect(x-a,y+j,a*2+1,1,c)
 end
end)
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
  if d and not p then add(d.quad,x,y,c,s,s)
  elseif d then glyphPixels(d,x,y,c,s) end
  x=x+6*s
 end
end
return D
