-- Use the actual hood, scarf, spark and blade at every icon size.
package.path='game/?.lua'
local D=require'ink'
local A=require'art'
D.rect(0,0,48,48,0x141627)
D.oval(24,24,22,22,0x2d6871)
D.oval(24,24,20,20,0x26485c)
D.diamond(24,33,23,12,0x172b42)
A.hero({x=21,y=42,dx=1},30)
A.weapon(1,31,34,0,1)
A.spark(36,10,0x68f7dc)
A.spark(7,23,0xffcf5a)
local folder=assert(arg[1])
for _,size in ipairs{16,32,64,128,256,512,1024} do
 local f=assert(io.open(folder..'/'..size..'.ppm','wb'))
 f:write('P6\n'..size..' '..size..'\n255\n')
 local function at(v) return math.floor((v+.5)*48/size) end
 for y=0,size-1 do
  local t={}
  for x=0,size-1 do
   local c=D.pixels[at(y)*320+at(x)]
   t[x+1]=string.char(bit.rshift(c,16),bit.band(bit.rshift(c,8),255),bit.band(c,255))
  end
  f:write(table.concat(t))
 end
 f:close()
end
