-- These probes consume the same observations and SDL input path as the campaign.
-- A coroutine makes each assertion about the frame after a particular button.
return function(set,drive,leave,totals,log,kind,event)
 local function nextframe(keys,pad)
  set(keys or {},pad or false)
  return coroutine.yield()
 end
 local function press(key,pad)
  nextframe({[key]=true},pad)
  return nextframe({},pad)
 end
 local function run(g)
  if kind=='deny' or kind=='locked' then
   if kind=='locked' then
    assert(g.readOnly and g.failed)
    local seq=g.seq
    press('mute')
    assert(g.seq==seq)
   else
    assert(not g.readOnly)
    while g.room==0 do drive(g) g=coroutine.yield() end
   end
   assert(g.failed)
   event(256) -- SDL_QUIT
   g=nextframe()
   assert(g.confirm=='exit' and not g.accept)
   g=press('a')
   assert(g.pause==5 and not g.confirm and not g.quit)
   g=press('a')
   assert(g.confirm=='exit' and not g.accept)
   press('d')
   g=press('b')
   assert(not g.confirm and not g.quit)
   g=press('a')
   assert(g.confirm=='exit' and not g.accept)
   press('d')
   nextframe({a=true})
   error('explicit discard did not quit')
  end
  if kind=='charm' then
   assert(g.room==3 and g.mode=='charm' and g.charm==0)
   g=press('a')
   local full=g.hp
   while g.hp==full do g=nextframe() end
   press('mute')
   assert(g.entryHp==full and g.clean==0)
   while true do leave(g) g=coroutine.yield() end
  end
  local x,y=g.p.x,g.p.y
  for _,code in ipairs{225,229,27,29} do
   for _,mod in ipairs{0x40,0x100,0x400} do
    event(768,code,mod) event(769,code)
    g=nextframe()
    assert(g.dash==0 and g.swing==0,'shortcut triggered an action')
   end
   press('start')
   event(768,code,1) event(769,code,0x40)
   assert(not nextframe().pause,'Shift chord blocked')
  end
  for _,shift in ipairs{225,229} do
   event(768,shift,shift==225 and 1 or 2)
   g=nextframe(shift==225 and {l=true} or {r=true})
   assert(g.walk and g.dash>0)
   event(769,shift,0x40)
   repeat g=nextframe() until g.ready==0
   assert(math.abs(g.p.x-(shift==225 and x-43 or x))<.1)
  end
  event(768,27) event(768,225) event(769,27)
  press('start')
  event(768,229) event(769,225) event(768,27)
  assert(nextframe().pause,'overlapping dash keys repeated Back')
  event(512,13) -- SDL_WINDOWEVENT_FOCUS_LOST
  nextframe()
  event(768,225) event(769,225)
  assert(not nextframe().pause,'focus loss left dash held')
  log('PASS SDL Shift movement, shortcuts, overlap and focus reset')
  for _=1,35 do g=nextframe({l=true},true) end
  assert(g.p.x<x-50 and g.p.y==y)
  event(768,44) -- hold Space
  g=nextframe()
  event(768,29,0x40) event(769,29,0x40) -- filtered Ctrl+Z
  for _=1,g.cool do g=nextframe() end
  assert(g.swing==15,'Ctrl+Z release cancelled Space')
  event(769,44,0x40)
  for _=1,g.cool do g=nextframe() end
  assert(g.swing==0,'modified Space release left attack held')
  press('a',true)
  for _=1,22 do g=nextframe() end
  assert(not g.open,'sword reached too far')
  for _=1,35 do g=nextframe({r=true},true) end
  assert(math.abs(g.p.x-x)<.1 and g.p.y==y)
  g=nextframe({a=true},true)
  assert(g.swing==15 and not g.open)
  for _=1,3 do g=nextframe() end
  assert(g.open,'one swipe did not work')
  log('PASS screen-relative pad, out of range miss, windup and single swipe')
  while g.room==0 or g.chest do drive(g) g=coroutine.yield() end
  assert(g.mode=='weapon' and not g.foes[1])
  g=press('l')
  assert(g.choice==2 and g.mode=='weapon')
  g=press('a')
  assert(g.weapon==1 and #g.foes==3)
  log('PASS keyboard A selects left, Z equips blade')
  g=press('start',true)
  assert(g.pause==1)
  local stopped=g.time
  for _=1,60 do g=nextframe({},true) end
  assert(g.pause and g.time==stopped)
  g=press('u')
  assert(g.pause==5)
  press('d')
  g=press('d',true)
  assert(g.pause==2)
  g=press('a',true)
  assert(g.mute)
  local n=totals.audio
  press('d',true)
  g=press('a',true)
  assert(g.swap==1)
  g=press('b',true)
  assert(g.swap==0 and totals.audio==n)
  g=press('d',true)
  assert(g.pause==4)
  local seq=g.seq
  for _=1,30 do g=nextframe({a=true},true) end
  assert(g.confirm=='restart' and not g.accept and g.clean==1 and g.seq==seq)
  nextframe()
  g=press('a')
  assert(not g.confirm and g.pause==4 and g.clean==1 and g.seq==seq)
  press('a') press('d')
  g=press('b')
  assert(not g.confirm and g.time==stopped and g.clean==1 and g.seq==seq)
  g=press('a',true)
  assert(not g.accept)
  press('d',true)
  g=press('a',true)
  assert(g.room==1 and g.chest and not g.pause and totals.audio==n and g.clean==0)
  log('PASS held confirm, default cancel and back preserve flawless until explicit restart')
  g=press('mute')
  assert(not g.mute and totals.audio>n)
  log('PASS pause freeze, mute filter, remapped pad confirm, room restart, unmute')
  while g.chest or g.mode=='weapon' do drive(g) g=coroutine.yield() end
  assert(g.weapon==2)
  local strikes=0
  while g.help==0 do
   local hp=g.hp
   local inRange=false
   for _,a in ipairs(g.haz) do
    local sq=(g.p.x-a.x)^2+(g.p.y-a.y)^2
    if a.t==1 and sq<a.r^2 and sq>=a.hole^2 and g.inv<=1 then inRange=true end
   end
   g=nextframe()
   if g.hp<hp or g.help==1 then assert(inRange) strikes=strikes+1
   else assert(not inRange) end
  end
  assert(g.hp==7 and g.room==1 and g.chest and g.help==1 and strikes==7)
  log('PASS seven hits at marked feet, automatic room recovery, health and assistance')
  while g.chest or g.mode=='weapon' do drive(g) g=coroutine.yield() end
  while #g.haz==0 or g.haz[1].t>5 do g=nextframe() end
  local h=g.hp
  g=nextframe({b=true,r=true})
  assert(g.dash>0)
  for _=1,8 do g=nextframe() end
  assert(g.hp==h)
  log('PASS dash through imminent attack')
  while g.room<2 do drive(g) g=coroutine.yield() end
  while #g.foes>0 do g=nextframe({a=true}) end
  assert(g.key and not g.open)
  for _=1,150 do
   local dx,dy=g.gate.x-g.p.x,g.gate.y-g.p.y
   g=nextframe({r=dx>1,l=dx< -1,d=dy>1,u=dy< -1})
  end
  assert(g.room==2 and not g.open)
  log('PASS locked gate holds after combat until key pickup')
  while g.room==2 do drive(g) g=coroutine.yield() end
  assert(g.mode=='charm')
  log('PASS key, exit and new checkpoint')
  while true do leave(g) g=coroutine.yield() end
 end
 return coroutine.wrap(run)
end
