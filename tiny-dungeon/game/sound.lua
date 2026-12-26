local ffi=not webStatus and require'ffi'
local bank={}
local seed=53
for name,v in pairs{cut={480,65,.105,.63},hit={182,45,.083,.32},loot={490,1450,.19,.04},dash={360,35,.11,.84},ouch={212,63,.18,.23},open={90,460,.19,.26},tick={690,430,.052,.04},spark={1200,270,.085,.19},thud={101,32,.16,.48}} do
 local n=math.floor(22050*v[3])
 local a=ffi and ffi.new('int16_t[?]',n) or love.sound.newSoundData(n,22050,16,1)
 local phase=0
 for i=0,n-1 do
  local t=i/n
  phase=phase+6.283*(v[1]+(v[2]-v[1])*t)/22050
  seed=(seed*16807)%2147483647
  local sample=11200*math.min(1,i/55)*(1-t)^2*((1-v[4])*math.sin(phase)+v[4]*(seed/1073741824-1))
  if ffi then a[i]=sample else a:setSample(i,sample/32768) end
 end
 bank[name]=a
end
return bank
