# A walk through Tiny Dungeon

The first arch is tied shut with vines. Stand close and hold **Hit** to cut them. Walk through the mint arch, then walk to the chest. The five diamonds at the top right track each expedition. The fifth room holds a boss.

## Find the key and open the door

1. Defeat every wave. The last enemy drops a gold key above a gold ring. Walk over it. If it lands on you, you already have it.
2. Look for the key and check at the top. A red padlock means there is more to do. Follow the mint arrows. Step on **1, 2, 3** in order, catch moving stars, hit on a **+** or dash across chevrons. You can finish the seals before or after taking the key.
3. Walk into the mint arch when the lock disappears. The key stays in this room. Retry and reload start the room over.

![Key collected, with the first of three numbered seals marked](screenshots/seals.png)

## Day rescue

- **Fern Hollow to Cloud Mill.** Hold the printed **B** on the RG40XX H or Z on the keyboard. Pick Moon Disc and move sideways to steer its return, or keep the fast Sun Blade. In Amber Forge let the Spring Hammer wind up and leap into a group. Chain the Spark Wand through up to three foes at Cloud Mill.
- **Bell Caves to Salt Bazaar.** Stay inside the mint rim of a ring or move beyond its outer edge. Dash across the gold crack in room three for a one-hit shield. Try a charm. Oak Heart adds two hearts, Swift Boots shortens dash recovery, Quick Glove speeds attacks and Wild Fang adds two damage at four hearts or less.
- **Frost Orchard to Wild Apiary.** Bait a charge to one edge. Move across a barrage and group fast bats for a sweep. A red exclamation mark above or beside your hood means a marked attack is about to hit your feet. Dash through the flash to avoid damage and immediately dash again.
- **Jade Engines to Star Harbor.** Save the center blast for reinforcements, dodge across a charge at Rose Belfry and bring the Pilot home. All twelve friends are safe. Camp now shows an empty row of beacon lights.

The next number appears above enemies. Purple pillars are breakable enemies. **Each seal collected while foes remain refills your dash.** Finish a set during a regular fight for four seconds of fast attacks. Quick Glove gives a small extra speed boost during both early seals and fast hits from a shrine. Waiting until after combat is safer but gives up the bonus.

## The Beacon Trail

Light one beacon per night expedition to bring back the sun. Camp tracks the lights. The counter above the arena shows which beacon you are seeking. The night trails revisit the twelve day locations. Their last waves, seals, flare patterns and boss wards change how you cross them.

- **Firefly Ferry to Echo Spiral.** Purple tiles mark a lane that flares when its warning flashes. Look for an open side, a break in the ring or a safe path past a diagonal. A dash across one shrine uses up both. Pick the burst for **Blast**, the bolt for **Fast** hits, the snowflake for **Ice** or the heart to **Heal** up to two hearts.
- **Lotus Lanterns to Inkwell Tower.** Compare a shrine now with saving it for the fourth wave. A boss with a mint ward is protected. Its helpers are still vulnerable. Light the marked seals to break the ward and freeze the fight for two seconds.
- **Honey Comet to Last Eclipse.** Watch for a different seal challenge on each guardian. At the twelfth beacon, break the Eclipse Moth's first ward with dashes. When the second ward appears, follow the numbers. Finish the fight, take the key and walk through to sunrise at Star Harbor.

![Two shrine powers and dash seals on the Beacon Trail](screenshots/powers.png)

## Pacing and optional challenges

Allow around 15 minutes for day rescues and another 18 for the Beacon Trail in the automated route. The test player knows positions, skips reading time and uses ordinary controller and keyboard events. Human pacing is unmeasured. There are no timed gates or required replays. Secrets, no-hit stars and revisiting trails with left or right at camp are optional.

## RG40XX H checklist

The provisional `.love` uses PortMaster's installed LÖVE 11.5 with LuaJIT FFI. The [KNULLI launcher](packaging/portmaster/Tiny%20Dungeon.sh) supplies the runtime and save paths. The device and firmware have not been inspected.

1. Press **Start** to see the printed button diagram. Check **B** for Hit and OK, **A** for Dash and Back. Swap A/B and check the prompts move with the actions. Try diagonals and menu choices with both the D-pad and the left stick.
2. Check 640×480 framing, the corners and the mint foot marker. To see the frame rate, press **R1** while paused, then resume. Repeat to hide it. The counter starts off each launch.
3. Try the opening, combat and a crowded night boss. Check for slow movement, dropped frames and audio gaps. The local `tinydungeon/log.txt` line beginning `Tiny Dungeon renderer` gives the graphics API, version, vendor and renderer. A software renderer such as llvmpipe is worth flagging. No data leaves the game.
4. Choose **Save + Exit**, relaunch and check the room and settings. KNULLI saves live under `tinydungeon/conf/love/tiny-dungeon/trails`. Keep both trail files together.

![Default RG40XX H controls in pause](screenshots/controls.png)
