-- Run with LÖVE 11.5 and the path to the ten-file archive. Render fixtures
-- never start the host, advance the campaign or access the player's saves.
local lg=love.graphics
local function check(archive)
 local file=assert(io.open(archive,'rb'))
 local zip=love.filesystem.newFileData(file:read('*a'),'tiny.love')
 file:close()
 assert(love.filesystem.mount(zip,'',false))
 assert(love.window.setMode(640,480,{vsync=0,resizable=false}))

 local newQuad=lg.newQuad
 local quads,area,bottom=0,0,0
 function lg.newQuad(x,y,w,h,tw,th)
  assert(x+w<=tw and y+h<=th)
  quads=quads+1 area=area+w*h bottom=math.max(bottom,y+h)
  return newQuad(x,y,w,h,tw,th)
 end
 local ink=require'ink'
 local art=require'art'
 local text,icon=ink.text,art.icon
 local g,button,hidden
 local seen,face={},{}
 function ink.text(t,x,y,...)
  local label=tostring(t)
  assert(not label:find('WASD') and not label:find('ENTER') and not label:find('ARROWS'))
  assert(label~='LEFT' and label~='RIGHT' and label~='TOP' and label~='BOTTOM')
  if g.pause and y<100 and label:match('^[ABXY]$') then face[label]={x=x,y=y} end
  if label=='A' or label=='B' then button=label
  elseif label=='HIT' or label=='OK' or label=='USE' or label=='PLAY AGAIN' then
   assert(button==(g.swap==0 and 'B' or 'A'),label)
  elseif label=='DASH' or label=='BACK' then
   assert(button==(g.swap==0 and 'A' or 'B'),label)
  end
  if not hidden then text(t,x,y,...) end
 end
 function art.icon(id,...)
  seen[id]=true
  icon(id,...)
 end
 local game=require'game'
 local save=require'save'
 local function render()
  lg.clear()
  local room,batch=ink.beginBatch()
  game.draw(g)
  lg.draw(room,0,0,0,2,2)
  lg.draw(batch,0,0,0,2,2)
  lg.flushBatch()
  local stats=lg.getStats()
  assert(stats.drawcalls==2 or stats.drawcalls==3)
  assert(stats.images==1 and stats.canvases==1)
  lg.present()
  return batch:getCount()
 end
 local warnings={}
 for _,r in ipairs{15,16,18,19,20,21,25,28,29,58,97,122} do
  for _,t in ipairs{58,9,0} do
   warnings[#warnings+1]={x=160,y=126,r=r,hole=r==122 and 63 or r==97 and 43 or 0,t=t,delay=58}
  end
 end
 for pass=1,2 do
  hidden=pass==2
  seen={}
  for route=1,24 do
   for room=0,6 do
    save.read=function() return {route=route,room=room,clears=room==6 and 24 or route-1,pick=route} end
    g=game.new(function() error('rendering played a sound') end)
    g.portable=true g.mute=hidden g.swap=route%2
    render()
    if room==0 then
     face={}
     g.pause=1 render()
     assert(face.Y.x<face.X.x and face.X.x==face.B.x and face.B.x<face.A.x)
     assert(face.X.y<face.Y.y and face.Y.y==face.A.y and face.A.y<face.B.y)
     for _,name in ipairs{'restart','replay','exit'} do g.confirm=name render() end
    elseif room==1 then
     if route>1 then g.mode='rescue' g.show=150 render() end
     g.mode='weapon' g.offers={1,2} g.choice=1 render()
     g.offers={3,4} render()
    elseif room==5 then
     g.boss.state='hunt' g.boss.flash=0
     g.haz=warnings
     assert(render()<1500,'uncached hazard geometry')
     -- The boss can fall before its helpers. The last helper drops the key.
     g.boss={hp=0}
     g.foes[1].kind='o'
     seen.foe,seen.crown=nil,nil
     render()
     assert(seen.foe and not seen.crown,'missing remaining foe prompt')
    end
   end
   love.event.pump()
  end
  for _,id in ipairs{'vines','chest','lock','heart','boot','glove','fang','retry','beacon','save','exit','check','back'} do
   assert(seen[id],id..' missing')
  end
  print('PASS 24 routes, 36 warning variants, both button layouts, text hidden',hidden,
   'quads',quads,'occupied pixels',area,'last occupied row',bottom)
 end
 -- Deliberately exceed the remaining capacity. Every stamp must still draw.
 local _,batch=ink.beginBatch()
 local initial=quads
 ink.diamond(40,40,31,13,0x443355,true)
 assert(quads==initial and batch:getCount()>0,'room-only shape cached')
 batch:clear()
 local block=ink.sprite(function(x,y,c)
  assert(x%1==0 and y%1==0,'sprite center moved between drawing paths')
  ink.rect(x,y,1,1,c)
 end)
 local before=quads
 for i=1,20 do block(i,i+.2,1.3,122,122,0xffffff) end
 assert(quads-before<20 and batch:getCount()==20)
 lg.clear()
 lg.draw(batch)
 lg.present()
 print('PASS full atlas draws uncached sprites')
end
function love.load(args)
 check(assert(args[1],'provide a .love archive'))
 love.event.quit()
end
function love.errorhandler(message)
 io.stderr:write(debug.traceback(tostring(message)),'\n')
 os.exit(1)
end
